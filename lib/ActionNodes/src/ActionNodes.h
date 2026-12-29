#pragma once

//* NOT TESTED AT Vranic

#include <WiFiClientSecure.h>
#include <PubSubClient.h> // lib_deps = knolleary/PubSubClient @ ^2.8
#include <ArduinoJson.h>  // bblanchon/ArduinoJson @ ^7.4.3
#include <azure-secrets.h>
#include "Logger.h"
#include "Enums.h"
#include "ActionNodesStructs.h"
#include "mbedtls/md.h"
#include "mbedtls/base64.h"

class ActionNodes
{
private:
  WiFiClientSecure azureSecureClient;
  PubSubClient *mqttClient;

  // Flags and variables set by callback for loop() to act on
  // bool newCloudCommandAvailable = false;
  String lastAction = "";

  static const ulong secReconnect[];
  // static const auto lenReconnect = sizeof(secReconnect) / sizeof(secReconnect[0]);
  size_t lenReconnect;
  size_t idxReconnect = 0;

  static const int MAX_QUEUE_SIZE = 10;
  ActionMessage messages[MAX_QUEUE_SIZE];                                 // simple array-based queue (avoids heap fragmentation on ESP32)
  void queueMessage(uint32_t msgId, const uint8_t *mac, const char *cmd); //? , int duration/interval

  bool newMsgAvailableForHub = false;  // new message available for hub to process (via MQTT)
  bool newMsgAvailableForNode = false; // new message available for any node to fetch (via ESP-NOW)

  static const int MAX_NODES_SIZE = 5;
  static const ActionNode actionNodes[];
  static const ulong HUB_ID = 0;

  String currentSasToken = "";
  time_t sasExpiryEpoch = 0;
  static const ulong TOKEN_TTL_SEC = 64 * 60;      // time to live for SAS token (64 minutes)
  static const ulong REFRESH_MARGIN_SEC = 2 * 60; // refresh SAS token 2 minutes before expiry

  bool generateSasToken(long ttlSeconds, String &outToken, time_t &outExpiry, time_t now);
  // URL-encode characters that break SAS query strings ('+', '/', '=', ':', etc.)
  String urlEncode(const String &input);

  Logger &logger;

public:
  ActionNodes(Logger &logger);

  void init();
  void loop();

  // Manage connecting/reconnecting to Azure
  void connectToAzure();
  // Handle incoming MQTT commands sent from the Azure Cloud
  void mqttCallback(char *topic, byte *payload, unsigned int length);

  ActionMessageToClient *getMessageForNode(const uint8_t *mac);
  bool isNewMsgAvailableForHub() { return newMsgAvailableForHub; }
  bool isNewMsgAvailableForNode() { return newMsgAvailableForNode; }
  void clearNewMsgAvailableForHub() { newMsgAvailableForHub = false; }
  // clear newMsgAvailableForNode if there isn't any active messages for some action node (not the hub)
  void clearNewMsgAvailableForNodesIN();

  static size_t getActionNodesCount();
  // find actionNode based on nodeId
  const ActionNode *getActionNodeById(uint32_t nodeId) const;

  char *parseIniLine(char *line, const char *prop);
  
  bool ensureValidSasToken(bool forceRefresh = false);
};
