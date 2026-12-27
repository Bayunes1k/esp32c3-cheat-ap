// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

struct NoteItem {
  String filename; // e.g. "01_intro.txt" / Например: "01_intro.txt"
  String title;    // filename without ".txt" / Имя файла без ".txt"
};

enum class ReadNoteResult : uint8_t {
  OK = 0,
  TOO_LARGE,
  NOT_FOUND,
  INVALID_NAME,
  IO_ERROR
};

enum class WriteNoteResult : uint8_t {
  OK = 0,
  TOO_LARGE,
  TOO_MANY_NOTES,
  INVALID_NAME,
  IO_ERROR
};

// Write progress: written and total are in UTF-8 bytes.
// Прогресс записи: written и total — в байтах UTF-8.
using NoteWriteProgress = void (*)(size_t written, size_t total, void* ctx);

bool storageInit();
void storageRefresh();
size_t storageNoteCount();
const NoteItem* storageGetNoteMeta(size_t index);

String storageNormalizeFilename(const String& rawName);
String storageTitleFromFilename(const String& filename);
ReadNoteResult storageReadNote(const String& filename, String& outContent);
WriteNoteResult storageWriteNote(const String& filename, const String& content,
                                 NoteWriteProgress progress = nullptr, void* ctx = nullptr);
bool storageDeleteNote(const String& filename);

size_t storageUsedBytes();
size_t storageFreeBytes();
uint8_t storageUsedPercent();
