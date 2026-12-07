#include <LittleFS.h>
#include <vector>

String sensors[] = {"SCD41", "EnsDht", "SCD30", "HUB"};
constexpr size_t lenSensors = sizeof(sensors) / sizeof(sensors[0]);
std::vector<String> logs[lenSensors];

void readLastLines(const char *fileName, size_t maxBytes = 1024)
{
  // std::vector<String> lines;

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
  while (pos > 0 && bytesRead < maxBytes)
  {
    pos--;
    file.seek(pos);
    char c = file.read();
    // Serial.print((int)c); //* prints 255, 255, 255... !? or -1, -1 ...
    bytesRead++;
    if (c == '\n')
    {
      // Serial.println("new line");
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
                // auto sensorData = line.substring(idxSensorEnd + 1);
                auto logLine = line.substring(0, idxSensorStart);
                logLine.concat(line.substring(idxSensorEnd + 1));
                logs[idxSensor].push_back(logLine);
                // logs[idxSensor].push_back(line.substring(0, idxSensorStart) + sensorData);
                // sensorData.clear();
                // logLine.clear();
              }
            }
            // sensor.clear();
          }
        }
        // lines.push_back(line);
        // line = "";
        line.clear();
      }
    }
    else if (c != '\r')
    {
      line = String(c) + line;
    }
  }

  // Include the first line if we reached the beginning of the file.
  if (line.length() > 0 && pos == 0)
  {
    // lines.push_back(line);
  }
  file.close();
  return;
}

void setup()
{
  delay(2000);
  Serial.begin(115200);
  LittleFS.begin();
  Serial.println("\n *** Read last logs");
  // Serial.printf("Total heap: %lu\n", ESP.getHeapSize() / 1024);
  Serial.printf("Free heap: %lu\n", ESP.getFreeHeap() / 1024);
  auto msStart = millis();
  // readLastLines("/2026_12/01_Tue.log", 16 * 1024);
  readLastLines("/2026_12/01_Tue.log", 256);
  Serial.printf("\nreadLastLines time: %lums\n", millis() - msStart);
  // for (size_t i = 0; i < lenSensors; i++)
  // {
  //   Serial.printf("\t%s\n", sensors[i]);
  //   // for (const String &log : logs[i])
  //   //   Serial.println(log);
  //   for (auto it = logs[i].rbegin(); it != logs[i].rend(); ++it)
  //     Serial.println(*it);
  // }

  //* Packing data from logs to a (WhatsApp) message
  Serial.printf("\nFree heap: %lu\n", ESP.getFreeHeap() / 1024);
  constexpr bool isWhatsAppMsg = true;
  constexpr auto chrSeparator = isWhatsAppMsg ? '+' : ' ';
  constexpr auto strNewLine = isWhatsAppMsg ? "%0A" : "\n";
  // auto lenNewLine = isWhatsAppMsg ? "%0A" : "\n";
  auto lenNewLine = strlen(strNewLine);

  String message;
  size_t totalLength = 0;
  for (size_t i = 0; i < lenSensors; i++)
  {
    totalLength += sensors[i].length() + 2 + lenNewLine; // +2 for 2 prefix pluses/stars
    for (auto it = logs[i].rbegin(); it != logs[i].rend(); ++it)
      totalLength += it->length() + lenNewLine;
  }
  message.reserve(totalLength);
  // Serial.printf("totalLength: %u\n", totalLength);
  // Serial.printf("totalLength: %u\n", message.length());

  for (size_t i = 0; i < lenSensors; i++)
  {
    message.concat(String("++") + sensors[i] + strNewLine);
    for (auto it = logs[i].rbegin(); it != logs[i].rend(); ++it)
    {
      it->replace('\t', chrSeparator);
      message.concat(*it);
      message.concat(strNewLine);
    }
  }
  Serial.println(message);
  // Serial.printf("totalLength: %d\n", message.length());
  message.clear();
  // Serial.printf("totalLength: %d\n", message.length());

  Serial.printf("\nFree heap: %lu\n", ESP.getFreeHeap() / 1024);
  // free memory for logs
  for (size_t i = 0; i < lenSensors; i++)
  {
    // for (auto &&it : logs[i])
    //   it.clear();
    logs[i].clear();
  }
  Serial.printf("Free heap: %lu\n", ESP.getFreeHeap() / 1024);
}

// ulong msDisplayFreeHeap = 0;

void loop()
{
  delay(1000);
  // if (millis() > msDisplayFreeHeap + 10000)
  // {
  //   Serial.printf("Free heap: %lu\n", ESP.getFreeHeap() / 1024);
  //   msDisplayFreeHeap = millis();
  // }
}