// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>

// Единственная копия веб-интерфейса: хранится в прошивке (PROGMEM).
// Обновляется вместе с firmware, не требует uploadfs и не стирает заметки.
static const char WEB_INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Шпаргалки</title>
<style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0 auto;padding:14px;max-width:720px}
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
<div class="row">
  <select id="noteList" onchange="loadSelected()" aria-label="Список шпаргалок"></select>
  <button type="button" class="sec" onclick="newNote()">Новая</button>
  <button type="button" class="del" onclick="delNote()">Удалить</button>
</div>
<div class="row">
  <input id="fname" maxlength="59" autocomplete="off" placeholder="Название шпаргалки (без .txt)">
  <button type="button" id="saveBtn" onclick="saveNote()">Сохранить</button>
</div>
<textarea id="body" placeholder="Текст заметки..."></textarea>
<div class="progress-wrap" id="progressWrap"><div class="progress-bar" id="progressBar"></div></div>
<div id="st"></div>
<script>
const MAX_NOTE_BYTES=16384;
const $=id=>document.getElementById(id);
let hideTimer=0;

function displayName(filename){
  return String(filename||'').replace(/\.txt$/i,'');
}
function normalizeName(raw){
  let name=String(raw||'').trim().replace(/\.txt$/i,'').trim();
  while(name.endsWith('.'))name=name.slice(0,-1).trim();
  if(!name)return {ok:false,error:'Укажите название шпаргалки'};
  if(new Blob([name]).size>59)
    return {ok:false,error:'Слишком длинное название (максимум 59 байт в UTF-8)'};
  if(name.includes('/')||name.includes('\\')||name.includes('..'))
    return {ok:false,error:'Название не должно содержать /, \\ или ..'};
  if(/[\x00-\x1f\x7f]/.test(name))
    return {ok:false,error:'Название содержит недопустимые символы'};
  return {ok:true,name};
}
function setSt(msg,kind){
  const el=$('st');
  el.textContent=msg;
  el.className=kind||'';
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
  setSt('Загрузка: '+title);
  try{
    const r=await fetch('/api/note?name='+encodeURIComponent(name));
    if(r.status===413){setSt('Слишком большая заметка для загрузки (максимум 16 КБ)','err');return;}
    if(r.status===404){setSt('Заметка не найдена','err');return;}
    if(!r.ok){setSt('Не удалось загрузить заметку','err');return;}
    const txt=await r.text();
    $('fname').value=title;
    $('body').value=txt;
    setSt('Загружено: '+title);
  }catch(e){
    setSt('Нет соединения с устройством','err');
  }
}
function saveErrorText(status,d){
  if(d&&d.error==='too_many_notes')return 'Достигнут лимит: максимум 64 заметки';
  if(status===413||(d&&d.error==='too_large'))return 'Слишком большая заметка (максимум 16 КБ)';
  if(d&&d.error==='bad_name')return 'Недопустимое название шпаргалки';
  if(d&&d.error==='io')return 'Ошибка записи в память устройства';
  if(status===400)return 'Некорректный запрос';
  return 'Ошибка сохранения';
}
function newNote(){
  const idx=String(Date.now()).slice(-4);
  $('fname').value='note_'+idx;
  $('body').value='Текст шпаргалки...';
  setSt('Черновик создан, нажмите Сохранить');
}
function saveNote(){
  const check=normalizeName($('fname').value);
  if(!check.ok){setSt(check.error,'err');return;}
  const title=check.name;
  const content=$('body').value;
  const bytes=new Blob([content]).size;
  if(bytes>MAX_NOTE_BYTES){
    setSt('Слишком большая заметка: '+bytes+' байт (максимум '+MAX_NOTE_BYTES+')','err');
    showProgress(100,'error');
    return;
  }
  const params=new URLSearchParams();
  params.append('name',title);
  params.append('content',content);
  setBusy(true);
  setSt('Отправка...');
  showProgress(0,'');
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/api/save');
  xhr.timeout=15000;
  xhr.upload.onprogress=e=>{
    if(e.lengthComputable){
      const pct=Math.round(e.loaded/e.total*100);
      showProgress(pct,'');
      setSt('Отправка... '+pct+'%');
    }
  };
  xhr.upload.onload=()=>{
    showProgress(100,'pending');
    setSt('Запись на устройстве…');
  };
  xhr.onload=async()=>{
    let d=null;
    try{d=JSON.parse(xhr.responseText);}catch(e){}
    if(xhr.status===200&&d&&d.ok){
      showProgress(100,'success');
      const savedTitle=d.title?displayName(d.title):title;
      $('fname').value=savedTitle;
      setSt('Сохранено: '+savedTitle,'ok');
      try{await refreshList(d.filename,false);}catch(e){}
      hideProgressSoon(1800);
    }else{
      showProgress(100,'error');
      setSt(saveErrorText(xhr.status,d),'err');
    }
    setBusy(false);
  };
  xhr.onerror=()=>{
    setBusy(false);
    showProgress(100,'error');
    setSt('Нет соединения с устройством','err');
  };
  xhr.ontimeout=()=>{
    setBusy(false);
    showProgress(100,'error');
    setSt('Устройство не ответило','err');
  };
  xhr.send(params);
}
async function delNote(){
  const selected=$('noteList').value;
  const typed=$('fname').value.trim();
  let title=displayName(selected);
  if(typed){
    const check=normalizeName(typed);
    if(!check.ok){setSt(check.error,'err');return;}
    title=check.name;
  }else if(!selected){
    setSt('Выберите шпаргалку для удаления','err');
    return;
  }
  setBusy(true);
  setSt('Удаление: '+title);
  try{
    const params=new URLSearchParams();
    params.append('name',title);
    const r=await fetch('/api/delete',{method:'POST',body:params});
    if(r.ok){
      $('fname').value='';
      $('body').value='';
      try{await refreshList('');}catch(e){}
      setSt('Удалено: '+title,'ok');
    }else{
      setSt('Ошибка удаления','err');
    }
  }catch(e){
    setSt('Нет соединения с устройством','err');
  }
  setBusy(false);
}
refreshList('').catch(()=>setSt('Не удалось получить список заметок','err'));
</script>
</body>
</html>
)HTML";
