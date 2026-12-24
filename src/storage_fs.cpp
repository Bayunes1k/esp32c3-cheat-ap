#include "storage_fs.h"
#include "config.h"
#include <LittleFS.h>

namespace {
std::vector<NoteItem> g_notes;

String sanitizeFilename(const String& rawName) {
  String clean = rawName;
  clean.trim();
  clean.replace("/", "");
  clean.replace("\\", "");
  clean.replace("..", "");
  if (clean.isEmpty()) {
    return "";
  }
  if (!clean.endsWith(".txt")) {
    clean += ".txt";
  }
  return clean;
}

String makeTitleFromFilename(const String& filename) {
  String title = filename;
  if (title.endsWith(".txt")) {
    title.remove(title.length() - 4);
  }
  if (title.isEmpty()) {
    return filename;
  }
  return title;
}
} // namespace

bool storageInit() {
  if (!LittleFS.begin(true, "/littlefs", 10, "spiffs")) {
    Serial.println("[FS] LittleFS mount failed");
    return false;
  }
  if (!LittleFS.exists(NOTES_DIR)) {
    LittleFS.mkdir(NOTES_DIR);
  }
  storageRefresh();
  return true;
}

void storageRefresh() {
  g_notes.clear();
  File dir = LittleFS.open(NOTES_DIR);
  if (!dir || !dir.isDirectory()) {
    return;
  }

  File file = dir.openNextFile();
  while (file) {
    if (!file.isDirectory()) {
      String name = String(file.name());
      int slashIdx = name.lastIndexOf('/');
      if (slashIdx >= 0) {
        name = name.substring(slashIdx + 1);
      }
      if (name.endsWith(".txt") && g_notes.size() < MAX_NOTES_COUNT) {
        NoteItem item;
        item.filename = name;
        item.title = makeTitleFromFilename(name);
        g_notes.push_back(item);
      }
    }
    file = dir.openNextFile();
  }
}

size_t storageNoteCount() {
  return g_notes.size();
}

const NoteItem* storageGetNoteMeta(size_t index) {
  if (index >= g_notes.size()) {
    return nullptr;
  }
  return &g_notes[index];
}

bool storageReadNote(const String& filename, String& outContent) {
  String safe = sanitizeFilename(filename);
  if (safe.isEmpty()) {
    return false;
  }
  String path = String(NOTES_DIR) + "/" + safe;
  File f = LittleFS.open(path, "r");
  if (!f || f.isDirectory()) {
    return false;
  }
  if (f.size() > MAX_NOTE_BYTES) {
    f.close();
    return false;
  }
  outContent = f.readString();
  outContent.replace("\r\n", "\n");
  f.close();
  return true;
}

bool storageWriteNote(const String& filename, const String& content) {
  String safe = sanitizeFilename(filename);
  if (safe.isEmpty() || content.length() > MAX_NOTE_BYTES) {
    return false;
  }
  if (!LittleFS.exists(NOTES_DIR)) {
    LittleFS.mkdir(NOTES_DIR);
  }
  String path = String(NOTES_DIR) + "/" + safe;
  File f = LittleFS.open(path, "w");
  if (!f) {
    return false;
  }
  size_t written = f.print(content);
  f.close();
  storageRefresh();
  return written == content.length();
}

bool storageDeleteNote(const String& filename) {
  String safe = sanitizeFilename(filename);
  if (safe.isEmpty()) {
    return false;
  }
  String path = String(NOTES_DIR) + "/" + safe;
  if (!LittleFS.exists(path)) {
    return false;
  }
  bool ok = LittleFS.remove(path);
  storageRefresh();
  return ok;
}

size_t storageUsedBytes() {
  return LittleFS.usedBytes();
}

size_t storageFreeBytes() {
  const size_t total = LittleFS.totalBytes();
  const size_t used = LittleFS.usedBytes();
  return (total > used) ? (total - used) : 0;
}

uint8_t storageUsedPercent() {
  const size_t total = LittleFS.totalBytes();
  if (total == 0) {
    return 0;
  }
  const size_t used = LittleFS.usedBytes();
  uint64_t pct = (static_cast<uint64_t>(used) * 100ULL) / static_cast<uint64_t>(total);
  if (pct > 100ULL) {
    pct = 100ULL;
  }
  return static_cast<uint8_t>(pct);
}
