#include <time.h>

constexpr int commandTextLength = 50;

// What the Hub stores in its memory queue
struct ActionMessage
{
  bool isActive;                       // Flag to know if this slot is taken
  ulong messageId;                     // Unique ID from Azure
  time_t timestamp;                    // When it was received (Epoch)
  time_t expiryTime;                   // Drop message if current time > expiryTime
  uint8_t targetMac[6];                // Fast MAC address matching
  char commandText[commandTextLength]; // e.g., "wake_node"
};

// What gets sent via ESP-NOW to the Action client
typedef struct ActionMessageToClient
{
  ulong messageId;
  char commandText[commandTextLength];
} ActionMessageToClient;

struct ActionNode
{
  uint id;
  const uint8_t *mac; // pointer to the MAC address from MacAddresses.h
  const char *name;
};
