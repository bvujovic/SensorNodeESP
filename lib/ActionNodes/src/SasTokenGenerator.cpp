#include "SasTokenGenerator.h"

bool SasTokenGenerator::generateSasToken(long ttlSeconds, String &outToken, time_t &outExpiry, time_t now)
{
  // 1. Decode Base64 device key into raw bytes
  uint8_t decodedKey[128];
  size_t decodedKeyLen = 0;
  auto deviceKey = DEVICE_KEY_B64;
  int ret = mbedtls_base64_decode(decodedKey, sizeof(decodedKey), &decodedKeyLen,
                                  reinterpret_cast<const unsigned char *>(deviceKey), strlen(deviceKey));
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

String SasTokenGenerator::urlEncode(const String &input)
{
  String encoded = "";
  encoded.reserve(input.length() * 2);
  char buf[4];
  for (size_t i = 0; i < input.length(); i++)
  {
    uint8_t c = static_cast<uint8_t>(input[i]);
    bool isUnreserved = (c >= '0' && c <= '9') ||
                        (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                        c == '-' || c == '_' || c == '.' || c == '~';
    if (isUnreserved)
      encoded += static_cast<char>(c);
    else
    {
      snprintf(buf, sizeof(buf), "%%%02X", c);
      encoded += buf;
    }
  }
  return encoded;
}

bool SasTokenGenerator::ensureValidSasToken(bool forceRefresh)
{
  CurrentTime::update();
  auto now = time(nullptr); // epoch seconds
  // Serial.printf("epoch seconds: %lu\n", now);
  // getTime();
  auto expiredOrNearExpiry = (now < 1700000000) || (now >= (sasExpiryEpoch - REFRESH_MARGIN_SEC));
  if (forceRefresh || currentSasToken.length() == 0 || expiredOrNearExpiry)
  {
    String newToken;
    time_t newExpiry = 0;
    if (!generateSasToken(TOKEN_TTL_SEC, newToken, newExpiry, now))
    {
      Serial.println("generateSasToken false");
      return false;
    }
    currentSasToken = newToken;
    // Serial.println(currentSasToken);
    sasExpiryEpoch = newExpiry;

    // Force MQTT reconnect so the new password (SAS token) takes effect
    // if (mqttClient->connected())
    //   mqttClient->disconnect();
    // Serial.printf("SAS token refreshed; valid until epoch %ld\n", static_cast<long>(sasExpiryEpoch));
    // Serial.println(millis());
    return true;
  }
  // return true;
  return false;
}
