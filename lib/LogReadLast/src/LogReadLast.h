#pragma once

#include <LittleFS.h>
#include <vector>

class LogReadLast
{
private:
  // static constexpr String sensorsd[] = {"", ""};

  // String sensors[] = {"SCD41", "EnsDht", "SCD30", "HUB"};
  static String sensors[]; // = {"SCD41", "EnsDht", "SCD30", "HUB"};
  // constexpr size_t lenSensors = sizeof(sensors) / sizeof(sensors[0]);
  static size_t lenSensors;
  // std::vector<String> logs[lenSensors];
  std::vector<String> *logs;

  String message;

  void readLastLines(const char *fileName, size_t maxBytes = 1024);
  void createMessage(bool isWhatsAppMsg);

public:
  // LogReadLast();
  LogReadLast() { logs = new std::vector<String>[lenSensors]; }
  void createMessage(const char *fileName, bool isWhatsAppMsg, size_t maxBytes = 1024);
  const String &getMessage() const { return message; }
};
