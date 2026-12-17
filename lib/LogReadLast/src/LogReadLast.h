#pragma once

#include <LittleFS.h>
#include <vector>

class LogReadLast
{
private:
  static size_t lenSensors;
  static String sensors[];
  std::vector<String> *logs;

  String message;

  void readLastLines(const char *fileName, size_t maxBytes);
  void createMessage(bool isWhatsAppMsg);

public:
  // LogReadLast();
  LogReadLast() { logs = new std::vector<String>[lenSensors]; }
  void createMessage(const char *fileName, bool isWhatsAppMsg, size_t maxBytes = 1024);
  const String &getMessage() const { return message; }
};
