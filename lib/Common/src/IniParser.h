#pragma once

#include <vector>

class IniParser
{
public:
  struct KeyValuePair
  {
    char *key;
    char *value;
  };

  // Parses raw string input (handles \r\n, \n, and ';' interchangeably)
  bool parseString(const char *input);

  // Overload for std::string-less convenience or char arrays
  bool parseString(char *input);

  // Retrieve value by key with a fallback default
  // const char *get(const char *key, const char *defaultValue = "") const;
  const char *get(const char *key, const char *defaultValue = nullptr) const;

  // int getInt(const char *key, const char *defaultValue = "") const
  // {
  //   return atoi(get(key, defaultValue));
  // }

  // // Helper to strip leading/trailing whitespace and carriage returns
  // std::string trim(const std::string &str) const;

  // Get the full list of parsed key-value pairs
  const std::vector<KeyValuePair> &getPairs() const
  {
    return pairs_;
  }

private:
  std::vector<char> buffer_;
  std::vector<KeyValuePair> pairs_;

  // Lightweight string comparison without <cstring>
  bool streq(const char *a, const char *b) const;

  // In-place whitespace and separator trimmer
  char *trim(char *str) const;

  void parseBuffer();
};
