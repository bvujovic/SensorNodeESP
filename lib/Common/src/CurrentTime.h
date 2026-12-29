#pragma once

#include <Arduino.h>
#include "time.h"
#include "esp_sntp.h"
#include "Enums.h"

#define CURR_TIME_NTP_SERVER "rs.pool.ntp.org"
// https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
// Europe/Belgrade -> CET-1CEST,M3.5.0,M10.5.0/3
#define CURR_TIME_TZ "CET-1CEST,M3.5.0/02,M10.5.0/03"

// The CurrentTime "static" class provides functionality to initialize and manage the current time
// using SNTP (Simple Network Time Protocol) and time zone settings.
class CurrentTime
{
private:
  static struct tm timeInfo;
  static bool isTimeSynched;
  static ulong msLastUpdate;

public:
  CurrentTime() = delete; // delete default constructor

  // Initialize the SNTP client and set the time zone
  static void init();

  // Callback function to show when NTP was synchronized
  static void cbSyncTime(struct timeval *tv);

  // static struct tm getTimeInfo() { return timeInfo; }
  static const struct tm &getTimeInfo() { return timeInfo; }

  static bool getIsTimeSynched() { return isTimeSynched; }

  // Update the structure tm with the current time
  static bool update();
};
