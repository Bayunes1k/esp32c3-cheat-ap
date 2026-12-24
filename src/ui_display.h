#pragma once

#include <Arduino.h>
#include <stddef.h>

enum class UiMode : uint8_t {
  LIST,
  READ,
  AP_EDIT
};

void uiInit();
void uiShowBoot(const char* statusText);
void uiDrawList(size_t selectedIndex, size_t totalCount, const String& selectedTitle);
void uiDrawReader(const String& title, const String& body, size_t scrollOffset);
void uiDrawApStatus(const char* ssid, const char* pass, const String& ipStr, int clientCount);
