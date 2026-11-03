#include <esp_now.h>
#include <WiFi.h>
#include "MacAddresses.h"

// uint8_t hubAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const uint8_t *macHub = macEsp32BanovoBrdoHub;

const int secSleepInterval = 60;
const ulong MICROSEC = 1000000ULL;

// // Preserved in RTC memory across deep sleep cycles
// RTC_DATA_ATTR int sleepIntervalSec = 300; // Default 5 minutes

// // Structure to receive data from the Hub
// typedef struct struct_message
// {
//     char command[32];
//     int newInterval;
// } struct_message;
// struct_message incomingData;
#include "ActionNodesStructs.h"
ActionMessageToClient incomingData;

volatile bool responseReceived = false;

// -------------------------------------------------------------------
// ESP-NOW Receive Callback
// -------------------------------------------------------------------
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingDataPtr, int len)
{
    if (len == sizeof(incomingData))
    {
        memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));
        responseReceived = true;
    }
}

// -------------------------------------------------------------------
// Setup (Main Execution Flow)
// -------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    delay(100);

    // Initialize Wi-Fi in Station mode (required for ESP-NOW)
    WiFi.mode(WIFI_STA);

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK)
    {
        Serial.println("[ESP-NOW] Initialization Failed");
        // Fallback to sleep to try again later
        esp_sleep_enable_timer_wakeup((uint64_t)secSleepInterval * MICROSEC);
        esp_deep_sleep_start();
    }

    // Register receive callback
    esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));

    // Register the Hub as a peer
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, macHub, 6);
    peerInfo.channel = 0;     // Must match the Hub's Wi-Fi channel
    peerInfo.encrypt = false; // Set to true if you configure PMK/LMK keys

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("[ESP-NOW] Failed to add Hub as peer");
    }

    // 1. Send the poll request ("PING") to the Hub
    const char *pollMsg = "CHECK_QUEUE";
    esp_err_t result = esp_now_send(macHub, (uint8_t *)pollMsg, strlen(pollMsg));

    if (result == ESP_OK)
    {
        Serial.println("[ESP-NOW] Poll request sent to Hub. Waiting for response...");
    }
    else
    {
        Serial.println("[ESP-NOW] Error sending poll request.");
    }

    // 2. Wait up to 250 milliseconds for the Hub to send any queued messages
    ulong startTime = millis();
    while (millis() - startTime < 250)
    {
        // print resp time
        // Serial.print("[ESP-NOW] Response time: ");
        // Serial.println(millis() - startTime);
        Serial.printf("[ESP-NOW] Response time: %lu ms\n", millis() - startTime);
        if (responseReceived)
        {
            Serial.printf("[ESP-NOW] Received command from Hub: %s\n", incomingData.commandText);

            // // Example: Update sleep interval if a new one was sent
            // if (incomingData.newInterval > 10)
            // {
            //     sleepIntervalSec = incomingData.newInterval;
            //     Serial.printf("[RTC] Sleep interval updated to %d seconds\n", sleepIntervalSec);
            // }
            break; // Exit the wait loop early
        }
        delay(5); // Yield to ESP-NOW background tasks
    }

    if (!responseReceived)
    {
        Serial.println("[ESP-NOW] No new commands queued on the Hub.");
    }

    // 3. Go back to Deep Sleep
    Serial.printf("[POWER] Entering deep sleep for %d seconds...\n", secSleepInterval);
    Serial.flush();

    esp_sleep_enable_timer_wakeup(secSleepInterval * MICROSEC);
    esp_deep_sleep_start();
}

void loop() {}
