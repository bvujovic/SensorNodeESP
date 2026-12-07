//* ESP32 hub/web server: collects data via ESP-NOW from sensors,
//* stores it on LittleFS and displays it on 192.168.(0/8).80 in a web browser.
//* User can be notified with WhatsApp messages and/or buzzer.
//* Current consumption: ~150mA

#include <Arduino.h>
#include "Enums.h"                      // Define location here (BANOVO_BRDO, VRANIC)
constexpr ulong SECOND = 1000UL;        // 1 second in milliseconds
constexpr ulong MINUTE = 60UL * SECOND; // 1 minute in milliseconds

#if defined(BANOVO_BRDO)
const byte pinBuzzer = 18;
#elif defined(VRANIC)
const byte pinBuzzer = 14;
#endif

// PIR sensor on the hub: intruder detection without adding another node
const byte pinPIR = 23;                    // 16 works well
constexpr ulong PIR_COOLDOWN = 5 * MINUTE; // 5 minutes cooldown (no notifications) after PIR sensor is triggered
ulong msLastPirHigh = 0;

#include <WiFi.h>
#include <Logger.h>
Logger logger;
#include "IniParser.h"
#include "LogReadLast.h"
LogReadLast logReadLast;

#if defined(BANOVO_BRDO)
#include <CredWiFi_Vujovic.h>
#elif defined(VRANIC)
#include <CredWiFi_Vranic.h>
#endif
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h> // lib_deps = esphome/ESPAsyncWebServer-esphome @ ^3.3.0
AsyncWebServer server(80);

#include "MyBlinky.h"
MyBlinky buzzer(pinBuzzer);

#define MY_NTP_SERVER "rs.pool.ntp.org"
// https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
// Europe/Belgrade -> CET-1CEST,M3.5.0,M10.5.0/3
#define MY_TZ "CET-1CEST,M3.5.0/02,M10.5.0/03"
#include "time.h"
#include "esp_sntp.h"
time_t now; // this are the seconds since Epoch (1970) - UTC
struct tm ti;
char line[80]; // general purpose char array - formating data
#include "NotifyWhatsApp.h"
#include "SimpleEventHandler.h"
SimpleEventHandler seh;
#include "Enums.h"
#include "my_esp_now.h"

void getTime()
{
  time(&now);             // read the current time
  localtime_r(&now, &ti); // update the structure tm with the current time
}

ulong msLastTimeSync = 0;
// callback function to show when NTP was synchronized
void cbSyncTime(struct timeval *tv)
{
  Serial.printf("NTP time synched! %lu \n", msLastTimeSync = millis());
  // msLastTimeSync = millis();
  // Serial.println(msLastTimeSync);
}

#include "TimeWatcher.h"
TimeWatcher tw(ti);

const byte lastIpNumber = 80; // last byte of IP address for static IP assignment
void wifiConfig(bool isStaticIP)
{
  if (isStaticIP)
  {
    // WiFi.channel(1); // set channel to 1, so ESP-NOW and WiFi AP are on the same channel
#if defined(BANOVO_BRDO)
    IPAddress local_ip(192, 168, 0, lastIpNumber);
    IPAddress gateway(192, 168, 0, 1); // Changed from 254 to 1
#elif defined(VRANIC)
    // IPAddress local_ip(192, 168, 1, lastIpNumber);
    // IPAddress gateway(192, 168, 1, 1); // Changed from 254 to 1
    IPAddress local_ip(192, 168, 8, lastIpNumber);
    IPAddress gateway(192, 168, 8, 1); // Changed from 254 to 1
#endif
    IPAddress subnet(255, 255, 255, 0);
    IPAddress dns1(8, 8, 8, 8); // Primary public DNS
    IPAddress dns2(1, 1, 1, 1); // Secondary public DNS

    WiFi.config(local_ip, gateway, subnet, dns1, dns2);
  }
  else
    WiFi.config(IPAddress(), IPAddress(), IPAddress(), IPAddress(), IPAddress());
  // WiFi.channel(1); // set channel to 1, so ESP-NOW and WiFi AP are on the same channel
}

#define ACTION_NODES_ON (true)
#if ACTION_NODES_ON
#include "ActionNodes.h"
ActionNodes actionNodes(logger); // Create an instance of ActionNodes and pass the logger reference
#endif

void startWebServer()
{
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req)
            { req->send(LittleFS, "/ws/index.html", "text/html"); });

  server.serveStatic("/img/", LittleFS, "/ws/img/")
      .setCacheControl("max-age=604800, public, immutable"); // cache for 7 days

  server.on("/log", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        String list = req->arg("list");
        if (list == "dirs") // http://192.168.0.80/log?list=dirs
            req->send(200, "text/plain", logger.listFolders());
        if (list == "files") // http://192.168.0.80/log?list=files&dir=/2024_12
            req->send(200, "text/plain", logger.listFiles(req->arg("dir")));
        if (list == "file") // http://192.168.0.80/log?list=file&name=/2024_12/21_Sat.log
            req->send(200, "text/plain", logger.read(req->arg("name"))); });

  server.on("/sensorTypeComment", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        const char *sensor = req->arg("sensor").c_str(); // http://192.168.0.80/sensorTypeComment?sensor=EnsAht
        int sensorType = SensorType::UndefinedSensorType;
        for (size_t i = 0; i < SensorType::SensorTypeCount; i++)
            if (strcmp(ToString::SensorTypes[i], sensor) == 0)
                sensorType = i;
        req->send(200, "text/plain", ToString::SensorTypesComment[sensorType]); });

  server.on("/nots", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        if (req->hasArg("id")) // http://192.168.0.80/nots?id=B1&val=1
        {
          auto argId = req->arg("id");
          auto notifType = argId[0]; // Buzzer ('B') or WhatsApp message ('W')
          auto id = argId.substring(1).toInt();
          auto val = req->arg("val").toInt();
          auto notif = Notification::getNotifById((EnumNotification)id);
          // for (auto &&n : notifications)
          //     if (n.id == id)
          if (notif != nullptr)
          {
            if (notifType == 'B')
              notif->setBuzz(val, millis());
            else
              notif->setWaMsg(val, millis());
          }
          req->send(200, "text/plain", "");
        }
        else // http://192.168.0.80/nots
        {
            String s;
            for (auto &&n : Notification::getAll())
            {
                sprintf(line, "%d\t%s\t%d\t%d\n", n.getId(), n.getName().c_str(), n.getBuzz(), n.getWaMsg());
                s += line;
            }
            req->send(200, "text/plain", s);
        } });

  server.on("/buzzOnMinGet", HTTP_GET, [](AsyncWebServerRequest *req)
            { req->send(200, "text/plain", String(tw.getIsItOn() ? tw.getBuzzOnMin() : 0)); });
  server.on("/buzzOnMinSave", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        req->send(200, "text/plain", "");
        int min = req->arg("min").toInt(); // http://192.168.0.80/buzzOnMinSave?min=10
        tw.setBuzzOnMin(min); });

  server.on("/statusInfo", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        getLocalTime(&ti);
        strftime(line, sizeof(line), "%Y-%m-%d %H:%M:%S\n", &ti);
        auto heapSize = ESP.getHeapSize();
        auto usedHeap = heapSize - ESP.getFreeHeap();
        int percHeap = (100.0 * usedHeap / heapSize) + 0.5;
        auto storageTotal = LittleFS.totalBytes();
        // auto percStorage = 100 * LittleFS.usedBytes() / storageTotal;
        auto usedStorage = LittleFS.usedBytes();
        int percStorage = (100.0 * usedStorage / storageTotal) + 0.5;
        auto s = String("Current time: ") + line \
        + "Heap: used " + (usedHeap / 1024) + " KB / " + (heapSize / 1024) + " KB total (" + percHeap + "%)\n" \
        + "Storage: used " + (usedStorage / 1024) + " KB / " + (storageTotal / 1024) + " KB total (" + percStorage + "%)\n";
        s.replace("\n", "<br>");
        req->send(200, "text/plain", s); });

  server.on("/removeDir", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        auto dir = req->arg("dir");
        req->send(200, "text/plain", logger.removeFolder(dir) ? "1" : "0"); });

  server.on("/reset", HTTP_GET, [](AsyncWebServerRequest *req)
            {
        req->send(200, "text/plain", "Reset started");
        ESP.restart(); });

  server.begin();
}

void setup()
{
  pinMode(pinPIR, INPUT);
  Serial.begin(115200);
  Serial.println("\n*** SensorNodeESP: HUB ***");
  LittleFS.begin();
  logger.setTimeInfo(ti);
  tw.setBlinky(buzzer.getBlinky());

  // WiFi
  WiFi.mode(WIFI_AP_STA); // ESP32 has to be in this mode to be able to use ESP-NOW and Web Server at the same time
  WiFi.setTxPower(WIFI_POWER_13dBm);
  //? WiFi.persistent(false);
  WiFi.softAP("ESP_Hub", "SomeDumbPa$$22", 1, true); // hidden SSID
#if defined(BANOVO_BRDO)
  WiFi.begin(WIFI_SSID_VUJOVIC, WIFI_PASS_VUJOVIC);
#elif defined(VRANIC)
  WiFi.begin(WIFI_SSID_VRANIC, WIFI_PASS_VRANIC);
  // WiFi.begin(WIFI_SSID_MTS_UMKA, WIFI_PASS_MTS_UMKA);
  // WiFi.begin(WIFI_SSID_MTS_UMKA, WIFI_PASS_MTS_UMKA, 11); // this doesn't work
#endif
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print('.');
    delay(500);
  }
  Serial.println(" connected.");
  // Serial.print("ESP32 Web Server's IP address: ");
  // Serial.println(WiFi.localIP());
  // Serial.print("Channel: ");
  // Serial.println(WiFi.channel());

  // sntp_set_sync_interval(3 * 60 * SECOND); // TEST!!
  sntp_set_sync_interval(12 * 60 * 60 * SECOND); // sync every 12 hours
  sntp_set_time_sync_notification_cb(cbSyncTime);
  configTime(0, 0, MY_NTP_SERVER); // 0, 0 because we will use TZ in the next line
  setenv("TZ", MY_TZ, 1);          // Set environment variable with your time zone
  tzset();
  Serial.print("Waiting for NTP time sync: ");
  while (msLastTimeSync == 0)
    delay(200);
  Serial.println("Time synchronized!");
  logger.add("Info", "HUB", "HUB started");
  // Serial.println(msLastTimeSync);

  wifiConfig(true);
  startWebServer();
  // Serial.print("IP Address: ");
  // Serial.println(WiFi.localIP());
  // Serial.print("Channel: ");
  // Serial.println(WiFi.channel());

  // ESP-NOW
  if (esp_now_init() != ESP_OK)
  {
    Serial.println("Error initializing ESP-NOW");
    while (true)
      delay(100);
  }
  // uint32_t version;
  // if (esp_now_get_version(&version) == ESP_OK)
  //   Serial.printf("ESP-NOW Protocol Version: v%s", version == 1 ? "1.0" : "2.0");
  // else
  //   Serial.println("Failed to fetch ESP-NOW version");
  setPeers();
  // esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
  esp_now_register_recv_cb(OnDataRecv);
  esp_now_register_send_cb(OnDataSent);

  // // Azure IoT Hub
  // azureSecureClient.setInsecure(); // Don't validate the TLS certificate chain (saves memory and avoids certificate expiration crashes)
  // azureMqttClient.setServer(mqtt_server, mqtt_port);
  // azureMqttClient.setCallback(azureCallback);

#if ACTION_NODES_ON
  actionNodes.init();
#endif
}

String message;

void loop()
{
  // ESP-NOW: handle Simple Event messages
  if (seh.isNewMessageReceived())
  {
    // Serial.println("main hub: seh.isNewMessageReceived()");
    auto peer = seh.getPeerInfo();
    if (peer != nullptr)
    {
      // #ifdef BANOVO_BRDO
      if (peer->device == Device::ESP32BattConn)
      // #elif defined(VRANIC)
      // if (peer->device == Device::ESP32C3SuperMiniBlue)
      // #endif
      {
        auto notif = Notification::getNotifById(WaterDetected);
        if (notif != nullptr)
        {
          if (notif->getWaMsg())
          {
            // wifiConfig(false); //? test if this is necessary? probably not
            // delay(3000);
            // 💥Stan, kuhinja, sudopera:
            // VISOK NIVO VODE U SUDOPERI 💦
            auto res = NotifyWhatsApp::sendMessage("%F0%9F%92%A5+Stan,+kuhinja,+sudopera:%0AVISOK+NIVO+VODE+U+SUDOPERI!+%F0%9F%92%A6");
            if (res != CMB_OK)
              logger.add(CMB_LOG_TYPE, "HUB", NotifyWhatsApp::errorMessage(res));
            // wifiConfig(true);
          }
          if (notif->getBuzz())
            buzzer.blinkCritical();
        }
      }
#if defined(VRANIC)
      if (peer->device == Device::ESP32C3Xiao)
      {
        auto notif = GetNotif(MovementDetected);
        if (notif != nullptr)
        {
          if (notif->wa_msg)
          {
            auto res = NotifyWhatsApp::sendMessage(seh.getMessageText());
            // auto res = NotifyWhatsApp::sendMessage("Movement+detected+in+the+room!+%F0%9F%94%B4");// Not tested
            // auto res = NotifyWhatsApp::sendMessage("Movement+detected+in+the+room"); // Tested OK
            if (res != CMB_OK)
              logger.add(CMB_LOG_TYPE, "HUB", NotifyWhatsApp::errorMessage(res));
          }
          if (notif->buzz)
            buzzer.blinkCritical();
        }
      }
#endif
      logger.add(ToString::SensorTypes[peer->type], ToString::Devices[peer->device], seh.getMessageText());
    }
    seh.clearEventData();
  }

  getLocalTime(&ti);
  tw.buzzIN();

#if ACTION_NODES_ON
  actionNodes.loop();
  if (actionNodes.isNewMsgAvailableForHub())
  {
    auto msg = actionNodes.getMessageForNode(nullptr); // NULL means get message for the hub itself
    if (msg != nullptr)
    {
      IniParser parser;
      if (parser.parseString(msg->commandText))
      {
        // Serial.println("\nAll pairs:");
        // for (const auto &pair : parser.getPairs())
        //   Serial.printf("%s -> %s\n", pair.key, pair.value);

        auto strBuzzOnMin = parser.get("buzzOnMinSet");
        // Serial.println(strBuzzOnMin == nullptr);
        if (strBuzzOnMin != nullptr)
        {
          auto buzzOnMin = atoi(strBuzzOnMin);
          tw.setBuzzOnMin(buzzOnMin);
        }

        auto strNotifId = parser.get("notifId");     // EnumNotification
        auto strNotifType = parser.get("notifType"); // Buzzer (B) or WhatsApp message (W)
        auto strNotifVal = parser.get("notifVal");   // 1/0 -> ON/OFF
        if (strNotifId != nullptr && strNotifType != nullptr && strNotifVal != nullptr)
        {
          auto notifId = atoi(strNotifId);
          auto notifVal = atoi(strNotifVal);
          auto notif = Notification::getNotifById((EnumNotification)notifId);
          if (notif != nullptr)
          {
            if (strNotifType[0] == 'B')
              notif->setBuzz(notifVal, millis());
            if (strNotifType[0] == 'W')
              notif->setWaMsg(notifVal, millis());
          }
        }
        //
        auto waTest = parser.get("wa-test");
        if (waTest != nullptr)
        {
          // auto whatsAppMsg = "++SCD41%0A00:30:05%0923.7;25;657";
          // auto whatsAppMsg = "*+SCD41%0A00:30:05%09%0923.7;25;657%0A00:40:05++++23.9;25;712";
          // whatsAppMsg = "%60%60%60++SCD41%0A00:30:05%09%0923.7;25;657%0A00:40:05%09%0923.9;25;712%0A%09SCD30%60%60%60";
          // auto whatsAppMsg = "%60%60%60%0AItem%20%20%20%20Price%0A+Book%20%20%20%20$10%0A%20%2012+23%60%60%60...";

          auto folder = logger.lastFolder();
          if (folder != nullptr)
          {
            char filePath[30];
            sprintf(filePath, "/%s", folder);
            auto file = logger.lastFile(filePath);
            if (file != nullptr)
            {
              sprintf(filePath, "%s/%s", filePath, file);
              // logReadLast.readLastLines(filePath, 512);
              // logReadLast.createMessage();
              logReadLast.createMessage(filePath, true, 512);
              Serial.println(logReadLast.getMessage());
              //TODO add param to createMsg() max entries/lines per sensor

              // auto res = NotifyWhatsApp::sendMessage(logReadLast.getMessage().c_str());
              // if (res != CMB_OK)
              //   logger.add(CMB_LOG_TYPE, "HUB", NotifyWhatsApp::errorMessage(res));
            }
          }

          // auto whatsAppMsg = "++SCD41%0A23:40:14+23.7;25;709%0A23:50:15+23.7;26;742%0A%2A%2AEnsDht%0A23:40:10+22.9;32;0;825;371;3%0A23:50:10+22.9;32;0;823;363;3%0A%23%23SCD30%0A23:50:05+23.7;26;660%0A++HUB%0A";
          // auto res = NotifyWhatsApp::sendMessage(whatsAppMsg);
          // if (res != CMB_OK)
          //   logger.add(CMB_LOG_TYPE, "HUB", NotifyWhatsApp::errorMessage(res));

          // delay(25000);
          // whatsAppMsg = "%60%60%60++SCD41%0A00:30:05%09%0923.7;25;657%0A00:40:05%09%0923.9;25;712%0A%09SCD30%60%60%60";
          // res = NotifyWhatsApp::sendMessage(whatsAppMsg);
          // if (res != CMB_OK)
          //   logger.add(CMB_LOG_TYPE, "HUB", NotifyWhatsApp::errorMessage(res));
        }
      }

      // char *res;
      // if ((res = actionNodes.parseIniLine(msg->commandText, "buzzOnMinSet")) != nullptr)
      //   tw.setBuzzOnMin(atoi(res));

      // Serial.printf("[HUB] New message for hub: %s\n", msg->commandText);
      // logger.add("Azure", "HUB", (String("New action message for hub: ") + (msg->commandText)).c_str());
      delete msg; // Free memory allocated for the message
    }
    actionNodes.clearNewMsgAvailableForHub();
  }
#endif

  if (digitalRead(pinPIR) == HIGH) // for testing
  // if (digitalRead(pinPIR) == HIGH && (msLastPirHigh == 0 || (millis() - msLastPirHigh) > PIR_COOLDOWN))
  {
    // auto notif = Notification::getNotifById(HubMovementDetected);
    // if (notif != nullptr)
    if (Notification::isAnyHubMovementNotif())
    {
      auto notif = Notification::getNotifById(HubMovementDetected);
      if (notif->getWaMsg())
      {
        auto whatsAppMsg =
#if defined(BANOVO_BRDO)
            "%F0%9F%9A%B6+ESP32+Hub+(Banovo+Brdo):+Movement+detected!";
#elif defined(VRANIC)
            "ESP32+Hub+(Vranic):+Movement+detected!";
#endif
        static ulong msLastMsgSent = 0;
        if (msLastMsgSent == 0 || millis() - msLastMsgSent > 5 * MINUTE)
        {
          auto res = NotifyWhatsApp::sendMessage(whatsAppMsg);
          if (res != CMB_OK)
            logger.add(CMB_LOG_TYPE, "HUB", NotifyWhatsApp::errorMessage(res));
          msLastMsgSent = millis();
        }
      }
      if (notif->getBuzz()) // this make sense only for testing
        buzzer.blinkWarning();
    }
    msLastPirHigh = millis();
  }

  delay(10);
}
