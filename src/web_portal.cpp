#include "web_portal.h"
#include "config.h"
#include "storage_fs.h"
#include "ui_display.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

namespace {
WebServer g_server(80);
bool g_active = false;
uint32_t g_lastUiUpdateMs = 0;
int g_lastClientCount = -1;

String escapeJson(const String& in) {
  String out;
  out.reserve(in.length() + 16);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '\\') out += "\\\\";
    else if (c == '\"') out += "\\\"";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if (static_cast<uint8_t>(c) >= 0x20) out += c;
  }
  return out;
}

const char FALLBACK_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-C3 Notes</title>
<style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:12px;max-width:720px}
h1{font-size:18px;margin:0 0 12px}
.row{display:flex;gap:8px;margin-bottom:10px;flex-wrap:wrap}
select,input,textarea,button{font-size:15px;border-radius:8px;border:1px solid #333;background:#1c1c1c;color:#fff;padding:8px}
select,input{flex:1;min-width:140px}
textarea{width:100%;height:260px;box-sizing:border-box;font-family:monospace;line-height:1.4;margin-bottom:10px}
button{cursor:pointer;background:#2563eb;border-color:#2563eb;padding:8px 14px}
button.sec{background:#333;border-color:#444}
button.del{background:#b91c1c;border-color:#b91c1c}
#st{font-size:13px;color:#9ca3af;min-height:18px}
</style>
</head>
<body>
<h1>Шпаргалки ESP32-C3</h1>
<div class="row">
  <select id="noteList" onchange="loadSelected()"></select>
  <button class="sec" onclick="newNote()">Новая</button>
  <button class="del" onclick="delNote()">Удалить</button>
</div>
<div class="row">
  <input id="fname" placeholder="имя_файла.txt">
  <button onclick="saveNote()">Сохранить</button>
</div>
<textarea id="body" placeholder="Текст шпаргалки..."></textarea>
<div id="st"></div>
<script>
async function refreshList(selectName){
  const r=await fetch('/api/notes');
  const d=await r.json();
  const sel=document.getElementById('noteList');
  sel.innerHTML='';
  for(const n of d.notes){
    const o=document.createElement('option');
    o.value=n.filename;
    o.textContent=n.title;
    sel.appendChild(o);
  }
  if(selectName){sel.value=selectName;}
  if(sel.value){await loadSelected();}
}
async function loadSelected(){
  const name=document.getElementById('noteList').value;
  if(!name)return;
  const r=await fetch('/api/note?name='+encodeURIComponent(name));
  if(!r.ok)return;
  const txt=await r.text();
  document.getElementById('fname').value=name;
  document.getElementById('body').value=txt;
  setSt('Загружено: '+name);
}
function newNote(){
  const idx=String(Date.now()).slice(-4);
  document.getElementById('fname').value='note_'+idx+'.txt';
  document.getElementById('body').value='Текст шпаргалки...';
  setSt('Черновик создан, нажмите Сохранить');
}
async function saveNote(){
  const name=document.getElementById('fname').value.trim();
  const content=document.getElementById('body').value;
  if(!name){setSt('Укажите имя файла');return;}
  const params=new URLSearchParams();
  params.append('name',name);
  params.append('content',content);
  const r=await fetch('/api/save',{method:'POST',body:params});
  if(r.ok){
    const d=await r.json();
    setSt('Сохранено: '+d.filename);
    await refreshList(d.filename);
  }else{setSt('Ошибка сохранения');}
}
async function delNote(){
  const name=document.getElementById('fname').value.trim()||document.getElementById('noteList').value;
  if(!name)return;
  const params=new URLSearchParams();
  params.append('name',name);
  const r=await fetch('/api/delete',{method:'POST',body:params});
  if(r.ok){
    document.getElementById('fname').value='';
    document.getElementById('body').value='';
    setSt('Удалено: '+name);
    await refreshList('');
  }else{setSt('Ошибка удаления');}
}
function setSt(m){document.getElementById('st').textContent=m;}
refreshList('');
</script>
</body>
</html>
)HTML";

void handleRoot() {
  if (LittleFS.exists(WEB_INDEX_PATH)) {
    File f = LittleFS.open(WEB_INDEX_PATH, "r");
    if (f) {
      g_server.streamFile(f, "text/html; charset=utf-8");
      f.close();
      return;
    }
  }
  g_server.send_P(200, "text/html; charset=utf-8", FALLBACK_HTML);
}

void handleApiNotes() {
  storageRefresh();
  String json = "{\"notes\":[";
  const size_t n = storageNoteCount();
  for (size_t i = 0; i < n; i++) {
    const NoteItem* item = storageGetNoteMeta(i);
    if (!item) continue;
    if (i > 0) json += ",";
    json += "{\"filename\":\"" + escapeJson(item->filename) + "\",";
    json += "\"title\":\"" + escapeJson(item->title) + "\"}";
  }
  json += "]}";
  g_server.send(200, "application/json; charset=utf-8", json);
}

void handleApiNoteGet() {
  if (!g_server.hasArg("name")) {
    g_server.send(400, "text/plain; charset=utf-8", "Missing name");
    return;
  }
  String name = g_server.arg("name");
  String content;
  if (!storageReadNote(name, content)) {
    g_server.send(404, "text/plain; charset=utf-8", "Note not found");
    return;
  }
  g_server.send(200, "text/plain; charset=utf-8", content);
}

void handleApiSave() {
  if (!g_server.hasArg("name") || !g_server.hasArg("content")) {
    g_server.send(400, "application/json; charset=utf-8", "{\"ok\":false}");
    return;
  }
  String name = g_server.arg("name");
  String content = g_server.arg("content");
  if (!storageWriteNote(name, content)) {
    g_server.send(500, "application/json; charset=utf-8", "{\"ok\":false}");
    return;
  }
  String fixedName = name;
  fixedName.trim();
  if (!fixedName.endsWith(".txt")) fixedName += ".txt";
  String resp = "{\"ok\":true,\"filename\":\"" + escapeJson(fixedName) + "\"}";
  g_server.send(200, "application/json; charset=utf-8", resp);
}

void handleApiDelete() {
  if (!g_server.hasArg("name")) {
    g_server.send(400, "application/json; charset=utf-8", "{\"ok\":false}");
    return;
  }
  String name = g_server.arg("name");
  if (!storageDeleteNote(name)) {
    g_server.send(404, "application/json; charset=utf-8", "{\"ok\":false}");
    return;
  }
  g_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

void drawStatusNow(bool force) {
  int clients = static_cast<int>(WiFi.softAPgetStationNum());
  if (!force && clients == g_lastClientCount) return;
  g_lastClientCount = clients;
  String ipStr = WiFi.softAPIP().toString();
  uiDrawApStatus(AP_SSID, AP_PASS, ipStr, clients);
}
} // namespace

void webPortalStart() {
  if (g_active) return;

  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(static_cast<wifi_power_t>(WIFI_MAX_TX_POWER_RAW));

  IPAddress localIp, gateway, subnet;
  localIp.fromString(AP_IP);
  gateway.fromString(AP_GATEWAY);
  subnet.fromString(AP_SUBNET);
  WiFi.softAPConfig(localIp, gateway, subnet);

  const char* pass = (AP_PASS && AP_PASS[0] != '\0') ? AP_PASS : nullptr;
  WiFi.softAP(AP_SSID, pass, AP_CHANNEL, false, AP_MAX_CONN);

  g_server.on("/", HTTP_GET, handleRoot);
  g_server.on("/api/notes", HTTP_GET, handleApiNotes);
  g_server.on("/api/note", HTTP_GET, handleApiNoteGet);
  g_server.on("/api/save", HTTP_POST, handleApiSave);
  g_server.on("/api/delete", HTTP_POST, handleApiDelete);
  g_server.onNotFound(handleRoot);
  g_server.begin();

  g_active = true;
  g_lastClientCount = -1;
  g_lastUiUpdateMs = millis();
  drawStatusNow(true);
}

void webPortalStop() {
  if (!g_active) return;
  g_server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  g_active = false;
  storageRefresh();
}

void webPortalPoll() {
  if (!g_active) return;
  g_server.handleClient();

  const uint32_t now = millis();
  if ((now - g_lastUiUpdateMs) >= 1000) {
    g_lastUiUpdateMs = now;
    drawStatusNow(false);
  }
}

bool webPortalIsActive() {
  return g_active;
}
