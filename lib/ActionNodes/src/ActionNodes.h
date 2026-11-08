#pragma once

//* (bug) Connection to Azure drops after 1.5-2 seconds (works well at BanovoBrdo, but not at Vranic)

#include <WiFiClientSecure.h>
#include <PubSubClient.h> // lib_deps = knolleary/PubSubClient @ ^2.8
#include <ArduinoJson.h>  // bblanchon/ArduinoJson @ ^7.4.3
#include <azure-secrets.h>
#include "Logger.h"
#include "Enums.h"
#include "ActionNodesStructs.h"

class ActionNodes
{
private:
  WiFiClientSecure azureSecureClient;
  // PubSubClient azureMqttClient(azureSecureClient);
  PubSubClient *azureMqttClient;

  // Flags and variables set by callback for loop() to act on
  // bool newCloudCommandAvailable = false;
  String lastAction = "";

  // int hubBeepOnMin = -1; // how often should hub beep

  // // Remote Node Wake Queue Variables
  // bool hasPendingCommand = false;
  // uint8_t pendingCommandPayload = 0;

  // define a simple array-based queue (avoids heap fragmentation on ESP32)
  static const int MAX_QUEUE_SIZE = 10;
  ActionMessage messages[MAX_QUEUE_SIZE];
  void queueMessage(uint32_t msgId, const uint8_t *mac, const char *cmd); //? , int duration/interval

  bool newMsgAvailableForHub = false;  // new message available for hub to process (via MQTT)
  bool newMsgAvailableForNode = false; // new message available for node to fetch (via ESP-NOW)

  static const int MAX_NODES_SIZE = 5;
  // ActionNode actNodes[MAX_NODES_SIZE];

  static const ActionNode actionNodes[];
  static const ulong HUB_ID = 0;

  // static const ActionNode actNodes2[] = {
  //     {macEsp32C3Zero, "Living Room"},
  //     // { 2, "Kitchen" },
  //     // { 3, "Balcony" }
  // };

  // struct Device
  // {
  //   uint8_t mac[6];
  //   const char *name;
  // };

  // const Device devices[];

  // static const int x;
  // static const int y[];
  // static const Device devices[];

  // static const Device devices[] = {
  //     {{0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33}, "Device 1"},
  //     {{0xAA, 0xBB, 0xCC, 0x44, 0x55, 0x66}, "Device 2"}};

  Logger &logger;

  // static constexpr size_t DEVICE_COUNT = sizeof(actionNodes) / sizeof(actionNodes[0]);

public:
  ActionNodes(Logger &logger);

  void init();
  void loop();

  // Manage connecting/reconnecting to Azure
  void connectToAzure();
  // Handle incoming MQTT commands sent from the Azure Cloud
  void mqttCallback(char *topic, byte *payload, unsigned int length);

  ActionMessageToClient *getMessageForNode(uint8_t *mac);
  // getters
  bool isNewMsgAvailableForHub() { return newMsgAvailableForHub; }
  bool isNewMsgAvailableForNode() { return newMsgAvailableForNode; }
  void clearNewMsgAvailableForHub() { newMsgAvailableForHub = false; }
  static size_t getActionNodesCount();
  // find actionNode based on nodeId
  const ActionNode *getActionNodeById(uint32_t nodeId) const;

  // // Change how often should hub beep. -1: no changes, 0: turn off beeps, >0 (e.g. 10) beep every x minutes
  // int getHubBeepOnMin() { return hubBeepOnMin; }

  char *parseIniLine(char *line, const char *prop);
};
