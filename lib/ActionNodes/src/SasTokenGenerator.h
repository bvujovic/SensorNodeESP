#pragma once

#include <Arduino.h>
#include <azure-secrets.h>
#include "mbedtls/md.h"
#include "mbedtls/base64.h"
#include "CurrentTime.h"

class SasTokenGenerator
{
private:
  String currentSasToken = "";
  time_t sasExpiryEpoch = 0;
  // static const ulong TOKEN_TTL_SEC = 8 * 60;   // time to live for SAS token (TEST VALUE)
  static const ulong TOKEN_TTL_SEC = 64 * 60;     // time to live for SAS token
  static const ulong REFRESH_MARGIN_SEC = 2 * 60; // refresh SAS token x seconds before expiry

  // URL-encode characters that break SAS query strings ('+', '/', '=', ':', etc.)
  String urlEncode(const String &input);

  bool generateSasToken(long ttlSeconds, String &outToken, time_t &outExpiry, time_t now);

public:
  bool ensureValidSasToken(bool forceRefresh = false);

  const String &getCurrentSasToken() const { return currentSasToken; }
};
