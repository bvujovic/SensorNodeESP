#include <Arduino.h>
#include "IniParser.h"

void setup()
{
  Serial.begin(115200);
  delay(2000);

  // Test input with mixed separators (; and newlines)
  // const char *configData = "x=5; s=abc \n device_id = ESP32_01; # comment \r\n mode = AP";
  const char *configData = "notifId=2\r\nnotifType=B\r\nnotifVal=123";

  IniParser parser;
  if (parser.parseString(configData))
  {
    Serial.println("Parsed successfully!");

    // // Access specific values
    // int xVal = atoi(parser.get("x", "0"));
    // const char *sVal = parser.get("s");
    // const char *mode = parser.get("mode", "STA");

    // Serial.printf("x: %d\n", xVal);
    // Serial.printf("s: %s\n", sVal);
    // Serial.printf("mode: %s\n", mode);

    // Iterate through all pairs
    Serial.println("\nAll pairs:");
    for (const auto &pair : parser.getPairs())
      Serial.printf("%s -> %s\n", pair.key, pair.value);
  }
}

void loop()
{
  delay(100);
}
