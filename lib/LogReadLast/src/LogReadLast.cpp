#include "LogReadLast.h"
#include "Enums.h"

String LogReadLast::sensors[] = {
#if defined(BANOVO_BRDO)
    "SCD41", "EnsDht", "SCD30", "HUB"
#elif defined(VRANIC)
    "HUB"
#endif
};
size_t LogReadLast::lenSensors = sizeof(sensors) / sizeof(sensors[0]);

void LogReadLast::readLastLines(const char *fileName, size_t maxBytes)
{
  if (fileName == nullptr || fileName[0] == '\0')
  {
    Serial.println("File name cannot be empty.");
    return;
  }
  if (!LittleFS.exists(fileName))
  {
    Serial.println("File NOT found.");
    return;
  }

  auto file = LittleFS.open(fileName, "r");
  if (!file)
  {
    Serial.println("Open file error.");
    return;
  }
  // else
  // {
  //   String s = file.readString();
  //   Serial.println(s);
  // }

  auto fileSize = file.size();
  if (fileSize == 0)
  {
    Serial.println("File is EMPTY.");
    file.close();
    return;
  }
  else
    Serial.printf("File size: %lu\n", fileSize);

  auto pos = fileSize;
  auto bytesRead = 0;
  String line;
  String separator = "  ";
  while (pos > 0 && bytesRead < maxBytes)
  {
    pos--;
    file.seek(pos);
    char c = file.read();
    bytesRead++;
    if (c == '\n')
    {
      if (line.length() > 0)
      {
        // Serial.println(line);
        auto idxSensorStart = line.indexOf('\t');
        if (idxSensorStart != -1)
        {
          idxSensorStart++;
          auto idxSensorEnd = line.indexOf('\t', idxSensorStart);
          if (idxSensorEnd != -1)
          {
            auto sensor = line.substring(idxSensorStart, idxSensorEnd);
            // Serial.printf("|%s|\n", sensor);
            auto idxSensor = -1;
            for (size_t i = 0; i < lenSensors; i++)
              if (sensor.equals(sensors[i]))
              {
                idxSensor = i;
                break;
              }
            if (idxSensor != -1)
            {
              // logs[idxSensor].push_back(line);
              idxSensorEnd++;
              idxSensorEnd = line.indexOf('\t', idxSensorEnd);
              if (idxSensorEnd != -1)
              {
                auto logLine = line.substring(0, idxSensorStart - 1); // get time
                logLine.concat(separator + line.substring(idxSensorEnd + 1));
                logs[idxSensor].push_back(logLine);
              }
            }
          }
        }
        line.clear();
      }
    }
    else if (c != '\r')
    {
      line = String(c) + line;
    }
  }
}

void LogReadLast::createMessage(const char *fileName, bool isWhatsAppMsg, size_t maxBytes)
{
  readLastLines(fileName, maxBytes);
  createMessage(isWhatsAppMsg);
}

void LogReadLast::createMessage(bool isWhatsAppMsg)
{
  // Serial.printf("\nFree heap: %lu\n", ESP.getFreeHeap() / 1024);
  // auto chrSeparator = isWhatsAppMsg ? '+' : ' ';
  auto strNewLine = isWhatsAppMsg ? "%0A" : "\n";
  auto lenNewLine = strlen(strNewLine);
  // definition of the first line (caption)
  message = String("Sensor Node HUB - "
#if defined(BANOVO_BRDO)
                   "Banovo Brdo"
#elif defined(VRANIC)
                   "Vranić"
#endif
                   ) +
            strNewLine;
  if (isWhatsAppMsg)
    message.replace(' ', '+');
  size_t totalLength = message.length();
  for (size_t i = 0; i < lenSensors; i++)
  {
    totalLength += sensors[i].length() + 2 + lenNewLine; // +2 for 2 prefix pluses/stars
    for (auto it = logs[i].rbegin(); it != logs[i].rend(); ++it)
      totalLength += it->length() + lenNewLine;
  }
  message.reserve(totalLength);
  // Serial.printf("totalLength: %u, message.length(): %u\n", totalLength, message.length());

  for (size_t i = 0; i < lenSensors; i++)
  {
    message.concat(String(isWhatsAppMsg ? "++" : "  ") + sensors[i] + strNewLine);
    for (auto it = logs[i].rbegin(); it != logs[i].rend(); ++it)
    {
      if (isWhatsAppMsg)
        it->replace(' ', '+');
      message.concat(*it);
      message.concat(strNewLine);
    }
  }
  // Serial.println(message);
  // Serial.printf("totalLength: %d\n", message.length());

  // Serial.printf("\nFree heap: %lu\n", ESP.getFreeHeap() / 1024);
  // free memory for logs
  for (size_t i = 0; i < lenSensors; i++)
  {
    // for (auto &&it : logs[i])
    //   it.clear();
    logs[i].clear();
  }
  // Serial.printf("Free heap: %lu\n", ESP.getFreeHeap() / 1024);
}
