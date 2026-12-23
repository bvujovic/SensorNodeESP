//* Testing MQTT connection to Azure IoT Hub using SAS token generation on ESP32-C3 with PubSubClient library

#include <Arduino.h>

#include "CredWiFi_Vujovic.h"
// #include "CredWiFi_Vranic.h"
#include <WiFiClientSecure.h>
#include <PubSubClient.h> // lib_deps = knolleary/PubSubClient @ ^2.8
#include "azure-secrets.h"
#include "mbedtls/md.h"
#include "mbedtls/base64.h"

WiFiClientSecure azureSecureClient;
PubSubClient *mqttClient;

constexpr ulong SECOND = (1000);
ulong secReconnect[] = {0, 10, 20, 60, 300};
constexpr size_t lenReconnect = sizeof(secReconnect) / sizeof(secReconnect[0]);
size_t idxReconnect = 0;
size_t min(size_t x, size_t y)
{
  if (x < y)
    return x;
  return y;
}
// Token lifetime and refresh buffer
// const ulong TOKEN_TTL_SEC = 3600;     // 1 hour
// const ulong REFRESH_MARGIN_SEC = 300; // Refresh 5 minutes before expiry
const ulong TOKEN_TTL_SEC = 5 * 60;
const ulong REFRESH_MARGIN_SEC = 2 * 60;
String currentSasToken = "";
time_t sasExpiryEpoch = 0;

// const byte pinLed = 8;
// void ledOn(bool on) { digitalWrite(pinLed, !on); }
// void ledOn(bool on, int itv)
// {
//   ledOn(on);
//   delay(itv);
//   ledOn(!on);
// }

#define MY_NTP_SERVER "rs.pool.ntp.org"
#define MY_TZ "CET-1CEST,M3.5.0/02,M10.5.0/03"
#include "time.h"
#include "esp_sntp.h"
time_t now; // seconds since Epoch (1970) - UTC
struct tm ti;

void getTime()
{
  time(&now);             // read the current time
  localtime_r(&now, &ti); // update the structure tm with the current time
  // getLocalTime(&ti);
}

ulong msLastTimeSync = 0;
// callback function to show when NTP was synchronized
void cbSyncTime(struct timeval *tv)
{
  Serial.printf("NTP time synched @ %lu msec \n", msLastTimeSync = millis());
  // msLastTimeSync = millis();
  // Serial.println(msLastTimeSync);
}

// URL-encode characters that break SAS query strings ('+', '/', '=', ':', etc.)
String urlEncode(const String &input)
{
  String encoded = "";
  encoded.reserve(input.length() * 2);
  char buf[4];

  for (size_t i = 0; i < input.length(); i++)
  {
    uint8_t c = static_cast<uint8_t>(input[i]);
    bool isUnreserved =
        (c >= 'A' && c <= 'Z') ||
        (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9') ||
        c == '-' || c == '_' || c == '.' || c == '~';

    if (isUnreserved)
    {
      encoded += static_cast<char>(c);
    }
    else
    {
      snprintf(buf, sizeof(buf), "%%%02X", c);
      encoded += buf;
    }
  }
  return encoded;
}

bool generateSasToken(long ttlSeconds, String &outToken, time_t &outExpiry)
{
  // time_t now = time(nullptr);
  // if (now < 1700000000)
  // {
  //   if (!syncNtpTime())
  //   {
  //     Serial.println("NTP time sync failed; cannot generate SAS token.");
  //     return false;
  //   }
  //   now = time(nullptr);
  // }

  // 1. Decode Base64 device key into raw bytes
  uint8_t decodedKey[128];
  size_t decodedKeyLen = 0;
  int ret = mbedtls_base64_decode(
      decodedKey,
      sizeof(decodedKey),
      &decodedKeyLen,
      reinterpret_cast<const unsigned char *>(DEVICE_KEY_B64),
      strlen(DEVICE_KEY_B64));
  if (ret != 0 || decodedKeyLen == 0)
  {
    Serial.printf("Base64 decode failed (err: %d)\n", ret);
    return false;
  }

  // 2. Build sr and stringToSign: "<encoded_sr>\n<expiry>"
  outExpiry = now + ttlSeconds;
  String resourceUri = String(MQTT_HOST) + "/devices/" + DEVICE_ID;
  String encodedSr = urlEncode(resourceUri);
  String stringToSign = encodedSr + "\n" + String(static_cast<long>(outExpiry));

  // 3. Compute HMAC-SHA256 signature
  uint8_t hmacResult[32];
  const mbedtls_md_info_t *mdInfo = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  ret = mbedtls_md_hmac(
      mdInfo,
      decodedKey,
      decodedKeyLen,
      reinterpret_cast<const unsigned char *>(stringToSign.c_str()),
      stringToSign.length(),
      hmacResult);
  // Zero out sensitive key buffer
  memset(decodedKey, 0, sizeof(decodedKey));

  if (ret != 0)
  {
    Serial.printf("HMAC-SHA256 failed (err: %d)\n", ret);
    return false;
  }

  // 4. Base64-encode HMAC result, then URL-encode it
  unsigned char sigB64[128];
  size_t sigB64Len = 0;
  ret = mbedtls_base64_encode(sigB64, sizeof(sigB64), &sigB64Len, hmacResult, sizeof(hmacResult));
  if (ret != 0)
  {
    Serial.printf("Base64 encode of signature failed (err: %d)\n", ret);
    return false;
  }
  sigB64[sigB64Len] = '\0';

  String encodedSig = urlEncode(String(reinterpret_cast<char *>(sigB64)));

  // 5. Assemble SAS token
  outToken = "SharedAccessSignature sr=" + encodedSr +
             "&sig=" + encodedSig +
             "&se=" + String(static_cast<long>(outExpiry));
  return true;
}

bool ensureValidSasToken(bool forceRefresh = false)
{
  // time_t now = time(nullptr);
  getTime();
  bool expiredOrNearExpiry = (now < 1700000000) || (now >= (sasExpiryEpoch - REFRESH_MARGIN_SEC));

  if (forceRefresh || currentSasToken.length() == 0 || expiredOrNearExpiry)
  {
    String newToken;
    time_t newExpiry = 0;
    if (!generateSasToken(TOKEN_TTL_SEC, newToken, newExpiry))
    {
      Serial.println("generateSasToken false");
      return false;
    }
    currentSasToken = newToken;
    Serial.println(currentSasToken);
    sasExpiryEpoch = newExpiry;

    // Force MQTT reconnect so the new password (SAS token) takes effect
    if (mqttClient->connected())
      mqttClient->disconnect();
    Serial.printf("SAS token refreshed; valid until epoch %ld\n", static_cast<long>(sasExpiryEpoch));
    Serial.println(millis());
  }
  return true;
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
  // ledOn(true, 1000);
}

void connectToAzure()
{
  if (mqttClient->connected())
    return;

  // ledOn(true, 500);
  // Serial.printf("SAS token: %s\n", currentSasToken.c_str());
  Serial.print("Attempting Azure IoT Hub connection... ");

  Serial.println(millis());
  //* call mqttClient->connect() lasts 650-700ms, but sometimes 10ms
  // if (mqttClient->connect(DEVICE_ID, MQTT_USER, SAS_TOKEN))
  if (mqttClient->connect(DEVICE_ID, MQTT_USER, currentSasToken.c_str()))
  {
    // Serial.println("Connected to Azure!");
    auto res = mqttClient->subscribe(MQTT_SUBSCRIBE_TOPIC);
    // Serial.printf("Subscribed to Azure topic: %s, result: %s\n", MQTT_SUBSCRIBE_TOPIC, res ? "OK" : "Fail");
    Serial.printf("Connected to Azure. Subscribed to: %s, result: %s\n", MQTT_SUBSCRIBE_TOPIC, res ? "OK" : "Fail");
    idxReconnect = 0;
  }
  else
  {
    auto state = mqttClient->state();
    Serial.printf("Failed connection, rc=%d. Try again in next loop.\n", state);
    if (state == MQTT_CONNECT_BAD_CREDENTIALS)
      ensureValidSasToken(true);
    delay(3000);
  }
}

void setup()
{
  delay(2000);
  Serial.begin(115200);
  Serial.println();

  // pinMode(pinLed, OUTPUT);
  // ledOn(false);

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
  // for (size_t i = 0; i < 3; i++)
  // {
  //   ledOn(true, 250);
  //   ledOn(false, 250);
  // }

  sntp_set_sync_interval(12 * 60 * 60 * SECOND); // sync every 12 hours
  sntp_set_time_sync_notification_cb(cbSyncTime);
  configTime(0, 0, MY_NTP_SERVER); // 0, 0 because we will use TZ in the next line
  setenv("TZ", MY_TZ, 1);          // Set environment variable with your time zone
  tzset();
  Serial.print("Waiting for NTP time sync: ");
  while (msLastTimeSync == 0)
    delay(200);
  Serial.println("Time synchronized!");
  // display time on serial monitor
  getTime();
  Serial.printf("Current time: %04d-%02d-%02d %02d:%02d:%02d\n", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, ti.tm_hour, ti.tm_min, ti.tm_sec);

  // ledOn(false);

  // Azure IoT Hub
  azureSecureClient.setInsecure(); // Don't validate the TLS certificate chain (saves memory and avoids certificate expiration crashes)
  mqttClient = new PubSubClient(azureSecureClient);
  mqttClient->setServer(MQTT_HOST, 8883);
  mqttClient->setCallback(mqttCallback);
  ensureValidSasToken(true);
}

void loop()
{
  if (!mqttClient->connected())
  {
    static ulong lastReconnectAttempt = 0;
    ulong now = millis();
    if (now - lastReconnectAttempt > secReconnect[idxReconnect] * SECOND)
    {
      idxReconnect = min(idxReconnect + 1, lenReconnect - 1);
      Serial.printf("idxReconnect: %d, secReconnect: %lu\n", idxReconnect, secReconnect[idxReconnect]);
      if (idxReconnect >= 2)
        ensureValidSasToken(true);
      lastReconnectAttempt = now;
      connectToAzure();
    }
  }
  else // MQTT client is connected
  {
    // idxReconnect = 0;
    ensureValidSasToken(false);
    mqttClient->loop();
  }
  delay(10);
}
