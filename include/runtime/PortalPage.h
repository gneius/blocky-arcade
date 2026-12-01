#pragma once
#ifdef ARCADE_LUA_ARCADE
#include <Arduino.h>
namespace arcade::runtime {
static const char PortalPage[] PROGMEM=R"PORTAL(
<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Blocky Arcade / Library</title>
<style>
:root{color-scheme:dark;--bg:#0c121e;--surface:#141e2d;--border:#2b3a4d;--text:#f2f5f8;--muted:#a4b4c5;--accent:#65e0c5}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:16px/1.5 system-ui,sans-serif}
main{max-width:680px;margin:auto;padding:28px 20px 48px}header{display:flex;align-items:center;justify-content:space-between;gap:12px;border-bottom:1px solid var(--border);padding-bottom:20px}
.brand{display:flex;align-items:center;gap:10px;font-size:17px;font-weight:750;letter-spacing:.02em}.mark{width:29px;height:29px;border:2px solid var(--accent);border-radius:7px;display:grid;place-items:center;color:var(--accent);font-size:16px}
.local{font-size:12px;color:var(--accent)}h1{font-size:clamp(28px,7vw,40px);line-height:1.15;margin:30px 0 8px;letter-spacing:-.035em}
p{margin:0 0 20px;color:var(--muted)}h2{font-size:17px;margin:0 0 12px}
.card{background:var(--surface);border:1px solid var(--border);border-radius:14px;padding:20px;margin:18px 0}
.drop{border:1px dashed #536477;border-radius:10px;padding:20px 14px;text-align:center;margin:12px 0}
.drop.drag{border-color:var(--accent);background:#1c393a}.file{font-size:14px;color:var(--muted);overflow-wrap:anywhere}
button{font:inherit;min-height:44px;border-radius:8px;border:1px solid var(--border);background:#1c293b;color:var(--text);padding:9px 16px;cursor:pointer}
button:focus-visible,input:focus-visible{outline:3px solid var(--accent);outline-offset:3px}
button.primary{background:var(--accent);color:#092521;font-weight:700;border:0;width:100%}
button:disabled{opacity:.45;cursor:not-allowed}button.small{font-size:13px;padding:7px 11px}
input[type=file]{display:block;width:100%;margin:12px auto;color:var(--muted);font:inherit;font-size:14px}
input::file-selector-button{font:inherit;background:#25374a;color:var(--text);padding:10px 12px;border:0;border-radius:6px;margin-right:8px}
progress{width:100%;height:8px;accent-color:var(--accent);margin-top:14px}#status{min-height:24px;margin:10px 0 0;font-size:14px;color:var(--muted);overflow-wrap:anywhere}
#status[data-error=true]{color:#ffb2a5}#status[data-ok=true]{color:var(--accent)}
.row{padding:14px 0;border-top:1px solid var(--border);display:flex;justify-content:space-between;gap:12px;align-items:center;flex-wrap:wrap}
.row:first-child{border:0}.name{font-weight:650;overflow-wrap:anywhere}.meta{color:var(--muted);font-size:13px}
.actions{display:flex;gap:8px;flex-wrap:wrap}.storage{font-size:13px;color:var(--muted);margin:0 0 12px}.empty{color:var(--muted);font-size:14px;margin:0}
footer{display:flex;justify-content:space-between;align-items:center;gap:12px;color:var(--muted);font-size:12px;margin-top:22px}
@media(max-width:400px){main{padding:20px 14px 32px}.card{padding:16px}header{gap:6px}.local{font-size:11px}}
</style></head>
<body><main>
<header><div class="brand"><span class="mark" aria-hidden="true">+</span> BLOCKY / ARCADE</div><span class="local">LOCAL DEVICE</span></header>
<h1>Your game library.</h1><p>Upload Lua games directly to your arcade. No internet, app, or firmware update required.</p>
<section class="card" aria-labelledby="upload-title"><h2 id="upload-title">Install a game</h2>
<form id="form"><div class="drop" id="drop"><strong>Choose a Lua game package</strong><div class="file">.arcade · device size limits apply</div>
<input id="file" type="file" accept=".arcade,application/octet-stream" aria-label="Choose arcade package"><div id="fileinfo" class="file"></div></div>
<button class="primary" id="upload" disabled>Upload game</button></form>
<progress id="progress" value="0" max="100" hidden aria-label="Upload progress"></progress>
<div id="status" role="status" aria-live="polite">Connecting to arcade…</div></section>
<section class="card" aria-labelledby="library-title"><h2 id="library-title">Uploaded games</h2><div id="storage" class="storage">Checking available storage…</div><div id="games"></div>
<p class="empty">Built-in games, including Brick Blaster, are protected and cannot be deleted. Only uploaded games are listed here.</p></section>
<footer><span>Local developer session · unsigned Lua packages</span><button id="done" class="small" disabled>Disconnect</button></footer>
</main><script>
'use strict';
const $=id=>document.getElementById(id);
const file=$('file'),upload=$('upload'),status=$('status'),progress=$('progress'),games=$('games'),done=$('done');
let token='',busy=false,chosen=null,limits=null;
function message(text,type){status.textContent=text;status.dataset.error=String(type==='error');status.dataset.ok=String(type==='ok')}
function controls(){upload.disabled=busy||!token||!chosen;done.disabled=busy||!token;file.disabled=busy;document.querySelectorAll('.actions button').forEach(b=>b.disabled=busy||!token)}
function choose(value){chosen=value||null;$('fileinfo').textContent=chosen?chosen.name+' · '+Math.ceil(chosen.size/1024)+' KiB':'';controls()}
file.addEventListener('change',()=>choose(file.files[0]));
const drop=$('drop');for(const event of ['dragover','dragleave','drop'])drop.addEventListener(event,e=>{e.preventDefault();drop.classList.toggle('drag',event==='dragover');if(event==='drop'&&!busy)choose(e.dataTransfer.files[0])});
async function refresh(){
  const r=await fetch('/session',{cache:'no-store'});if(!r.ok)throw Error('Session unavailable');
  const data=await r.json();limits=data.limits;token=data.token;
  $('storage').textContent=data.mounted?Math.floor(data.free/1024).toLocaleString()+' KiB available · '+data.games.length+' / '+limits.slots+' packages':'Storage not initialized. See the setup guide.';
  games.replaceChildren();
  for(const item of data.games){
    const row=document.createElement('div');row.className='row';
    const label=document.createElement('div'),name=document.createElement('div'),meta=document.createElement('div');
    name.className='name';name.textContent=item.title;meta.className='meta';meta.textContent=item.id+' · v'+item.version+' · '+item.worlds+' world(s)';
    label.append(name,meta);const actions=document.createElement('div');actions.className='actions';
    for(const action of ['Rollback','Delete']){
      const b=document.createElement('button');b.type='button';b.className='small';b.textContent=action;
      b.addEventListener('click',()=>mutate(action==='Delete'?'remove':'rollback',item));actions.append(b)
    }
    row.append(label,actions);games.append(row)
  }
  if(!data.games.length){const p=document.createElement('p');p.className='empty';p.textContent='No additional games installed yet.';games.append(p)}
  controls()
}
async function mutate(action,item){
  if(busy||!token||!confirm((action==='remove'?'Delete':'Restore previous version of')+' '+item.title+'? High scores are retained.'))return;
  busy=true;controls();
  try{const r=await fetch('/'+action+'?id='+encodeURIComponent(item.id),{method:'POST',headers:{'X-Arcade-Token':token}});
    const text=await r.text();message(text,r.ok?'ok':'error');await refresh()
  }catch(e){token='';message('Connection lost. Reload to check the library.','error')}
  finally{busy=false;controls()}
}
$('form').addEventListener('submit',e=>{
  e.preventDefault();if(busy||!token||!chosen||!limits)return;
  if(!chosen.name.toLowerCase().endsWith('.arcade')||chosen.size<limits.minBytes||chosen.size>limits.maxBytes){message('Choose a valid .arcade package (maximum '+limits.maxBytes.toLocaleString()+' bytes).','error');return}
  busy=true;controls();progress.hidden=false;progress.value=0;message('Uploading package…');
  const request=new XMLHttpRequest();request.open('POST','/upload');
  request.setRequestHeader('X-Arcade-Token',token);request.setRequestHeader('X-Arcade-Length',String(chosen.size));
  request.upload.onprogress=e=>{if(e.lengthComputable){progress.value=Math.round(e.loaded*100/e.total);if(e.loaded===e.total)message('Validating and saving to flash…')}};
  request.onload=async()=>{
    message(request.responseText,request.status===200?'ok':'error');
    if(request.status===200){file.value='';choose(null)}
    try{await refresh()}
    catch(e){token='';message('Reload to refresh the library.','error')}
    finally{busy=false;controls()}
  };
  request.onerror=request.ontimeout=request.onabort=()=>{busy=false;message('Transfer interrupted. Reconnect and retry.','error');controls()};
  request.timeout=90000;const data=new FormData();data.append('package',chosen);request.send(data)
});
done.addEventListener('click',async()=>{
  if(busy||!token)return;
  busy=true;controls();try{const r=await fetch('/done',{method:'POST',headers:{'X-Arcade-Token':token}});
    if(!r.ok)throw Error();message('Session closed. Return to the arcade game menu.','ok');token=''
  }catch(e){message('If disconnected, use the arcade buttons to exit.','error')}finally{busy=false;controls()}
});
refresh().then(()=>message('Ready to install a package.')).catch(()=>message('Open http://192.168.4.1/ in your browser while connected.','error'));
</script></body></html>
)PORTAL";
}
#endif
