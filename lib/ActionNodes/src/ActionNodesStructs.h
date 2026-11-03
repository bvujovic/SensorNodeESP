#include <time.h>

// What the Hub stores in its memory queue
struct ActionMessage
{
    bool isActive;        // Flag to know if this slot is taken
    ulong messageId;      // Unique ID from Azure
    time_t timestamp;     // When it was received (Epoch)
    time_t expiryTime;    // Drop message if current time > expiryTime
    uint8_t targetMac[6]; // Fast MAC address matching
    char commandText[32]; // e.g., "wake_node"
    // int newSleepInterval;       // e.g., 300
};

// What gets sent via ESP-NOW to the Action client
typedef struct ActionMessageToClient
{
    ulong messageId;
    char commandText[32];
    // int newSleepInterval;
} ActionMessageToClient;

struct ActionNode
{
    uint id;
    // uint8_t mac[6];
    const uint8_t *mac; // pointer to the MAC address from MacAddresses.h
    // char commandText[16];
    const char *name;
};