//* Testing if MQTT connection to MS Azure is stable
//* LED will blink once every time ESP tries to connect to Azure
//* Connection will drop if device "TestSensorHub" is already online

#include <Arduino.h>

#include "CredWiFi_Vujovic.h"
// #include "CredWiFi_Vranic.h"
#include <WiFiClientSecure.h>
#include <PubSubClient.h> // lib_deps = knolleary/PubSubClient @ ^2.8
#include "azure-secrets.h"
WiFiClientSecure azureSecureClient;
PubSubClient *azureMqttClient;

constexpr ulong SECOND = (1000);
ulong secReconnect[] = {10, 20, 60, 300};
constexpr auto lenReconnect = sizeof(secReconnect) / sizeof(secReconnect[0]);
int idxReconnect = 0;

const byte pinLed = 8;
void ledOn(bool on) { digitalWrite(pinLed, !on); }
void ledOn(bool on, int itv)
{
  ledOn(on);
  delay(itv);
  ledOn(!on);
}

void mqttCallback(char *topic, byte *payload, unsigned int length)
{
  // print topic and payload (assume that it's a string)
  Serial.print("Message received on topic: ");
  Serial.println(topic);
  // this is the end of the "topic" when x and notifType are sent through key-value Properties: ce=utf-8&x=123&notifType=B
  Serial.print("Payload: ");
  for (unsigned int i = 0; i < length; i++)
    Serial.print((char)payload[i]);
  Serial.println();
  ledOn(true, 1000);
}

void connectToAzure()
{
  if (azureMqttClient->connected())
    return;

  ledOn(true, 500);
  Serial.print("Attempting Azure IoT Hub connection... ");

  // Azure requires the ClientID, Username, and SAS Token Password
  if (azureMqttClient->connect(DEVICE_ID, MQTT_USER, SAS_TOKEN))
  {
    Serial.println("Connected to Azure!");
    auto res = azureMqttClient->subscribe(MQTT_SUBSCRIBE_TOPIC);
    Serial.printf("Subscribed to Azure topic: %s, result: %d\n", MQTT_SUBSCRIBE_TOPIC, res);
  }
  else
  {
    Serial.printf("Failed connection, rc=%d. Try again in next loop.\n", azureMqttClient->state());
  }
}

void setup()
{
  Serial.begin(115200);
  Serial.println();

  pinMode(pinLed, OUTPUT);
  ledOn(false);

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_13dBm);
  WiFi.begin(WIFI_SSID_VUJOVIC, WIFI_PASS_VUJOVIC);
  // WiFi.begin(WIFI_SSID_VRANIC, WIFI_PASS_VRANIC);
  Serial.print("Povezivanje na Wi-Fi");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nPovezano!");
  Serial.print("IP adresa: ");
  Serial.println(WiFi.localIP());
  for (size_t i = 0; i < 3; i++)
  {
    ledOn(true, 250);
    ledOn(false, 250);
  }
  ledOn(false);

  // Azure IoT Hub
  azureSecureClient.setInsecure(); // Don't validate the TLS certificate chain (saves memory and avoids certificate expiration crashes)
  azureMqttClient = new PubSubClient(azureSecureClient);
  azureMqttClient->setServer(MQTT_HOST, 8883);

  azureMqttClient->setCallback(mqttCallback);
}

void loop()
{
  // Serial.print(azureMqttClient->connected());
  if (!azureMqttClient->connected())
  {
    static ulong lastReconnectAttempt = 0;
    ulong now = millis();
    // if (now - lastReconnectAttempt > 10000)
    if (now - lastReconnectAttempt > secReconnect[idxReconnect] * SECOND)
    {
      idxReconnect = (idxReconnect + 1) % lenReconnect;
      lastReconnectAttempt = now;
      connectToAzure();
    }
  }
  else
  {
    azureMqttClient->loop();
    // Serial.print('l');
  }
  // delay(10);
}
