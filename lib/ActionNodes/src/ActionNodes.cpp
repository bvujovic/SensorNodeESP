#include "ActionNodes.h"
#include "MacAddresses.h"

// const int ActionNodes::x = 3;
// const int ActionNodes::y[] = {2, 3, 4};

// const ActionNodes::Device ActionNodes::devices[] = {
//     {{0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33}, "Device 1"},
//     {{0xAA, 0xBB, 0xCC, 0x44, 0x55, 0x66}, "Device 2"}};

const ActionNode ActionNodes::actionNodes[] = {
#if defined(BANOVO_BRDO)
    // {1, {0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33}, "Device 1"}
    {1, macEsp32C3ProMini1, "ESP32C3ProMini"}
#elif defined(VRANIC)
#endif
};

ActionNodes::ActionNodes(Logger &logger)
    : logger(logger)
{
  // azureMqttClient = new PubSubClient(azureSecureClient);

  // #if defined(BANOVO_BRDO)
  //   actNodes[0].mac = macEsp32C3ProMini1;
  //   actNodes[0].name = "ESP32C3ProMini";
  //   actNodes[1] = {
  //     mac : macEsp32C3Zero,
  //     name : "ESP32C3Zero"
  //   };
  // #elif defined(VRANIC)
  // #endif
}

void ActionNodes::init()
{
  // Azure IoT Hub
  azureSecureClient.setInsecure(); // Don't validate the TLS certificate chain (saves memory and avoids certificate expiration crashes)
  azureMqttClient = new PubSubClient(azureSecureClient);
  azureMqttClient->setServer(SECRET_MQTT_SERVER, 8883);

  // azureMqttClient->setCallback(azureCallback);
  azureMqttClient->setCallback(
      [this](char *topic, byte *payload, unsigned int length)
      {
        mqttCallback(topic, payload, length);
        // Serial.println("mqttCallback end 2");
      });
}

void ActionNodes::loop()
{
  // Serial.print(azureMqttClient->connected());
  if (!azureMqttClient->connected())
  {
    static ulong lastReconnectAttempt = 0;
    ulong now = millis();
    if (now - lastReconnectAttempt > 10000) //* make this interval longer after a few tries
    {
      lastReconnectAttempt = now;
      connectToAzure();
    }
  }
  else
  {
    azureMqttClient->loop();
    // Serial.print('l');
  }
}

void ActionNodes::connectToAzure()
{
  if (azureMqttClient->connected())
    return;

  Serial.print("Attempting Azure IoT Hub connection... ");

  // Azure requires the ClientID, Username, and SAS Token Password
  if (azureMqttClient->connect(SECRET_DEVICE_ID, SECRET_MQTT_USER, SECRET_SAS_TOKEN))
  {
    Serial.println("Connected to Azure!");
    auto res = azureMqttClient->subscribe("devices/TestSensorHub/messages/devicebound/#");
    Serial.printf("Subscribed to Azure topic: %s, result: %d\n", "devices/TestSensorHub/messages/devicebound/#", res);
  }
  else
    Serial.printf("Failed connection, rc=%d. Try again in next loop.\n", azureMqttClient->state());
}

// void ActionNodes::mqttCallback(char *topic, byte *payload, unsigned int length)
// {
//   String s = "azureCallback";
//   Serial.print("Cloud message arrived on topic: ");
//   Serial.println(topic);
//   if (length > 0)
//   {
//     // print payload on serial monitor
//     Serial.print("Payload: ");
//     char payloadStr[320];
//     memcpy(payloadStr, payload, length);
//     payloadStr[length] = '\0';
//     Serial.println(payloadStr);

//     // Serial.printf("Command buffered for battery node: %c\n", pendingCommandPayload);
//     // s += String(" - Command buffered for battery node: ") + (char)pendingCommandPayload;
//     s += String(" - Command buffered for battery node: ") + String(payloadStr);
//     logger.add("Azure", "HUB", s.c_str());
//   }
// }

void ActionNodes::mqttCallback(char *topic, byte *payload, unsigned int length)
{
  // 1. Null-terminate raw byte array safely
  char buffer[length + 1];
  memcpy(buffer, payload, length);
  buffer[length] = '\0';

  Serial.printf("\n[C2D] Message arrived on topic: %s\n", topic);
  Serial.printf("[C2D] Payload: %s\n", buffer);

  // 2. Parse JSON payload
  // StaticJsonDocument<256> doc;
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, buffer);

  if (error)
  {
    Serial.printf("[C2D] Failed to parse JSON: %s\n", error.c_str());
    return;
  }

  ulong msgId;
  JsonVariantConst valMsgId = doc["MsgId"];
  if (valMsgId.is<ulong>())
  {
    msgId = valMsgId.as<ulong>();
    printf("msgId: %lu\n", msgId);
  }
  else
  {
    Serial.println("No value for MsgId.");
    return;
  }

  ulong actNodeId;
  JsonVariantConst valNodeId = doc["NodeId"];
  if (valNodeId.is<ulong>())
  {
    actNodeId = valNodeId.as<ulong>();
    printf("actNodeId: %lu\n", actNodeId);
  }
  else
  {
    Serial.println("No value for NodeId.");
    return;
  }

  const char *command;
  JsonVariantConst valCommand = doc["Command"];
  if (valCommand.is<const char *>())
  {
    command = valCommand.as<const char *>();
    printf("Command: %s\n", command);
  }
  else
  {
    Serial.println("No value for Command.");
    return;
  }
  if (actNodeId == HUB_ID)
    queueMessage(msgId, nullptr, command);
  else
  {
    auto actNode = getActionNodeById(actNodeId);
    if (actNode != nullptr)
      queueMessage(msgId, actNode->mac, command);
  }
  // Serial.println("mqttCallback end 1");
}

ActionMessageToClient *ActionNodes::getMessageForNode(uint8_t *mac)
{
  Serial.println("getMessageForNode");
  time_t now;
  time(&now);
  for (int i = 0; i < MAX_QUEUE_SIZE; i++)
  {
    ActionMessage *msg = messages + i;
    // if (messages[i].isActive && memcmp(messages[i].targetMac, mac, 6) == 0)

    if (msg->isActive)
    {
      Serial.println(msg->messageId);
      Serial.println(msg->timestamp);
      Serial.println(msg->expiryTime);
      Serial.println(msg->targetMac[0]);
      Serial.println(msg->commandText);
    }

    if (msg->isActive &&
        (mac == nullptr && msg->targetMac[0] == 0 || memcmp(msg->targetMac, mac, 6) == 0))
    {
      msg->isActive = false;
      // if (now > msg->expiryTime) // Check if message expired
      // {
      //   Serial.println("[QUEUE] Message expired.");
      //   continue; // Keep looking in case there's a newer valid message
      // }
      ActionMessageToClient* outgoingData = new ActionMessageToClient();
      outgoingData->messageId = msg->messageId;
      strncpy(outgoingData->commandText, msg->commandText, sizeof(outgoingData->commandText));
      return outgoingData;
    }
  }
  return nullptr;
}

size_t ActionNodes::getActionNodesCount()
{
  return sizeof(actionNodes) / sizeof(actionNodes[0]);
}

const ActionNode *ActionNodes::getActionNodeById(uint32_t nodeId) const
{
  auto n = getActionNodesCount();
  for (size_t i = 0; i < n; ++i)
  {
    if (actionNodes[i].id == nodeId)
      return &actionNodes[i];
  }
  return nullptr;
}

void ActionNodes::queueMessage(uint32_t msgId, const uint8_t *mac, const char *cmd)
{
  time_t now;
  time(&now); // Get current epoch time

  // Find an empty slot in the queue
  for (int i = 0; i < MAX_QUEUE_SIZE; i++)
  {
    ActionMessage *msg = messages + i;
    if(msg->isActive && now > msg->expiryTime) // Check if message expired
    {
      Serial.printf("[QUEUE] Message (id=%lu) expired and removed from queue.\n", msg->messageId);
      msg->isActive = false; // Mark the slot as inactive
    }
    if (!msg->isActive)
    {
      msg->isActive = true;
      msg->messageId = msgId;
      msg->timestamp = now;
      msg->expiryTime = now + 5 * 60; // Message expires in 5 minutes
      if (mac != nullptr)
      {
        memcpy(msg->targetMac, mac, 6);
        newMsgAvailableForNode = true; // New message available for node to fetch (via ESP-NOW)
      }
      else // mac is nullptr -> this message is for the hub itself
      {
        msg->targetMac[0] = 0;
        newMsgAvailableForHub = true; // New message available for hub to process (via MQTT)
      }
      strncpy(msg->commandText, cmd, sizeof(msg->commandText) - 1);
      // msg->newSleepInterval = interval;
      Serial.printf("[QUEUE] Message (id=%lu) queued for node.\n", msgId);
      return;
    }
  }
  Serial.println("[QUEUE] Error: Queue is full!");
  logger.add("Azure", "HUB", "Error: Action messages queue is full!");
}
