#pragma once

#include <LittleFS.h>

/// @brief Logger object will read and write messages to files and retrieve data about file system.
class Logger
{
private:
  // @brief Buffer to hold formatted time strings or file paths.
  char strBuffer[25];
  // @brief Structure to hold time information for log entries.
  // struct tm ti;

public:
  // void setTimeInfo(const struct tm &ti) { this->ti = ti; }

  // @brief Read the content of a file and return it as a String.
  String read(const String &fileName);

  // @brief Add an entry to the log file. The log entry will contain the current time, type, device, and message.
  // @param type The type of the log entry (e.g., "INFO", "ERROR", etc.).
  // @param device The device associated with the log entry.
  // @param message The message to be logged.
  // @param timeWSec Whether to include seconds in the time stamp.
  bool add(const char *type, const char *device, const char *message, bool timeWSec = true);
  // // Pisanje teksta (stari sadrzaj se brise) u fajl sa prosledjenim imenom.
  // static bool write(const String &fileName, const String &text) { return _write(fileName, text, "w"); }

  // @brief List all folders in the root directory of the file system, excluding specific folders like the web server folder.
  String listFolders();
  //
  const char *lastFolder();
  // 
  const char *lastFile(const char *folderName);
  // @brief List all files in a specified folder.
  String listFiles(const String &folderName);
  // @brief Remove a specified folder and its contents from the file system.
  bool removeFolder(const String &folder);
  // @brief Get the total size of the file system in kilobytes.
  size_t getTotalKB() { return LittleFS.totalBytes() / 1024; }
  // @brief Get the used size of the file system in kilobytes.
  size_t getUsedKB() { return LittleFS.usedBytes() / 1024; }
};
