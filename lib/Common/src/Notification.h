#pragma once

#include "Enums.h"
#include <WString.h>
#include <array>

#if defined(BANOVO_BRDO)
#define NOTIF_ARRAY std::array<Notification, 6>
#elif defined(VRANIC)
#define NOTIF_ARRAY std::array<Notification, 3>
#endif

class Notification
{
private:
  int id;
  String name;
  bool buzz;
  bool wa_msg;
  ulong msLastSetBuzz = 0;
  ulong msLastSetWaMsg = 0;

  static NOTIF_ARRAY all;

  static bool anyHubMovementNotif;

public:
  Notification(int id, const String &name, bool buzz, bool wa_msg)
      : id(id), name(name) //, buzz(buzz), wa_msg(wa_msg)
  {
    // msLastSet... are set to 1000 - default values are set in setup(), lets say after 1sec
    if (buzz)
      setBuzz(buzz, 1000);
    if (wa_msg)
      setWaMsg(wa_msg, 1000);
  }

  // EnumNotification
  int getId() const { return id; }
  // Description
  String getName() const { return name; }
  // Type of notification: buzzer beeps
  bool getBuzz() const { return buzz; }
  // Type of notification: WhatsApp message
  bool getWaMsg() const { return wa_msg; }
  // (msec) The last time when buzz is set to true.
  ulong getMsLastSetBuzz() const { return msLastSetBuzz; }
  // (msec) The last time when wa_msg is set to true.
  ulong getMsLastSetWaMsg() const { return msLastSetWaMsg; }

  void setBuzz(bool value, ulong ms)
  {
    buzz = value;
    msLastSetBuzz = value ? ms : 0;
    setAnyHubMovementNotif();
  }
  void setWaMsg(bool value, ulong ms)
  {
    wa_msg = value;
    msLastSetWaMsg = value ? ms : 0;
    setAnyHubMovementNotif();
  }
  void setAnyHubMovementNotif()
  {
    if (id == HubMovementDetected)
      anyHubMovementNotif = buzz || wa_msg;
  }
  // Cached response if there is HubMovementDetected notif and it has buzz OR wa_msg
  static bool isAnyHubMovementNotif() { return anyHubMovementNotif; }

  // Gets the notification, given its id (EnumNotification).
  static Notification *getNotifById(EnumNotification id);

  // Returns a reference to the array of all notifications.
  static const NOTIF_ARRAY &getAll() { return all; }
};
