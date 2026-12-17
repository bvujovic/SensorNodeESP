2026-11-24

Azure Portal -> CLI
az iot hub generate-sas-token --hub-name HomeSensorHubs --device-id TestSensorHub --duration 604800 --hostname-type classic
az iot hub generate-sas-token --hub-name HomeSensorHubs --device-id HubNodeVranic --duration 604800 --hostname-type classic
604800 = 7 * 24 * 60 * 60 // 7 days

# me
What is the standard workflow when SAS token expires and should be replaced by new one? I don't have a large number of devices - just a couple.

# ChatGPT
For your setup, with just a couple of ESP32 devices, I'd keep things simple: **generate a new SAS token automatically on each device, shortly before the current token expires.**

You generally do not need to change the device's underlying key when a SAS token expires. The token is temporary; the device's symmetric key remains valid.

I'd recommend the following workflow:

1. Each ESP32 stores its own device key.
2. It generates a SAS token using that key.
3. It connects to Azure IoT Hub over MQTT.
4. Before the token expires, it generates a new one.
5. It reconnects using the new token.

This can be done independently on each device, without manually visiting the Azure Portal every time.

### **1. What happens when a SAS token expires?**

A SAS token contains an expiration timestamp (`se`), expressed as Unix time in seconds.

For example, when generating a token, you might set its lifetime to one hour:

```
uint32_t expiry = time(nullptr) + 3600;
```

The token is signed using the device's symmetric key (the Primary Key or Secondary Key from Azure).

When the token expires, Azure IoT Hub disconnects the device. A new token must be generated and the device must reconnect.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



### **2. Recommended approach for your ESP32 devices**

Since you're using your own MQTT implementation rather than relying on the Azure IoT Device SDK, **you need to implement token renewal yourself**.

I'd organize it like this:

1. **ESP32 starts**

   Connect to Wi-Fi and synchronize time using NTP.
2. **Generate SAS token**

   Use the device's own key and set expiration to, for example, one hour from now.
3. **Connect to Azure MQTT**

   Use the newly generated token as the MQTT password.
4. **Monitor token expiration**

   Keep track of the token's expiration timestamp.
5. **Renew at approximately 50 minutes**

   Disconnect MQTT, generate a new token and reconnect.

An illustrative one-hour token lifecycle.

You should also generate a fresh token whenever reconnecting after a network interruption. Don't reuse an old token just because it is still stored in memory.

### **3. How much time should a token be valid?**

I'd consider these options:

| Token lifetime | Renewal interval | My opinion                        |
| -------------- | ---------------- | --------------------------------- |
| 1 hour         | 50 minutes       | Good security, more reconnects    |
| 6 hours        | 5 hours          | Reasonable compromise             |
| 24 hours       | 20 hours         | Less maintenance, longer exposure |

For your project, I'd start with **1 hour**, matching the common Azure IoT SDK default. Azure's .NET SDK, for example, renews at around 85% of the token lifetime.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



With your own MQTT implementation, you can choose your own renewal interval.

### **4. A simple implementation idea**

I'd create two functions:

```
bool generateSasToken();
bool connectToAzure();
```

And maintain:

```
uint32_t tokenExpiry;
```

Your main loop could look something like this:

```
if (!mqttClient.connected()) {
    generateSasToken();
    connectToAzure();
}

if (mqttClient.connected() &&
    time(nullptr) >= tokenExpiry - 600) {

    mqttClient.disconnect();
    generateSasToken();
    connectToAzure();
}
```

Here, renewal happens 10 minutes before expiration.

You'll need to handle failed connections with a retry mechanism rather than repeatedly attempting to connect without a delay.

Also, make sure NTP time synchronization has succeeded before generating the token. Azure expects the expiration timestamp to be based on UTC Unix time.

### **5. Do you ever need to replace the device key?**

Not when a SAS token expires.

These are two different operations:

- **SAS token renewal:** Automatic, frequent, no Azure Portal interaction required.
- **Device key rotation:** Occasional security operation, involving Azure Portal or Azure CLI and updating the key stored on the device.

Azure provides both Primary and Secondary device keys, allowing key rotation without losing connectivity if implemented carefully.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



### **My recommendation**

For your `TestSensorHub` and `SensorNodeHubVranic`:

- Store each device's Primary Key in its firmware configuration.
- Generate SAS tokens locally on the ESP32.
- Use a one-hour token lifetime initially.
- Renew 10 minutes before expiration.
- Generate a fresh token on every reconnection.
- Keep the two devices completely independent.

This way, you won't need to manually generate SAS tokens using Azure CLI or visit the Azure Portal during normal operation.

**One additional consideration:** Since you have ESP32 devices that may use deep sleep, always generate a fresh token after waking up and reconnecting. You don't need to preserve the previous token across sleep cycles.
