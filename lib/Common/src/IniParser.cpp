#include "IniParser.h"

bool IniParser::parseString(const char *input)
{
  pairs_.clear();
  if (!input)
    return false;

  // Copy input into internal modifiable buffer
  buffer_.clear();
  for (const char *p = input; *p != '\0'; ++p)
    buffer_.push_back(*p);
  buffer_.push_back('\0');

  parseBuffer();
  return !pairs_.empty();
}

// Overload for std::string-less convenience or char arrays
bool IniParser::parseString(char *input)
{
  return parseString(const_cast<const char *>(input));
}

const char *IniParser::get(const char *key, const char *defaultValue) const
{
  if (!key)
    return defaultValue;
  for (const auto &pair : pairs_)
  {
    if (streq(pair.key, key))
      return pair.value;
  }
  return defaultValue;
}

bool IniParser::streq(const char *a, const char *b) const
{
  if (!a || !b)
    return false;
  while (*a && *b && *a == *b)
  {
    a++;
    b++;
  }
  return *a == *b;
}

char *IniParser::trim(char *str) const
{
  if (!str)
    return str;
  while (*str == ' ' || *str == '\t' || *str == '\r' || *str == '\n' || *str == ';')
    str++;
  if (*str == '\0')
    return str;

  char *p = str;
  while (*p != '\0')
    p++;
  p--;
  while (p >= str && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ';'))
  {
    *p = '\0';
    p--;
  }
  return str;
}

void IniParser::parseBuffer()
{
  char *ptr = buffer_.data();
  char *lineStart = ptr;

  while (*lineStart != '\0')
  {
    char *lineEnd = lineStart;
    while (*lineEnd != '\0' && *lineEnd != '\n' && *lineEnd != '\r' && *lineEnd != ';')
      lineEnd++;

    char savedChar = *lineEnd;
    *lineEnd = '\0';

    char *trimmedLine = trim(lineStart);
    if (*trimmedLine != '\0' && *trimmedLine != '#')
    {
      char *eq = trimmedLine;
      while (*eq != '\0' && *eq != '=')
        eq++;
      if (*eq == '=')
      {
        *eq = '\0';
        char *key = trim(trimmedLine);
        char *val = trim(eq + 1);
        if (*key != '\0')
          pairs_.push_back({key, val});
      }
    }
    if (savedChar == '\0')
      break;
    lineStart = lineEnd + 1;
  }
}