#include <Arduino.h>
#include <stdio.h>
#include <stdarg.h>

class StringBuilder
{
private:
  char *buf_;
  size_t capacity_;
  size_t pos_;

public:
  StringBuilder(char *buf, size_t capacity)
      : buf_(buf), capacity_(capacity), pos_(0)
  {
    if (capacity_ > 0)
      buf_[0] = '\0';
  }

  bool appendf(const char *fmt, ...)
  {
    if (capacity_ == 0 || pos_ >= capacity_ - 1)
      return false;

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(buf_ + pos_, capacity_ - pos_, fmt, args);
    va_end(args);

    if (written < 0)
      return false;

    size_t avail = capacity_ - pos_ - 1;
    if (static_cast<size_t>(written) >= avail)
    {
      pos_ = capacity_ - 1;
      return false; // Truncated because buffer was full
    }

    pos_ += static_cast<size_t>(written);
    return true;
  }

  const char *c_str() const { return buf_; }
};

#define CMB_PHONE "+381661234567"
#define CMB_API_KEY "3216547"

void sendWaMsg1(const char *msg)
{
  String url = "http://api.callmebot.com/whatsapp.php?";
  url = url + "phone=" + CMB_PHONE;
  url = url + "&text=" + msg;
  url = url + "&apikey=" + CMB_API_KEY;
  Serial.println(url);
}

void setup()
{
  Serial.begin(115200);
  delay(2000);

  // // char jsonBuf[256];
  // // Serial.printf("sizeof(jsonBuf) = %lu\n", sizeof(jsonBuf));
  // Serial.println(ESP.getFreeHeap());
  // constexpr size_t maxBufLen = 2*1024;
  // char *jsonBuf;
  // jsonBuf = (char *)malloc(maxBufLen);
  // Serial.println(ESP.getFreeHeap());
  // StringBuilder sb(jsonBuf, maxBufLen);
  // sb.appendf("{\"device\":\"%s\",", "esp32-node-1");
  // sb.appendf("\"readings\":[");
  // for (int i = 0; i < 3; i++)
  //   sb.appendf("%s%d", (i > 0 ? "," : ""), (i + 1) * 10);
  // sb.appendf("]}");

  // Serial.println(sb.c_str());
  // // Output: {"device":"esp32-node-1","readings":[10,20,30]}
  // free(jsonBuf);
  // Serial.println(ESP.getFreeHeap());

  Serial.println(ESP.getFreeHeap());
  const char *msg = "Zdravo+WhatsApp+svete...";
  sendWaMsg1(msg);
  Serial.println(ESP.getFreeHeap());
}

void loop()
{
  delay(1000);
}
