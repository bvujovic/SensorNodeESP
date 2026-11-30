//* Testing if MQTT connection to MS Azure is stable
//* LED will blink once every time ESP tries to connect to Azure
//* Connection will drop if device "TestSensorHub" is already online

#include <Arduino.h>

#include "CredWiFi_Vujovic.h"
// #include "CredWiFi_Vranic.h"
#include <WiFiClientSecure.h>
#include <PubSubClient.h> // lib_deps = knolleary/PubSubClient @ ^2.8
// #include "azure-secrets.h"

// #include <Arduino.h>
#include <WiFi.h>
// #include <WiFiClientSecure.h>
// #include <PubSubClient.h>

// Wi-Fi
const char *wifiSsid = WIFI_SSID_VUJOVIC;
const char *wifiPassword = WIFI_PASS_VUJOVIC;

// Azure IoT Hub
const char *mqttHost = "HomeSensorHubs.azure-devices.net";
const uint16_t mqttPort = 8883;

const char *deviceId = "TestSensorHub";

// Generate a fresh token using Azure CLI
const char *sasToken = "SharedAccessSignature sr=HomeSensorHubs.azure-devices.net...&se=1795303239";

// MQTT
WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);

void connectWiFi()
{
  Serial.print("Connecting to Wi-Fi");

  WiFi.begin(wifiSsid, wifiPassword);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi connected!");
  Serial.println(WiFi.localIP());
}

void connectAzure()
{
  Serial.println("\nConnecting to Azure IoT Hub...");

  // TEMPORARY: skip TLS certificate verification
  secureClient.setInsecure();

  mqttClient.setServer(mqttHost, mqttPort);
  mqttClient.setKeepAlive(60);
  mqttClient.setSocketTimeout(15);

  String username = String(mqttHost) + "/" +
                    deviceId +
                    "/?api-version=2021-04-12";

  bool connected = mqttClient.connect(deviceId, username.c_str(), sasToken);
  if (connected)
  {
    Serial.println("Azure MQTT CONNECTED!");
  }
  else
  {
    Serial.print("Azure MQTT FAILED. State: ");
    Serial.println(mqttClient.state());
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  connectWiFi();
  connectAzure();

  // if (mqttClient.connected())
  // {
  //   String topic = "devices/" + String(deviceId) + "/messages/events/";

  //   bool published = mqttClient.publish(
  //       topic.c_str(),
  //       "{\"message\":\"Hello from ESP32!\"}");

  //   Serial.println(published
  //                      ? "Message published!"
  //                      : "Publish failed!");
  // }
}

void loop()
{
  mqttClient.loop();
}
