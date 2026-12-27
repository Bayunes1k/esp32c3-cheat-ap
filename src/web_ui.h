// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>

// Single copy of the web UI: stored in firmware (PROGMEM).
// Updated together with firmware; no uploadfs needed and notes are preserved.
// Единственная копия веб-интерфейса: хранится в прошивке (PROGMEM).
// Обновляется вместе с firmware, не требует uploadfs и не стирает заметки.
static const char WEB_INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cheat Sheet</title>
<style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0 auto;padding:14px;max-width:720px}
.top{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:10px}
.top h1{font-size:18px;margin:0;font-weight:600;color:#fff}
.lang{display:flex;gap:4px;flex:none}
.lang button{padding:4px 9px;font-size:13px;background:#333;border-color:#444}
.lang button.active{background:#2563eb;border-color:#2563eb}
.row{display:flex;gap:8px;margin-bottom:10px;flex-wrap:wrap}
select,input,textarea,button{font-size:15px;border-radius:8px;border:1px solid #333;background:#1c1c1c;color:#fff;padding:8px}
select,input{flex:1;min-width:140px}
select option{background:#1c1c1c;color:#fff}
select:focus,input:focus,textarea:focus{outline:2px solid #2563eb;outline-offset:1px}
textarea{width:100%;height:260px;box-sizing:border-box;font-family:monospace;line-height:1.4;margin-bottom:10px}
button{cursor:pointer;background:#2563eb;border-color:#2563eb;padding:8px 14px;touch-action:manipulation;transition:transform .06s,filter .06s,background-color .15s,box-shadow .06s}
button:hover{filter:brightness(1.08)}
button:active,button.pressed{transform:translateY(2px) scale(.98);filter:brightness(.72);box-shadow:inset 0 2px 4px rgba(0,0,0,.45)}
button:disabled{opacity:.55;cursor:wait;filter:none;transform:none;box-shadow:none}
button.sec{background:#333;border-color:#444}
button.del{background:#b91c1c;border-color:#b91c1c}
.progress-wrap{height:14px;background:#1c1c1c;border:1px solid #333;border-radius:7px;overflow:hidden;margin:4px 0 10px;display:none}
.progress-wrap.show{display:block}
.progress-bar{height:100%;width:0%;background:linear-gradient(90deg,#2563eb,#22d3ee);transition:width .12s linear}
.progress-bar.pending{width:100%;opacity:.65;animation:pulse .8s ease-in-out infinite}
.progress-bar.success{background:#16a34a}
.progress-bar.error{background:#dc2626}
@keyframes pulse{50%{opacity:.35}}
#st{font-size:13px;color:#9ca3af;min-height:18px}
#st.ok{color:#4ade80}
#st.err{color:#f87171}
</style>
</head>
<body>
<div class="top">
  <h1 data-i18n="page_title">Cheat Sheet</h1>
  <div class="lang" role="group" data-i18n-aria="lang_group">
    <button type="button" id="langEn" aria-pressed="true" onclick="applyLang('en')">EN</button>
    <button type="button" id="langRu" aria-pressed="false" onclick="applyLang('ru')">RU</button>
  </div>
</div>
<div class="row">
  <select id="noteList" onchange="loadSelected()" aria-label="Notes list" data-i18n-aria="notes_list"></select>
  <button type="button" class="sec" onclick="newNote()" data-i18n="new_btn">New</button>
  <button type="button" class="del" onclick="delNote()" data-i18n="delete_btn">Delete</button>
</div>
<div class="row">
  <input id="fname" maxlength="59" autocomplete="off" placeholder="Note title (without .txt)" data-i18n-placeholder="name_ph">
  <button type="button" id="saveBtn" onclick="saveNote()" data-i18n="save_btn">Save</button>
</div>
<textarea id="body" placeholder="Note text..." data-i18n-placeholder="body_ph"></textarea>
<div class="progress-wrap" id="progressWrap"><div class="progress-bar" id="progressBar"></div></div>
<div id="st"></div>
<script>
const MAX_NOTE_BYTES=16384;
const $=id=>document.getElementById(id);
let hideTimer=0;
let lang='en';
let lastStatus=null;
const STR={
en:{
page_title:'Cheat Sheet',
lang_group:'Interface language',
notes_list:'Notes list',
new_btn:'New',
delete_btn:'Delete',
name_ph:'Note title (without .txt)',
save_btn:'Save',
body_ph:'Note text...',
name_empty:'Enter a note title',
name_long:'Title is too long (maximum 59 bytes in UTF-8)',
name_chars:'Title must not contain /, \\ or ..',
name_bad:'Title contains invalid characters',
loading:'Loading: {0}',
load_too_large:'Note is too large to load (maximum 16 KB)',
load_not_found:'Note not found',
load_failed:'Failed to load note',
loaded:'Loaded: {0}',
no_conn:'No connection to the device',
err_too_many:'Limit reached: maximum 64 notes',
err_too_large:'Note is too large (maximum 16 KB)',
err_bad_name:'Invalid note title',
err_io:'Device storage write error',
err_bad_request:'Invalid request',
err_save:'Failed to save',
draft_body:'Note text...',
draft_created:'Draft created, press Save',
too_large_bytes:'Note is too large: {0} bytes (maximum {1})',
sending:'Sending...',
sending_pct:'Sending... {0}%',
writing:'Writing to device…',
saved:'Saved: {0}',
not_responded:'Device did not respond',
choose_delete:'Select a note to delete',
deleting:'Deleting: {0}',
deleted:'Deleted: {0}',
delete_failed:'Failed to delete',
list_failed:'Failed to load notes list'
},
ru:{
page_title:'Шпаргалки',
lang_group:'Язык интерфейса',
notes_list:'Список шпаргалок',
new_btn:'Новая',
delete_btn:'Удалить',
name_ph:'Название шпаргалки (без .txt)',
save_btn:'Сохранить',
body_ph:'Текст заметки...',
name_empty:'Укажите название шпаргалки',
name_long:'Слишком длинное название (максимум 59 байт в UTF-8)',
name_chars:'Название не должно содержать /, \\ или ..',
name_bad:'Название содержит недопустимые символы',
loading:'Загрузка: {0}',
load_too_large:'Слишком большая заметка для загрузки (максимум 16 КБ)',
load_not_found:'Заметка не найдена',
load_failed:'Не удалось загрузить заметку',
loaded:'Загружено: {0}',
no_conn:'Нет соединения с устройством',
err_too_many:'Достигнут лимит: максимум 64 заметки',
err_too_large:'Слишком большая заметка (максимум 16 КБ)',
err_bad_name:'Недопустимое название шпаргалки',
err_io:'Ошибка записи в память устройства',
err_bad_request:'Некорректный запрос',
err_save:'Ошибка сохранения',
draft_body:'Текст шпаргалки...',
draft_created:'Черновик создан, нажмите Сохранить',
too_large_bytes:'Слишком большая заметка: {0} байт (максимум {1})',
sending:'Отправка...',
sending_pct:'Отправка... {0}%',
writing:'Запись на устройстве…',
saved:'Сохранено: {0}',
not_responded:'Устройство не ответило',
choose_delete:'Выберите шпаргалку для удаления',
deleting:'Удаление: {0}',
deleted:'Удалено: {0}',
delete_failed:'Ошибка удаления',
list_failed:'Не удалось получить список заметок'
}
};
function t(key){
  let s=(STR[lang]&&STR[lang][key])||STR.en[key]||key;
  for(let i=1;i<arguments.length;i++)s=s.replace('{'+(i-1)+'}',String(arguments[i]));
  return s;
}
function applyLang(next){
  lang=(next==='ru')?'ru':'en';
  document.documentElement.lang=lang;
  document.title=t('page_title');
  document.querySelectorAll('[data-i18n]').forEach(el=>{el.textContent=t(el.dataset.i18n);});
  document.querySelectorAll('[data-i18n-placeholder]').forEach(el=>{el.placeholder=t(el.dataset.i18nPlaceholder);});
  document.querySelectorAll('[data-i18n-aria]').forEach(el=>{el.setAttribute('aria-label',t(el.dataset.i18nAria));});
  $('langEn').classList.toggle('active',lang==='en');
  $('langRu').classList.toggle('active',lang==='ru');
  $('langEn').setAttribute('aria-pressed',lang==='en'?'true':'false');
  $('langRu').setAttribute('aria-pressed',lang==='ru'?'true':'false');
  if(lastStatus)setSt(t.apply(null,[lastStatus.key].concat(lastStatus.args)),lastStatus.kind);
  try{localStorage.setItem('cs_lang',lang);}catch(e){}
}

function displayName(filename){
  return String(filename||'').replace(/\.txt$/i,'');
}
function normalizeName(raw){
  let name=String(raw||'').trim().replace(/\.txt$/i,'').trim();
  while(name.endsWith('.'))name=name.slice(0,-1).trim();
  if(!name)return {ok:false,error:'name_empty'};
  if(new Blob([name]).size>59)
    return {ok:false,error:'name_long'};
  if(name.includes('/')||name.includes('\\')||name.includes('..'))
    return {ok:false,error:'name_chars'};
  if(/[\x00-\x1f\x7f]/.test(name))
    return {ok:false,error:'name_bad'};
  return {ok:true,name};
}
function setSt(msg,kind){
  const el=$('st');
  el.textContent=msg;
  el.className=kind||'';
}
function status(key,kind){
  const args=Array.prototype.slice.call(arguments,2);
  lastStatus={key:key,args:args,kind:kind||''};
  setSt(t.apply(null,[key].concat(args)),kind);
}
function setBusy(v){
  document.querySelectorAll('button').forEach(b=>{b.disabled=v;});
}
function showProgress(pct,state){
  clearTimeout(hideTimer);
  const wrap=$('progressWrap'),bar=$('progressBar');
  wrap.classList.add('show');
  bar.className='progress-bar'+(state?' '+state:'');
  if(state==='pending'){
    bar.style.width='100%';
  }else{
    bar.style.width=Math.max(0,Math.min(100,pct))+'%';
  }
}
function hideProgressSoon(ms){
  clearTimeout(hideTimer);
  hideTimer=setTimeout(()=>{
    $('progressWrap').classList.remove('show');
    $('progressBar').style.width='0%';
  },ms);
}
document.querySelectorAll('button').forEach(btn=>{
  const on=()=>btn.classList.add('pressed');
  const off=()=>btn.classList.remove('pressed');
  btn.addEventListener('pointerdown',on);
  ['pointerup','pointercancel','pointerleave','blur'].forEach(ev=>btn.addEventListener(ev,off));
});

async function refreshList(selectName,loadContent=true){
  const r=await fetch('/api/notes');
  if(!r.ok)throw new Error('notes');
  const d=await r.json();
  const sel=$('noteList');
  sel.innerHTML='';
  for(const n of d.notes){
    const o=document.createElement('option');
    o.value=n.filename;
    o.textContent=n.title?n.title:displayName(n.filename);
    sel.appendChild(o);
  }
  if(selectName)sel.value=selectName;
  if(loadContent&&sel.value)await loadSelected();
}
async function loadSelected(){
  const name=$('noteList').value;
  if(!name)return;
  const title=displayName(name);
  status('loading','',title);
  try{
    const r=await fetch('/api/note?name='+encodeURIComponent(name));
    if(r.status===413){status('load_too_large','err');return;}
    if(r.status===404){status('load_not_found','err');return;}
    if(!r.ok){status('load_failed','err');return;}
    const txt=await r.text();
    $('fname').value=title;
    $('body').value=txt;
    status('loaded','',title);
  }catch(e){
    status('no_conn','err');
  }
}
function saveErrorText(httpStatus,d){
  if(d&&d.error==='too_many_notes')return 'err_too_many';
  if(httpStatus===413||(d&&d.error==='too_large'))return 'err_too_large';
  if(d&&d.error==='bad_name')return 'err_bad_name';
  if(d&&d.error==='io')return 'err_io';
  if(httpStatus===400)return 'err_bad_request';
  return 'err_save';
}
function newNote(){
  const idx=String(Date.now()).slice(-4);
  $('fname').value='note_'+idx;
  $('body').value=t('draft_body');
  status('draft_created','');
}
function saveNote(){
  const check=normalizeName($('fname').value);
  if(!check.ok){status(check.error,'err');return;}
  const title=check.name;
  const content=$('body').value;
  const bytes=new Blob([content]).size;
  if(bytes>MAX_NOTE_BYTES){
    status('too_large_bytes','err',bytes,MAX_NOTE_BYTES);
    showProgress(100,'error');
    return;
  }
  const params=new URLSearchParams();
  params.append('name',title);
  params.append('content',content);
  setBusy(true);
  status('sending','');
  showProgress(0,'');
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/api/save');
  xhr.timeout=15000;
  xhr.upload.onprogress=e=>{
    if(e.lengthComputable){
      const pct=Math.round(e.loaded/e.total*100);
      showProgress(pct,'');
      status('sending_pct','',pct);
    }
  };
  xhr.upload.onload=()=>{
    showProgress(100,'pending');
    status('writing','');
  };
  xhr.onload=async()=>{
    let d=null;
    try{d=JSON.parse(xhr.responseText);}catch(e){}
    if(xhr.status===200&&d&&d.ok){
      showProgress(100,'success');
      const savedTitle=d.title?displayName(d.title):title;
      $('fname').value=savedTitle;
      status('saved','ok',savedTitle);
      try{await refreshList(d.filename,false);}catch(e){}
      hideProgressSoon(1800);
    }else{
      showProgress(100,'error');
      status(saveErrorText(xhr.status,d),'err');
    }
    setBusy(false);
  };
  xhr.onerror=()=>{
    setBusy(false);
    showProgress(100,'error');
    status('no_conn','err');
  };
  xhr.ontimeout=()=>{
    setBusy(false);
    showProgress(100,'error');
    status('not_responded','err');
  };
  xhr.send(params);
}
async function delNote(){
  const selected=$('noteList').value;
  const typed=$('fname').value.trim();
  let title=displayName(selected);
  if(typed){
    const check=normalizeName(typed);
    if(!check.ok){status(check.error,'err');return;}
    title=check.name;
  }else if(!selected){
    status('choose_delete','err');
    return;
  }
  setBusy(true);
  status('deleting','',title);
  try{
    const params=new URLSearchParams();
    params.append('name',title);
    const r=await fetch('/api/delete',{method:'POST',body:params});
    if(r.ok){
      $('fname').value='';
      $('body').value='';
      try{await refreshList('');}catch(e){}
      status('deleted','ok',title);
    }else{
      status('delete_failed','err');
    }
  }catch(e){
    status('no_conn','err');
  }
  setBusy(false);
}
(function(){
  let saved='';
  try{saved=localStorage.getItem('cs_lang')||'';}catch(e){}
  if(saved!=='en'&&saved!=='ru'){
    const nav=String(navigator.language||'en').toLowerCase();
    saved=nav.indexOf('ru')===0?'ru':'en';
  }
  applyLang(saved);
})();
refreshList('').catch(()=>status('list_failed','err'));
</script>
</body>
</html>
)HTML";
