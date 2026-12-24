#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

struct NoteItem {
  String filename; // Например: "01_intro.txt"
  String title;    // Имя файла без ".txt"
};

bool storageInit();
void storageRefresh();
size_t storageNoteCount();
const NoteItem* storageGetNoteMeta(size_t index);
bool storageReadNote(const String& filename, String& outContent);
bool storageWriteNote(const String& filename, const String& content);
bool storageDeleteNote(const String& filename);

size_t storageUsedBytes();
size_t storageFreeBytes();
uint8_t storageUsedPercent();
