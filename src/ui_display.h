// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>
#include <stddef.h>

enum class UiMode : uint8_t {
  LIST,
  READ,
  AP_EDIT
};

enum class UiNoticeKind : uint8_t {
  INFO,
  ERROR,
  SUCCESS
};

void uiInit();
void uiShowBoot(const char* statusText);
void uiDrawList(size_t selectedIndex, size_t totalCount, const String& selectedTitle);
void uiReaderPrepare(const String& title, const String& body, bool parseMarkup = true);
size_t uiReaderMaxOffset();
void uiDrawReader(size_t scrollOffset);
void uiDrawApStatus(const char* ssid, const char* pass, const String& ipStr, int clientCount);
void uiDrawSaveProgress(const String& name, uint8_t percent);
void uiDrawSaveProgressUpdate(uint8_t percent);
void uiDrawSaveResult(bool ok, const String& name,
                      const String& detail = String());
void uiDrawNotice(const String& title, const String& message, UiNoticeKind kind);
