#pragma once

#include <Arduino.h>

struct McpReply {
  int status;
  const char* type;
  String body;
  bool challenge;
};

bool allowedOrigin(const String& origin);
McpReply mcpHandle(const String& body, const String& authorization, const String& origin);
