#pragma once

#include "Blinky.h" // https://github.com/bvujovic/ArduinoLibs/tree/main/Blinky

#define TW_BUZZONMIN_DEF (10)
#define TW_PREV_MIN_DEF (123)

struct BuzzData
{
  BuzzData(byte minutes, byte countBuzz, ulong itvBuzz)
      : minutes(minutes), countBuzz(countBuzz), itvBuzz(itvBuzz)
  {
  }
  byte minutes;
  byte countBuzz;
  ulong itvBuzz;
};

class TimeWatcher
{
private:
  BuzzData buzzes[6] = {
      BuzzData(0, 2, 1000),
      BuzzData(10, 1, 333),
      BuzzData(20, 2, 333),
      BuzzData(30, 1, 1000),
      BuzzData(40, 1, 333),
      BuzzData(50, 2, 333)};
  Blinky *buzzer = NULL;
  byte prevMinutesBuzzIN = TW_PREV_MIN_DEF; // previous value of minutes when buzzIN() was called
  // tm &ti;
  byte buzzOnMinOptions[4] = {5, 10, 30, 60};
  byte buzzOnMin = TW_BUZZONMIN_DEF; // Buzzing interval in minutes
  bool isItOn = false;               // ON or OFF. OFF - no buzzing. ON - buzzing will be done according to buzzOnMin.
  ulong nextPossibleBuzzMillis = 0;  // Next possible time (in millis()) when buzzIN() can be called. This is to avoid calling buzzIN() multiple times for the same minute (as long as sec==0).

public:
  // TimeWatcher(tm &ti) : ti(ti) {}
  void setBlinky(Blinky *b) { buzzer = b; }
  void buzzIN(); // Buzz if needed. This method should be called in loop() function.
  void setIsItOn(bool on);
  bool getIsItOn() { return isItOn; }
  void setBuzzOnMin(byte buzzOnMin);
  byte getBuzzOnMin() { return buzzOnMin; }
};
