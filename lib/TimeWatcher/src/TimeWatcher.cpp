#include "TimeWatcher.h"
#include "CurrentTime.h"

void TimeWatcher::buzzIN()
{
  if (nextPossibleBuzzMillis > millis())
    return;
  CurrentTime::update();
  auto ti = CurrentTime::getTimeInfo();
  // nextPossibleBuzzMillis = millis() + (60 - ti.tm_sec) * SECOND;
  // nextPossibleBuzzMillis = ti.tm_sec < 5 ? 0 : millis() + (60 - ti.tm_sec - 5) * SECOND;
  nextPossibleBuzzMillis = millis() + (60 - ti.tm_sec - 5) * SECOND;
  if (isItOn && ti.tm_sec == 0 && prevMinutesBuzzIN != ti.tm_min)
  {
    prevMinutesBuzzIN = ti.tm_min;
    if (ti.tm_min % 10 == 0)
    {
      for (BuzzData b : buzzes)
        if (b.minutes == ti.tm_min && b.minutes % buzzOnMin == 0)
          buzzer->blink(b.itvBuzz, b.countBuzz);
    }
    else if (buzzOnMin == 5 && ti.tm_min % 5 == 0)
      buzzer->blink(100, 2);
  }
}

void TimeWatcher::setIsItOn(bool on)
{
  if (isItOn != on)
  {
    isItOn = on;
    prevMinutesBuzzIN = TW_PREV_MIN_DEF;
  }
}

void TimeWatcher::setBuzzOnMin(byte buzzOnMin)
{
  setIsItOn(buzzOnMin > 0);
  for (byte o : buzzOnMinOptions)
    if (buzzOnMin == o)
      this->buzzOnMin = buzzOnMin;
}
