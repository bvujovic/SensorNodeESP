#include "ActionNodes.h"
#include "MacAddresses.h"

// const int ActionNodes::x = 3;
// const int ActionNodes::y[] = {2, 3, 4};

// const ulong ActionNodes::secReconnect[] = {0, 10, 20, 60, 300};
const ulong ActionNodes::secReconnect[] = {0, 5, 10, 20, 60, 300};

const ActionNode ActionNodes::actionNodes[] = {
#if defined(BANOVO_BRDO)
    {1, macEsp32C3ZeroAnt, "macEsp32C3ZeroAnt"}
#elif defined(VRANIC)
#endif
};

// bool ActionNodes::ensureValidSasToken(bool forceRefresh)
// {
//   auto now = time(nullptr); // epoch seconds
//   // Serial.printf("epoch seconds: %lu\n", now);
//   // getTime();
//   auto expiredOrNearExpiry = (now < 1700000000) || (now >= (sasExpiryEpoch - REFRESH_MARGIN_SEC));
//   if (forceRefresh || currentSasToken.length() == 0 || expiredOrNearExpiry)
//   {
//     String newToken;
//     time_t newExpiry = 0;
//     if (!generateSasToken(TOKEN_TTL_SEC, newToken, newExpiry, now))
//     {
//       Serial.println("generateSasToken false");
//       return false;
//     }
//     currentSasToken = newToken;
//     // Serial.println(currentSasToken);
//     sasExpiryEpoch = newExpiry;

//     // Force MQTT reconnect so the new password (SAS token) takes effect
//     if (mqttClient->connected())
//       mqttClient->disconnect();
//     // Serial.printf("SAS token refreshed; valid until epoch %ld\n", static_cast<long>(sasExpiryEpoch));
//     // Serial.println(millis());
//   }
//   return true;
// }

// bool ActionNodes::generateSasToken(long ttlSeconds, String &outToken, time_t &outExpiry, time_t now)
// {
//   // 1. Decode Base64 device key into raw bytes
//   uint8_t decodedKey[128];
//   size_t decodedKeyLen = 0;
//   auto deviceKey = DEVICE_KEY_B64;
//   int ret = mbedtls_base64_decode(decodedKey, sizeof(decodedKey), &decodedKeyLen,
//                                   // reinterpret_cast<const unsigned char *>(DEVICE_KEY_B64), strlen(DEVICE_KEY_B64));
//                                   reinterpret_cast<const unsigned char *>(deviceKey), strlen(deviceKey));
//   if (ret != 0 || decodedKeyLen == 0)
//   {
//     Serial.printf("Base64 decode failed (err: %d)\n", ret);
//     return false;
//   }

//   // 2. Build sr and stringToSign: "<encoded_sr>\n<expiry>"
//   outExpiry = now + ttlSeconds;
//   String resourceUri = String(MQTT_HOST) + "/devices/" + DEVICE_ID;
//   String encodedSr = urlEncode(resourceUri);
//   String stringToSign = encodedSr + "\n" + String(static_cast<long>(outExpiry));

//   // 3. Compute HMAC-SHA256 signature
//   uint8_t hmacResult[32];
//   const mbedtls_md_info_t *mdInfo = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
//   ret = mbedtls_md_hmac(
//       mdInfo,
//       decodedKey,
//       decodedKeyLen,
//       reinterpret_cast<const unsigned char *>(stringToSign.c_str()),
//       stringToSign.length(),
//       hmacResult);
//   // Zero out sensitive key buffer
//   memset(decodedKey, 0, sizeof(decodedKey));

//   if (ret != 0)
//   {
//     Serial.printf("HMAC-SHA256 failed (err: %d)\n", ret);
//     return false;
//   }

//   // 4. Base64-encode HMAC result, then URL-encode it
//   unsigned char sigB64[128];
//   size_t sigB64Len = 0;
//   ret = mbedtls_base64_encode(sigB64, sizeof(sigB64), &sigB64Len, hmacResult, sizeof(hmacResult));
//   if (ret != 0)
//   {
//     Serial.printf("Base64 encode of signature failed (err: %d)\n", ret);
//     return false;
//   }
//   sigB64[sigB64Len] = '\0';

//   String encodedSig = urlEncode(String(reinterpret_cast<char *>(sigB64)));

//   // 5. Assemble SAS token
//   outToken = "SharedAccessSignature sr=" + encodedSr +
//              "&sig=" + encodedSig +
//              "&se=" + String(static_cast<long>(outExpiry));
//   return true;
// }

// String ActionNodes::urlEncode(const String &input)
// {
//   String encoded = "";
//   encoded.reserve(input.length() * 2);
//   char buf[4];
//   for (size_t i = 0; i < input.length(); i++)
//   {
//     uint8_t c = static_cast<uint8_t>(input[i]);
//     bool isUnreserved = (c >= '0' && c <= '9') ||
//                         (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
//                         c == '-' || c == '_' || c == '.' || c == '~';
//     if (isUnreserved)
//       encoded += static_cast<char>(c);
//     else
//     {
//       snprintf(buf, sizeof(buf), "%%%02X", c);
//       encoded += buf;
//     }
//   }
//   return encoded;
// }

ActionNodes::ActionNodes(Logger &logger)
    : logger(logger)
{
  lenReconnect = sizeof(secReconnect) / sizeof(secReconnect[0]);
}

void ActionNodes::init()
{
  // Azure IoT Hub
  azureSecureClient.setInsecure(); // Don't validate the TLS certificate chain (saves memory and avoids certificate expiration crashes)
  mqttClient = new PubSubClient(azureSecureClient);
  mqttClient->setServer(MQTT_HOST, 8883);

  // mqttClient->setCallback(azureCallback);
  mqttClient->setCallback(
      [this](char *topic, byte *payload, unsigned int length)
      {
        mqttCallback(topic, payload, length);
      });
  // connectToAzure();
  ensureValidSasToken(true);
}

void ActionNodes::loop()
{
  // Serial.print(mqttClient->connected());
  if (!mqttClient->connected())
  {
    static ulong lastReconnectAttempt = 0;
    // static size_t idxReconnect = 0;
    auto ms = millis();
    if (ms - lastReconnectAttempt > secReconnect[idxReconnect] * 1000)
    {
      // idxReconnect = (idxReconnect + 1) % lenReconnect;
      // idxReconnect = (idxReconnect + 1 < lenReconnect) ? idxReconnect + 1 : idxReconnect;
      // idxReconnect = min(idxReconnect + 1, lenReconnect - 1);
      // lastReconnectAttempt = now;
      // Serial.println(millis() / 1000);
      // connectToAzure();

      idxReconnect = min(idxReconnect + 1, lenReconnect - 1);
      Serial.printf("idxReconnect: %d, secReconnect: %lu\n", idxReconnect, secReconnect[idxReconnect]);
      if (idxReconnect >= 2)
        ensureValidSasToken(true);
      lastReconnectAttempt = ms;
      // Serial.println(millis() / 1000);
      connectToAzure();
    }
  }
  else // mqttClient is connected
  {
    if (isDisconnected)
    {
      // Serial.printf("[MQTT] Connected at %lu\n", millis() / 1000);
      isDisconnected = false;
    }
    ensureValidSasToken(false);
    mqttClient->loop();
    // Serial.print('l');
  }
}

void ActionNodes::connectToAzure()
{
  if (mqttClient->connected())
    return;

  Serial.print("Attempting Azure IoT Hub connection... ");
  // Azure requires the ClientID, Username, and SAS Token Password
  // Serial.printf("connectToAzure, token: %s\n", currentSasToken.c_str());
  if (mqttClient->connect(DEVICE_ID, MQTT_USER, sasTokenGenerator.getCurrentSasToken().c_str()))
  {
    // Serial.println("Connected to Azure!");
    // auto res = mqttClient->subscribe("devices/TestSensorHub/messages/devicebound/#");
    auto res = mqttClient->subscribe(MQTT_SUBSCRIBE_TOPIC);
    // Serial.printf("Subscribed to Azure topic: %s, result: %d\n", MQTT_SUBSCRIBE_TOPIC, res);
    Serial.printf("Connected to Azure. Subscribed to: %s, result: %s\n", MQTT_SUBSCRIBE_TOPIC, res ? "OK" : "Fail");
    idxReconnect = 0; // Reset the reconnect index on successful connection
  }
  else if (idxReconnect >= 2)
    // Serial.printf("Failed connection, rc=%d\n", mqttClient->state());
    logger.add("Azure", "HUB", (String("Failed connection to Azure IoT Hub, idx: ") + String(idxReconnect)).c_str());
}

void ActionNodes::mqttCallback(char *topic, byte *payload, unsigned int length)
{
  // Serial.printf("\n[C2D] Message arrived on topic: %s\n", topic);
  char buffer[length + 1];
  memcpy(buffer, payload, length);
  buffer[length] = '\0';
  Serial.printf("[C2D] Payload: %s\n", buffer);

  // handling 'recv=x' messages -> should Hub accept MQTT messages
  auto ptrRecv = strstr(buffer, "recv=");
  if (ptrRecv != nullptr && (ptrRecv[5] == '0' || ptrRecv[5] == '1'))
  {
    Serial.println("[C2D] Received 'recv=0' or 'recv=1' message from Azure.");
    acceptMessages = ptrRecv[5] == '1';
    // Serial.println(acceptMessages);
    return;
  }
  if (!acceptMessages)
    return;

  // Check for message burst limit
  if (millis() / ITV_BURST == lastChunk && (msLastWaNotification == 0 || millis() > msLastWaNotification + ITV_WA_NOTIFICATION))
  {
    if (++cntBurst > MAX_MSGS_IN_CHUNK)
    {
      Serial.printf("[C2D] Message burst limit reached (%d messages in %lu seconds).\n", cntBurst, ITV_BURST / 1000);
      NotifyWhatsApp::sendMessage("Azure+IoT+Hub+MQTT+Message+burst+detected.");
      msLastWaNotification = millis();
    }
  }
  else
  {
    lastChunk = millis() / ITV_BURST;
    cntBurst = 0;
  }

  // Parse JSON payload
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
    msgId = valMsgId.as<ulong>();
  else
  {
    Serial.println("No value for MsgId.");
    return;
  }

  ulong actNodeId;
  JsonVariantConst valNodeId = doc["NodeId"];
  if (valNodeId.is<ulong>())
    actNodeId = valNodeId.as<ulong>();
  else
  {
    Serial.println("No value for NodeId.");
    return;
  }

  const char *command;
  JsonVariantConst valCommand = doc["Command"];
  if (valCommand.is<const char *>())
    command = valCommand.as<const char *>();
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
}

ActionMessageToClient *ActionNodes::getMessageForNode(const uint8_t *mac)
{
  // Serial.println("getMessageForNode");
  time_t now;
  time(&now);
  for (int i = 0; i < MAX_QUEUE_SIZE; i++)
  {
    ActionMessage *msg = messages + i;
    // if (messages[i].isActive && memcmp(messages[i].targetMac, mac, 6) == 0)

    // if (msg->isActive)
    // {
    //   Serial.println(msg->messageId);
    //   Serial.println(msg->timestamp);
    //   Serial.println(msg->expiryTime);
    //   Serial.println(msg->targetMac[0]);
    //   Serial.println(msg->commandText);
    // }

    if (msg->isActive &&
        // I need active message for the hub OR for particular node (identified by MAC address)
        (mac == nullptr && msg->targetMac[0] == 0 || memcmp(msg->targetMac, mac, 6) == 0))
    {
      msg->isActive = false;
      // if (now > msg->expiryTime) // Check if message expired
      // {
      //   Serial.println("[QUEUE] Message expired.");
      //   continue; // Keep looking in case there's a newer valid message
      // }
      ActionMessageToClient *outgoingData = new ActionMessageToClient();
      outgoingData->messageId = msg->messageId;
      strncpy(outgoingData->commandText, msg->commandText, sizeof(outgoingData->commandText));
      return outgoingData;
    }
  }
  return nullptr;
}

void ActionNodes::clearNewMsgAvailableForNodesIN()
{
  // Check if there are any active messages for nodes (not the hub)
  bool hasActiveNodeMessages = false;
  for (int i = 0; i < MAX_QUEUE_SIZE; i++)
  {
    auto msg = messages + i;
    if (msg->isActive && msg->targetMac[0] != 0) // targetMac[0] != 0 means it's for a node
    {
      hasActiveNodeMessages = true;
      break;
    }
  }
  if (!hasActiveNodeMessages)
    newMsgAvailableForNode = false; // Clear the flag if no active messages for nodes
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
    if (msg->isActive && now > msg->expiryTime) // Check if message expired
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

// char *ActionNodes::parseIniLine(char *line, const char *prop)
// {
//   // e.g. x=5
//   auto n = strlen(prop);
//   Serial.println(n);
//   if (strncmp(prop, line, n) == 0) //
//     return (line[n] == '=') ? line + n + 1 : nullptr;
//   return nullptr;
// }

void ActionNodes::ensureValidSasToken(bool forceRefresh)
{
  if (sasTokenGenerator.ensureValidSasToken(forceRefresh))
  {
    if (mqttClient->connected())
    {
      mqttClient->disconnect();
      isDisconnected = true;
      // Serial.printf("[MQTT] Disconnected at %lu\n", millis() / 1000);
    }
  }
}
