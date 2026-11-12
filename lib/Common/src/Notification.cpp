#include "Notification.h"

//* Adjust the number of notifications based on the device type in header file - when add/remove notifications
NOTIF_ARRAY Notification::all = {{
#if defined(BANOVO_BRDO)
    {WaterDetected, "Water detected", 1, 1},
    {CO2_800, "CO2 >= 800", 0, 0},
    {AQI4, "Air quality: AQI >= 4", 0, 0},
    {ECO2_1000, "Air quality: ECO2 >= 1000", 0, 0},
    {AQI5, "Air quality: AQI >= 5", 0, 0},
#elif defined(VRANIC)
    {MovementDetected, "Movement detected", 1, 1},
    {CO2_800, "CO2 >= 1000", 0, 0},
#endif
    {HubMovementDetected, "HUB: Movement detected", 0, 0},
}};

bool Notification::anyHubMovementNotif = false;

Notification *Notification::getNotifById(EnumNotification id)
{
  for (auto &&n : all)
    if (n.id == id)
      return &n;
  return nullptr;
}
