#include "CurrentTime.h"

struct tm CurrentTime::timeInfo = {};
bool CurrentTime::isTimeSynched = false;
ulong CurrentTime::msLastUpdate = 0;

void CurrentTime::init()
{
  sntp_set_sync_interval(12 * 60 * 60 * SECOND); // sync every 12 hours
  sntp_set_time_sync_notification_cb(cbSyncTime);
  configTime(0, 0, CURR_TIME_NTP_SERVER); // 0, 0 because we will use TZ in the next line
  setenv("TZ", CURR_TIME_TZ, 1); // Set environment variable with your time zone
  tzset();
}

void CurrentTime::cbSyncTime(struct timeval *tv)
{
  isTimeSynched = true;
  Serial.printf("NTP time synchronized! %lu \n", millis());
}

bool CurrentTime::update()
{
  if (millis() < msLastUpdate + 250)
    return true;
  msLastUpdate = millis();
  // Serial.print('#'); // print '#' to indicate that the time update is being attempted
  return getLocalTime(&timeInfo);
}
