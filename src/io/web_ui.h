#pragma once

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>PaperCode — Manager</title>
<style>
:root{--bg:#0d1117;--surface:#161b22;--card:#21262d;--border:#30363d;--primary:#238636;--accent:#58a6ff;--danger:#da3633;--text:#c9d1d9;--heading:#f0f6fc;--muted:#8b949e}
*{box-sizing:border-box;margin:0;padding:0;font-family:system-ui,-apple-system,sans-serif}
body{background:var(--bg);color:var(--text);padding-bottom:92px}
header{background:var(--surface);border-bottom:1px solid var(--border);padding:12px 14px;position:sticky;top:0;z-index:50;display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap}
.logo-title{font-size:1.05rem;font-weight:700;color:var(--heading)}
.hdr-right{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.status-pill{font-size:.72rem;padding:5px 9px;border-radius:12px;background:rgba(88,166,255,.15);color:var(--accent);border:1px solid rgba(88,166,255,.3)}
.container{max-width:660px;margin:0 auto;padding:14px}
.banner{background:var(--surface);border:1px solid var(--border);border-radius:12px;padding:12px;margin-bottom:12px}
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;background:var(--surface);padding:4px;border-radius:10px;border:1px solid var(--border);margin-bottom:14px}
.tab-btn{min-height:40px;background:transparent;border:none;color:var(--muted);font-size:.88rem;border-radius:7px}
.tab-btn.active{background:var(--card);color:var(--heading);border:1px solid var(--border)}
.toolbar{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:14px}
button{cursor:pointer;border-radius:8px;font-weight:600;font-size:.92rem;min-height:46px;padding:9px 12px;display:inline-flex;align-items:center;justify-content:center;gap:6px;color:var(--heading);background:var(--card);border:1px solid var(--border)}
button:disabled{opacity:.45;cursor:not-allowed}
.btn-primary{background:var(--primary);border-color:transparent;color:#fff}
.btn-accent{background:#1f6feb;border-color:transparent;color:#fff}
.btn-danger{background:var(--danger);border-color:transparent;color:#fff}
.btn-sm{min-height:36px;padding:5px 9px;font-size:.8rem}
.section-header{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px;gap:8px;flex-wrap:wrap}
.section-title{font-size:.82rem;text-transform:uppercase;letter-spacing:.05em;color:var(--muted)}
.card-list{display:flex;flex-direction:column;gap:10px}
.item-card{background:var(--surface);border:1px solid var(--border);border-radius:12px;padding:12px}
.item-card.active{border-color:var(--accent);box-shadow:0 0 12px rgba(88,166,255,.2)}
.card-top{display:flex;justify-content:space-between;align-items:flex-start;gap:8px;margin-bottom:6px}
.card-title{font-size:1rem;font-weight:600;color:var(--heading)}
.badge{font-size:.68rem;font-weight:700;text-transform:uppercase;padding:2px 7px;border-radius:6px;border:1px solid var(--border);color:var(--muted);white-space:nowrap}
.badge-code128{color:#ff7b72;border-color:rgba(255,123,114,.35)}
.badge-qr{color:#79c0ff;border-color:rgba(121,192,255,.35)}
.card-code{font-family:monospace;font-size:.88rem;background:var(--bg);padding:7px 9px;border-radius:6px;border:1px solid var(--card);margin-bottom:6px;word-break:break-all;color:#79c0ff}
.card-notes{font-size:.8rem;color:var(--muted);margin-bottom:8px}
.card-actions{display:flex;justify-content:space-between;align-items:center;border-top:1px solid var(--border);padding-top:8px;gap:6px;flex-wrap:wrap}
.action-group{display:flex;gap:6px;flex-wrap:wrap;align-items:center}
.cnt-pill{display:inline-flex;align-items:center;gap:4px;background:var(--bg);border:1px solid var(--border);border-radius:8px;padding:2px 4px}
.bottom-bar{position:fixed;bottom:0;left:0;right:0;background:var(--surface);border-top:1px solid var(--border);padding:10px 14px;display:flex;gap:10px;max-width:660px;margin:0 auto;z-index:50}
.bottom-bar button{flex:1}
dialog{margin:auto;background:var(--surface);color:var(--text);border:1px solid var(--border);border-radius:14px;width:min(94vw,500px);max-height:90vh;overflow-y:auto;padding:18px}
dialog:modal{overscroll-behavior:contain}
dialog::backdrop{background:rgba(0,0,0,.75);backdrop-filter:blur(3px);overflow:hidden;overscroll-behavior:contain}
.btn-link{text-decoration:none;cursor:pointer;border-radius:8px;font-weight:600;min-height:36px;padding:5px 9px;font-size:.8rem;display:inline-flex;align-items:center;justify-content:center;gap:6px;color:#fff;background:var(--primary);border:1px solid transparent}
.dlg-title{font-size:1.15rem;font-weight:700;color:var(--heading);margin-bottom:12px}
.field{display:flex;flex-direction:column;gap:.3rem;margin-block-end:.9rem}
label{font-size:.82rem;font-weight:600;color:var(--muted)}
input[type=text],input[type=password],input[type=search],select{width:100%;background:var(--card);border:1px solid var(--border);border-radius:8px;color:#fff;padding:.65rem;font:inherit;font-size:max(1rem,1em);min-height:44px}
input[type=range]{width:100%;accent-color:var(--accent);min-height:32px}
.check-row{display:flex;align-items:center;justify-content:space-between;gap:10px;background:var(--card);border:1px solid var(--border);border-radius:8px;padding:10px 12px;margin-bottom:10px}
.check-row input[type=checkbox]{width:22px;height:22px;accent-color:var(--accent)}
.pass-row{display:flex;gap:8px}.pass-row input{flex:1}
.dlg-footer{display:flex;justify-content:flex-end;gap:8px;margin-top:14px;flex-wrap:wrap}
.scan-list{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:10px}
.chip{min-height:34px;padding:4px 10px;font-size:.78rem;border-radius:16px}
.hint{font-size:.8rem;color:var(--muted);margin-bottom:8px;line-height:1.4}
.info-box{background:var(--bg);border:1px solid var(--border);border-radius:8px;padding:10px;font-size:.82rem;margin-bottom:12px;line-height:1.5}
.pl-row{display:flex;justify-content:space-between;align-items:center;gap:6px;padding:6px 8px;background:var(--card);border:1px solid var(--border);border-radius:8px;margin-bottom:6px}
#scanner-video{width:100%;border-radius:8px;background:#000;display:none;margin-bottom:10px}
</style>
</head>
<body>
<header>
  <div class="logo-title">PaperCode</div>
  <div class="hdr-right">
    <button type="button" class="btn-sm" id="openSettingsBtn">Settings</button>
    <button type="button" class="btn-sm" id="openWifiBtn">Wi-Fi</button>
    <div class="status-pill" id="deviceStatus" role="status" aria-live="polite">Connecting...</div>
  </div>
</header>

<div class="container">
  <div class="banner" id="apBanner" hidden>
    <div id="apBannerTitle" style="font-weight:700;color:var(--heading);margin-bottom:4px;">Offline Hotspot Mode (<span id="apSsidTxt"></span>)</div>
    <div class="hint" id="apBannerHint" style="margin-bottom:8px;">Password: <code id="apPassTxt">12345678</code>. Reconnect your phone to PaperCode's AP after saving/exiting, or configure Router Wi-Fi to stay online.</div>
    <div class="action-group">
      <a id="phoneWifiLink" class="btn-link" href="intent:#Intent;action=android.settings.WIFI_SETTINGS;end">Reconnect Phone to AP</a>
      <button type="button" class="btn-sm" id="apReloadBtn">Reload Page</button>
      <button type="button" class="btn-sm btn-accent" id="apWifiSetupBtn">Router Wi-Fi</button>
      <button type="button" class="btn-sm" id="copyApPassBtn">Copy AP Pass</button>
    </div>
  </div>

  <div class="banner" id="portalBanner" hidden>
    <div style="font-weight:700;color:#ff7b72;margin-bottom:4px;">Captive Portal Detected on Wi-Fi</div>
    <div class="hint" id="portalBannerTxt"></div>
    <div class="action-group">
      <button type="button" class="btn-sm btn-accent" id="bannerPortalAcceptBtn">Auto-Accept Portal</button>
      <button type="button" class="btn-sm" id="bannerPortalOpenBtn">Portal Details</button>
    </div>
  </div>

  <div class="tabs" role="tablist">
    <button type="button" class="tab-btn active" data-tab="queue">Queue (<span id="tabQueueCnt">0</span>)</button>
    <button type="button" class="tab-btn" data-tab="library">Library (<span id="tabLibCnt">0</span>)</button>
    <button type="button" class="tab-btn" data-tab="playlists">Playlists (<span id="tabPlCnt">0</span>)</button>
  </div>

  <section id="panel-queue">
    <div class="toolbar">
      <button type="button" class="btn-primary" id="openAddBtn">+ Add Barcode</button>
      <button type="button" id="scanCardBtn">Scan Card</button>
    </div>
    <div class="section-header">
      <span class="section-title" id="activePlLabel">Active Queue</span>
      <div class="action-group">
        <button type="button" class="btn-sm" id="clearQueueBtn">Clear</button>
        <button type="button" class="btn-sm" id="exportBtn">Export</button>
        <button type="button" class="btn-sm" id="importBtn">Import</button>
      </div>
    </div>
    <div id="queueList" class="card-list"></div>
  </section>

  <section id="panel-library" hidden>
    <div class="toolbar">
      <button type="button" class="btn-primary" id="libAddBtn">+ New Barcode</button>
      <button type="button" id="libScanBtn">Scan Card</button>
    </div>
    <div class="section-header">
      <span class="section-title">Barcode Library</span>
      <button type="button" class="btn-sm" id="libTransferBtn">Export / Import</button>
    </div>
    <div class="field"><input type="search" id="libSearch" placeholder="Filter library by title, code, or notes..."></div>
    <div id="libraryList" class="card-list"></div>
  </section>

  <section id="panel-playlists" hidden>
    <div class="section-header">
      <span class="section-title">Saved Playlists</span>
      <button type="button" class="btn-primary btn-sm" id="newPlBtn">+ New Playlist</button>
    </div>
    <div id="playlistList" class="card-list"></div>
  </section>
</div>

<div class="bottom-bar">
  <button type="button" class="btn-accent" id="saveExitBtn">Save &amp; Exit</button>
  <button type="button" id="rebootBtn" style="max-width:110px;">M5Boot</button>
</div>

<dialog id="itemDialog">
  <h1 id="itemDlgTitle" class="dlg-title">Add Barcode</h1>
  <video id="scanner-video" playsinline></video>
  <div id="cameraPrompt" class="hint" hidden>Point camera at barcode, or snap a photo below:</div>
  <div class="action-group" style="margin-bottom:10px;">
    <button type="button" class="btn-sm" id="snapPhotoBtn">Snap / Upload Photo</button>
    <input type="file" id="photoFile" accept="image/*" capture="environment" hidden>
  </div>
  <form id="itemForm">
    <div class="field"><label for="itemTitle">Title / Label</label><input type="text" id="itemTitle" placeholder="e.g. Costco Membership" autofocus></div>
    <div class="field"><label for="itemCode">Barcode Value / Payload *</label><input type="text" id="itemCode" required autocorrect="off" autocapitalize="none" spellcheck="false"></div>
    <div class="field"><label for="itemType">Format</label>
      <select id="itemType"><option value="auto">Auto-detect</option><option value="code128">1D Code 128</option><option value="qr">2D QR Code</option></select>
    </div>
    <div class="field"><label for="itemNotes">Notes / Subtext (Optional)</label><input type="text" id="itemNotes"></div>
    <label class="check-row" id="addToQueueWrap"><span>Also append to Active Queue</span><input type="checkbox" id="itemAddToQueue" checked></label>
    <div class="dlg-footer">
      <button type="button" id="cancelItemBtn">Cancel</button>
      <button type="submit" class="btn-primary" id="saveItemBtn">Save</button>
    </div>
  </form>
</dialog>

<dialog id="playlistDialog">
  <h1 id="plDlgTitle" class="dlg-title">Edit Playlist</h1>
  <form id="plForm">
    <div class="field"><label for="plName">Playlist Name *</label><input type="text" id="plName" required></div>
    <div class="section-title" style="margin-bottom:6px;">Items in Playlist (Ordered)</div>
    <div id="plSelectedList" style="margin-bottom:12px;"></div>
    <div class="section-title" style="margin-bottom:6px;">Add from Library</div>
    <div id="plLibraryPicker" class="scan-list"></div>
    <div class="dlg-footer"><button type="button" id="cancelPlBtn">Cancel</button><button type="submit" class="btn-primary">Save Playlist</button></div>
  </form>
</dialog>

<dialog id="settingsDialog">
  <h1 class="dlg-title">Device Settings</h1>
  <div class="info-box" id="deviceInfoBox">Loading device info...</div>
  <label class="check-row"><span>Auto-Sleep after 3 min inactivity</span><input type="checkbox" id="sleepEnToggle"></label>
  <label class="check-row"><span>Auto-Dim Frontlight (30s dim / 60s off)</span><input type="checkbox" id="autoDimToggle"></label>
  <label class="check-row"><span>Wake &amp; Advance on S3 Button (Light Sleep)</span><input type="checkbox" id="s3WakeToggle"></label>
  <div class="field">
    <label for="lightRange">Frontlight Brightness: <span id="lightPctText">0%</span></label>
    <div class="scan-list" id="lightSlotBtns" style="margin:4px 0 8px;">
      <button type="button" class="chip" data-slot="0" id="slotBtn0">Off</button>
      <button type="button" class="chip" data-slot="1" id="slotBtn1">Low 25%</button>
      <button type="button" class="chip" data-slot="2" id="slotBtn2">Med 55%</button>
      <button type="button" class="chip" data-slot="3" id="slotBtn3">High 90%</button>
    </div>
    <input type="range" id="lightRange" min="0" max="100" step="5" value="0">
    <div class="scan-list" style="margin-top:6px;"><button type="button" class="chip" id="lightDecBtn">-5%</button><button type="button" class="chip" id="lightIncBtn">+5%</button></div>
  </div>
  <div class="field">
    <label>Sun-Button Presets (5% steps)</label>
    <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:8px;">
      <div><label for="preset1Sel">Low</label><select id="preset1Sel"></select></div>
      <div><label for="preset2Sel">Med</label><select id="preset2Sel"></select></div>
      <div><label for="preset3Sel">High</label><select id="preset3Sel"></select></div>
    </div>
  </div>
  <div class="field"><button type="button" id="settingsTransferBtn">Export / Import Backup</button></div>
  <div class="field"><button type="button" class="btn-danger" id="resetCountsBtn">Reset All Counters</button></div>
  <div class="dlg-footer"><button type="button" id="closeSettingsBtn">Done</button></div>
</dialog>

<dialog id="transferDialog">
  <h1 class="dlg-title">Export &amp; Import Backup</h1>
  <div class="info-box">
    <div class="section-title" style="margin-bottom:6px;">Export</div>
    <label class="check-row"><span>Include device settings</span><input type="checkbox" id="expSettingsToggle" checked></label>
    <button type="button" class="btn-primary" id="doExportBtn" style="width:100%;">Download Backup (.json)</button>
  </div>
  <div class="info-box" style="margin-bottom:0;">
    <div class="section-title" style="margin-bottom:6px;">Import</div>
    <div class="field"><label for="importModeSel">Import Mode</label><select id="importModeSel"><option value="merge">Merge (keep existing)</option><option value="replace">Replace all</option></select></div>
    <label class="check-row"><span>Import device settings (if in file)</span><input type="checkbox" id="impSettingsToggle" checked></label>
    <button type="button" class="btn-accent" id="doImportBtn" style="width:100%;">Choose JSON File</button>
    <input type="file" id="importFile" hidden accept=".json">
  </div>
  <div class="dlg-footer"><button type="button" id="closeTransferBtn">Close</button></div>
</dialog>

<dialog id="wifiDialog">
  <h1 class="dlg-title">Wi-Fi &amp; Captive Portal</h1>
  <p class="hint" id="wifiStatusText">Checking Wi-Fi...</p>
  <div class="info-box" id="portalBox" hidden>
    <div id="portalStatusTxt" style="margin-bottom:8px;"></div>
    <div class="action-group" style="margin-bottom:8px;">
      <button type="button" class="btn-sm btn-accent" id="checkPortalBtn">Check Portal</button>
      <button type="button" class="btn-sm btn-primary" id="autoAcceptPortalBtn">Auto-Accept</button>
    </div>
    <div class="field"><label for="portalUrlIn">Portal URL</label><input type="text" id="portalUrlIn"></div>
    <div class="field"><label for="portalBodyIn">Form Fields (key=val&amp;...)</label><input type="text" id="portalBodyIn"></div>
    <button type="button" class="btn-sm" id="customSubmitPortalBtn">Submit Portal Form</button>
  </div>
  <div class="section-title" style="margin-bottom:6px;">Saved Networks</div>
  <div id="savedWifiList" style="margin-bottom:10px;"></div>
  <div style="margin-bottom:10px;"><button type="button" class="btn-sm" id="scanWifiBtn">Scan Nearby Networks</button></div>
  <div id="wifiScanList" class="scan-list"></div>
  <form id="wifiForm">
    <div class="field"><label for="wifiSsid">Network SSID *</label><input type="text" id="wifiSsid" required autocorrect="off" autocapitalize="none" spellcheck="false"></div>
    <div class="field"><label for="wifiPass">Password</label><div class="pass-row"><input type="password" id="wifiPass"><button type="button" id="togglePassBtn">Show</button></div></div>
    <div class="dlg-footer">
      <button type="button" class="btn-danger btn-sm" id="forgetWifiBtn">Forget All</button>
      <button type="button" id="cancelWifiBtn">Cancel</button>
      <button type="button" id="saveOnlyWifiBtn">Save Only</button>
      <button type="submit" class="btn-primary">Save &amp; Connect</button>
    </div>
  </form>
</dialog>

<script>
let state={items:[],library:[],playlists:[],queue:[],activeIndex:0,activePlaylistId:'',sleepEnabled:true,autoDimEnabled:true,s3Wake:false,frontlight:0,lightSlot:0,lightPresets:[25,55,90],deviceName:'PaperCode',apSsid:'PaperCode',apPass:'12345678',mac:'',battery:'',storage:'Flash',wifiMode:'ap',charging:false,hasSavedWifi:false,savedSsid:'',portalDetected:false,portalUrl:''};
let editLibId='',editPlId='',editPlItemIds=[],videoStream=null;
const itemDlg=document.getElementById('itemDialog'),plDlg=document.getElementById('playlistDialog'),settingsDlg=document.getElementById('settingsDialog'),wifiDlg=document.getElementById('wifiDialog'),transferDlg=document.getElementById('transferDialog');
itemDlg.addEventListener('close',()=>stopCamera());
function esc(t){return t?String(t).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;'):''}
async function api(url,body=null){
  const r=await fetch(url,body===null?{method:'GET'}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  if(!r.ok)throw new Error('Request failed');
  return r.json();
}
async function loadState(){
  try{
    state=Object.assign(state,await api('/api/queue'));
    const apSsid=state.apSsid||state.deviceName||'PaperCode';
    const apPass=state.apPass||'12345678';
    try{localStorage.setItem('pc_ap_ssid',apSsid);localStorage.setItem('pc_ap_pass',apPass);}catch(e){}
    const modeTag=state.wifiMode==='sta'?'LAN':'AP';
    document.getElementById('deviceStatus').textContent=`${modeTag} | ${state.storage} | ${state.battery}${state.charging?' ⚡':''}`;
    const visibleLib=(state.library||[]).filter(i=>i.inLibrary!==false);
    document.getElementById('tabQueueCnt').textContent=(state.items||[]).length;
    document.getElementById('tabLibCnt').textContent=visibleLib.length;
    document.getElementById('tabPlCnt').textContent=(state.playlists||[]).length;
    const pl=(state.playlists||[]).find(p=>p.id===state.activePlaylistId);
    document.getElementById('activePlLabel').textContent=pl?`Active Queue (${pl.name})`:'Active Queue';
    document.getElementById('apBanner').hidden=state.wifiMode!=='ap';
    document.getElementById('apBannerTitle').textContent=`Offline Hotspot Mode (${apSsid})`;
    document.getElementById('apBannerHint').innerHTML=`Password: <code id="apPassTxt">${esc(apPass)}</code>. Reconnect your phone to PaperCode's AP after saving/exiting, or configure Router Wi-Fi to stay online.`;
    document.getElementById('apWifiSetupBtn').disabled=false;
    document.getElementById('portalBanner').hidden=!state.portalDetected;
    document.getElementById('portalBannerTxt').textContent=state.portalUrl?('Portal: '+state.portalUrl):'Wi-Fi login/terms required.';
    renderQueue();renderLibrary();renderPlaylists();
  }catch(e){
    document.getElementById('deviceStatus').textContent='Offline';
    let apSsid=state.apSsid||'PaperCode',apPass=state.apPass||'12345678';
    try{apSsid=localStorage.getItem('pc_ap_ssid')||apSsid;apPass=localStorage.getItem('pc_ap_pass')||apPass;}catch(ex){}
    state.apSsid=apSsid;state.apPass=apPass;
    document.getElementById('apBanner').hidden=false;
    document.getElementById('apBannerTitle').textContent=`Disconnected from ${apSsid}`;
    document.getElementById('apBannerHint').innerHTML=`Switch your phone Wi-Fi back to <strong>${esc(apSsid)}</strong> (pass: <code>${esc(apPass)}</code>), then tap Reload Page.`;
    document.getElementById('apWifiSetupBtn').disabled=true;
  }
}
function cardHtml(item,idx,isQueue){
  const active=isQueue&&idx===state.activeIndex;
  const label=item.type==='code128'?'1D Code 128':(item.type==='qr'?'2D QR':'Auto');
  const cls=item.type==='code128'?'badge-code128':(item.type==='qr'?'badge-qr':'');
  const cnt=Number(item.count||0);
  const cntCtrl=`<div class="cnt-pill"><button type="button" class="btn-sm" data-act="cnt" data-id="${esc(item.id)}" data-val="${Math.max(0,cnt-1)}">-</button><span style="padding:0 6px;font-size:.82rem;">#${cnt}</span><button type="button" class="btn-sm" data-act="cnt" data-id="${esc(item.id)}" data-val="${cnt+1}">+</button></div>`;
  const actions=isQueue
    ?`<div class="action-group"><button type="button" class="btn-sm ${active?'btn-primary':''}" data-act="select" data-idx="${idx}">${active?'On Screen':'Show'}</button><button type="button" class="btn-sm" data-act="edit-lib" data-id="${esc(item.id)}">Edit</button>${cntCtrl}</div><div class="action-group"><button type="button" class="btn-sm" data-act="up" data-idx="${idx}" ${idx===0?'disabled':''}>▲</button><button type="button" class="btn-sm" data-act="down" data-idx="${idx}" ${idx===(state.items||[]).length-1?'disabled':''}>▼</button><button type="button" class="btn-sm btn-danger" data-act="qrem" data-idx="${idx}">Remove</button></div>`
    :`<div class="action-group"><button type="button" class="btn-sm btn-primary" data-act="qadd" data-id="${esc(item.id)}">+ Queue</button><button type="button" class="btn-sm" data-act="edit-lib" data-id="${esc(item.id)}">Edit</button>${cntCtrl}</div><button type="button" class="btn-sm btn-danger" data-act="del-lib" data-id="${esc(item.id)}">Delete</button>`;
  return `<div class="item-card ${active?'active':''}"><div class="card-top"><div class="card-title">${esc(item.title||'Untitled')}</div><span class="badge ${cls}">${label}</span></div><div class="card-code">${esc(item.code)}</div>${item.notes?`<div class="card-notes">${esc(item.notes)}</div>`:''}<div class="card-actions">${actions}</div></div>`;
}
function renderQueue(){
  const box=document.getElementById('queueList'),items=state.items||[];
  box.innerHTML=items.length?items.map((it,i)=>cardHtml(it,i,true)).join(''):'<div class="hint" style="text-align:center;padding:30px 10px;">Active queue is empty.</div>';
}
function renderLibrary(){
  const box=document.getElementById('libraryList'),q=(document.getElementById('libSearch').value||'').toLowerCase().trim();
  const list=(state.library||[]).filter(it=>it.inLibrary!==false&&(!q||(it.title||'').toLowerCase().includes(q)||(it.code||'').toLowerCase().includes(q)||(it.notes||'').toLowerCase().includes(q)));
  box.innerHTML=list.length?list.map((it,i)=>cardHtml(it,i,false)).join(''):'<div class="hint" style="text-align:center;padding:30px 10px;">No matching library items.</div>';
}
function renderPlaylists(){
  const box=document.getElementById('playlistList'),pls=state.playlists||[],byId=Object.fromEntries((state.library||[]).map(i=>[i.id,i]));
  if(!pls.length){box.innerHTML='<div class="hint" style="text-align:center;padding:30px 10px;">No playlists yet.</div>';return;}
  box.innerHTML=pls.map(pl=>{
    const active=pl.id===state.activePlaylistId,names=(pl.itemIds||[]).map(id=>byId[id]?byId[id].title:'').filter(Boolean);
    return `<div class="item-card ${active?'active':''}"><div class="card-top"><div class="card-title">${esc(pl.name)}</div><span class="badge">${(pl.itemIds||[]).length} items</span></div><div class="card-notes">${esc(names.join(' • ')||'Empty playlist')}</div><div class="card-actions"><div class="action-group"><button type="button" class="btn-sm ${active?'btn-primary':'btn-accent'}" data-act="pl-load" data-id="${esc(pl.id)}">Load Queue</button><button type="button" class="btn-sm" data-act="pl-append" data-id="${esc(pl.id)}">+ Append</button></div><div class="action-group"><button type="button" class="btn-sm" data-act="pl-edit" data-id="${esc(pl.id)}">Edit</button><button type="button" class="btn-sm btn-danger" data-act="pl-del" data-id="${esc(pl.id)}">✕</button></div></div></div>`;
  }).join('');
}
document.querySelectorAll('.tab-btn').forEach(btn=>btn.addEventListener('click',()=>{
  document.querySelectorAll('.tab-btn').forEach(b=>b.classList.toggle('active',b===btn));
  for(const n of ['queue','library','playlists'])document.getElementById('panel-'+n).hidden=(btn.dataset.tab!==n);
}));
document.querySelector('.container').addEventListener('click',async e=>{
  const btn=e.target.closest('button[data-act]');if(!btn)return;
  const act=btn.dataset.act,idx=Number(btn.dataset.idx),id=btn.dataset.id;
  if(act==='select'){await fetch('/api/select?index='+idx,{method:'POST'});state.activeIndex=idx;renderQueue();}
  else if(act==='up'){await fetch(`/api/reorder?from=${idx}&to=${idx-1}`,{method:'POST'});await loadState();}
  else if(act==='down'){await fetch(`/api/reorder?from=${idx}&to=${idx+1}`,{method:'POST'});await loadState();}
  else if(act==='qrem'){await fetch('/api/delete?index='+idx,{method:'POST'});await loadState();}
  else if(act==='qadd'){await api('/api/queue/add',{id});await loadState();}
  else if(act==='cnt'){await api('/api/item/count',{id,count:Number(btn.dataset.val)});await loadState();}
  else if(act==='edit-lib'){
    const it=(state.library||[]).find(i=>i.id===id);if(!it)return;
    editLibId=it.id;document.getElementById('itemDlgTitle').textContent='Edit Barcode';
    document.getElementById('itemTitle').value=it.title||'';document.getElementById('itemCode').value=it.code||'';
    document.getElementById('itemType').value=it.type||'auto';document.getElementById('itemNotes').value=it.notes||'';
    document.getElementById('addToQueueWrap').hidden=true;itemDlg.showModal();
  }
  else if(act==='del-lib'&&confirm('Remove from Library? (Still preserved in any Playlists that use it)')){await api('/api/library/delete',{id});await loadState();}
  else if(act==='pl-load'){await api('/api/playlists/load',{id,append:false});await loadState();}
  else if(act==='pl-append'){await api('/api/playlists/load',{id,append:true});await loadState();}
  else if(act==='pl-edit'){const pl=(state.playlists||[]).find(p=>p.id===id);if(pl)openPlaylistModal(pl);}
  else if(act==='pl-del'&&confirm('Delete this playlist?')){await api('/api/playlists/delete',{id});await loadState();}
});
document.getElementById('libSearch').addEventListener('input',renderLibrary);
function openAddModal(appendDef){
  editLibId='';document.getElementById('itemDlgTitle').textContent='Add Barcode';document.getElementById('itemForm').reset();
  document.getElementById('addToQueueWrap').hidden=false;document.getElementById('itemAddToQueue').checked=appendDef;itemDlg.showModal();
}
document.getElementById('openAddBtn').addEventListener('click',()=>openAddModal(true));
document.getElementById('libAddBtn').addEventListener('click',()=>openAddModal(false));
document.getElementById('cancelItemBtn').addEventListener('click',()=>itemDlg.close());
document.getElementById('itemForm').addEventListener('submit',async e=>{
  e.preventDefault();const codeEl=document.getElementById('itemCode');if(!codeEl.value.trim()){codeEl.focus();return;}
  const btn=document.getElementById('saveItemBtn');btn.disabled=true;
  try{
    await api('/api/library/upsert',{id:editLibId,title:document.getElementById('itemTitle').value.trim(),code:codeEl.value.trim(),type:document.getElementById('itemType').value,notes:document.getElementById('itemNotes').value.trim(),addToQueue:!editLibId&&document.getElementById('itemAddToQueue').checked});
    itemDlg.close();await loadState();
  }finally{btn.disabled=false;}
});
function openPlaylistModal(pl=null){
  editPlId=pl?pl.id:'';editPlItemIds=pl?[...(pl.itemIds||[])]:[];
  document.getElementById('plDlgTitle').textContent=pl?'Edit Playlist':'New Playlist';
  document.getElementById('plName').value=pl?pl.name:'';renderPlaylistEditor();plDlg.showModal();
}
function renderPlaylistEditor(){
  const byId=Object.fromEntries((state.library||[]).map(i=>[i.id,i]));
  document.getElementById('plSelectedList').innerHTML=editPlItemIds.length?editPlItemIds.map((id,idx)=>{
    const it=byId[id];if(!it)return '';
    return `<div class="pl-row"><span>${idx+1}. ${esc(it.title||it.code)}</span><div class="action-group"><button type="button" class="btn-sm" data-plact="up" data-idx="${idx}" ${idx===0?'disabled':''}>▲</button><button type="button" class="btn-sm" data-plact="down" data-idx="${idx}" ${idx===editPlItemIds.length-1?'disabled':''}>▼</button><button type="button" class="btn-sm btn-danger" data-plact="rem" data-idx="${idx}">✕</button></div></div>`;
  }).join(''):'<div class="hint">No items yet.</div>';
  document.getElementById('plLibraryPicker').innerHTML=(state.library||[]).filter(it=>it.inLibrary!==false).map(it=>`<button type="button" class="chip" data-plpick="${esc(it.id)}">+ ${esc(it.title||it.code)}</button>`).join('');
}
document.getElementById('newPlBtn').addEventListener('click',()=>openPlaylistModal(null));
document.getElementById('cancelPlBtn').addEventListener('click',()=>plDlg.close());
document.getElementById('plSelectedList').addEventListener('click',e=>{
  const b=e.target.closest('button[data-plact]');if(!b)return;const idx=Number(b.dataset.idx),act=b.dataset.plact;
  if(act==='up'&&idx>0)[editPlItemIds[idx-1],editPlItemIds[idx]]=[editPlItemIds[idx],editPlItemIds[idx-1]];
  else if(act==='down'&&idx<editPlItemIds.length-1)[editPlItemIds[idx+1],editPlItemIds[idx]]=[editPlItemIds[idx],editPlItemIds[idx+1]];
  else if(act==='rem')editPlItemIds.splice(idx,1);
  renderPlaylistEditor();
});
document.getElementById('plLibraryPicker').addEventListener('click',e=>{const b=e.target.closest('button[data-plpick]');if(b){editPlItemIds.push(b.dataset.plpick);renderPlaylistEditor();}});
document.getElementById('plForm').addEventListener('submit',async e=>{e.preventDefault();const n=document.getElementById('plName').value.trim();if(!n)return;await api('/api/playlists/upsert',{id:editPlId,name:n,itemIds:editPlItemIds});plDlg.close();await loadState();});

function pwmToPct5(pwm){return Math.min(100,Math.max(0,Math.round((Number(pwm||0)*100)/255/5)*5))}
function pctToPwm(pct){return Math.min(255,Math.max(0,Math.round((Number(pct||0)*255)/100)))}
const pctOpts=Array.from({length:20},(_,i)=>`<option value="${(i+1)*5}">${(i+1)*5}%</option>`).join('');
for(const id of ['preset1Sel','preset2Sel','preset3Sel'])document.getElementById(id).innerHTML=pctOpts;
function renderSettingsLight(st){
  const presets=st.lightPresets||[25,55,90],slot=Number(st.lightSlot||0),pct=pwmToPct5(st.frontlight);
  document.getElementById('lightRange').value=pct;document.getElementById('lightPctText').textContent=pct+'%';
  document.getElementById('slotBtn1').textContent=`Low ${presets[0]}%`;document.getElementById('slotBtn2').textContent=`Med ${presets[1]}%`;document.getElementById('slotBtn3').textContent=`High ${presets[2]}%`;
  for(let s=0;s<=3;s++)document.getElementById('slotBtn'+s).classList.toggle('btn-primary',slot===s);
  document.getElementById('preset1Sel').value=String(presets[0]);document.getElementById('preset2Sel').value=String(presets[1]);document.getElementById('preset3Sel').value=String(presets[2]);
}
async function setLightPct(pct,save){const p=Math.min(100,Math.max(0,Math.round(pct/5)*5));document.getElementById('lightRange').value=p;document.getElementById('lightPctText').textContent=p+'%';if(save)renderSettingsLight(await api('/api/settings',{frontlight:pctToPwm(p)}));}
async function savePresetsFromUi(){renderSettingsLight(await api('/api/settings',{lightPresets:[Number(document.getElementById('preset1Sel').value),Number(document.getElementById('preset2Sel').value),Number(document.getElementById('preset3Sel').value)]}));}
document.getElementById('openSettingsBtn').addEventListener('click',async()=>{
  settingsDlg.showModal();const st=await api('/api/settings');
  const fw=st.fwVersion?`<br><strong>Firmware:</strong> v${esc(st.fwVersion)}`:'';
  document.getElementById('deviceInfoBox').innerHTML=`<strong>Device:</strong> ${esc(st.deviceName)}<br><strong>MAC:</strong> ${esc(st.mac)}<br><strong>Power:</strong> ${esc(st.battery)}${fw}`;
  document.getElementById('sleepEnToggle').checked=!!st.sleepEnabled;document.getElementById('autoDimToggle').checked=st.autoDimEnabled!==false;document.getElementById('s3WakeToggle').checked=!!st.s3Wake;renderSettingsLight(st);
});
document.getElementById('closeSettingsBtn').addEventListener('click',()=>settingsDlg.close());
document.getElementById('sleepEnToggle').addEventListener('change',async e=>{await api('/api/settings',{sleepEnabled:e.target.checked});await loadState();});
document.getElementById('autoDimToggle').addEventListener('change',async e=>{await api('/api/settings',{autoDimEnabled:e.target.checked});await loadState();});
document.getElementById('s3WakeToggle').addEventListener('change',async e=>{await api('/api/settings',{s3Wake:e.target.checked});await loadState();});
document.getElementById('lightRange').addEventListener('input',e=>setLightPct(Number(e.target.value),false));
document.getElementById('lightRange').addEventListener('change',e=>setLightPct(Number(e.target.value),true));
document.getElementById('lightDecBtn').addEventListener('click',()=>setLightPct(Number(document.getElementById('lightRange').value)-5,true));
document.getElementById('lightIncBtn').addEventListener('click',()=>setLightPct(Number(document.getElementById('lightRange').value)+5,true));
document.getElementById('lightSlotBtns').addEventListener('click',async e=>{const b=e.target.closest('button[data-slot]');if(b)renderSettingsLight(await api('/api/settings',{lightSlot:Number(b.dataset.slot)}));});
for(const id of ['preset1Sel','preset2Sel','preset3Sel'])document.getElementById(id).addEventListener('change',savePresetsFromUi);
document.getElementById('resetCountsBtn').addEventListener('click',async()=>{if(confirm('Reset all barcode counters to 0?')){await api('/api/counts/reset',{});await loadState();alert('All counters reset to 0.');}});
document.getElementById('clearQueueBtn').addEventListener('click',async()=>{if(confirm('Clear active queue?')){await api('/api/queue/clear',{});await loadState();}});

function xmlEsc(t){return String(t||'').replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');}
function downloadApProfile(ssid,pass){
  const s=xmlEsc(ssid),p=xmlEsc(pass);
  const xml=`<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">\n<plist version="1.0"><dict><key>PayloadContent</key><array><dict><key>AutoJoin</key><true/><key>EncryptionType</key><string>WPA2</string><key>Password</key><string>${p}</string><key>PayloadDisplayName</key><string>${s}</string><key>PayloadIdentifier</key><string>com.papercode.wifi</string><key>PayloadType</key><string>com.apple.wifi.managed</string><key>PayloadUUID</key><string>8D2A1F00-4E31-4B10-9F00-000000000001</string><key>PayloadVersion</key><integer>1</integer><key>ProxyType</key><string>None</string><key>SSID_STR</key><string>${s}</string></dict></array><key>PayloadDisplayName</key><string>PaperCode (${s})</string><key>PayloadIdentifier</key><string>com.papercode.profile</string><key>PayloadType</key><string>Configuration</string><key>PayloadUUID</key><string>8D2A1F00-4E31-4B10-9F01-000000000002</string><key>PayloadVersion</key><integer>1</integer></dict></plist>`;
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([xml],{type:'application/x-apple-aspen-config'}));
  a.download='papercode-wifi.mobileconfig';
  a.click();
}
function renderSavedNetworks(st){
  const box=document.getElementById('savedWifiList'),nets=st.savedNetworks||[];
  if(!nets.length){box.innerHTML='<div class="hint">No saved router networks yet.</div>';return;}
  box.innerHTML=nets.map((n,i)=>{
    const active=st.mode==='sta'&&st.ssid===n.ssid;
    return `<div class="pl-row"><span>${esc(n.ssid)}${active?' <span class="badge">Active</span>':(i===0?' <span class="badge">Primary</span>':'')}</span><div class="action-group"><button type="button" class="btn-sm btn-primary" data-wact="connect" data-ssid="${esc(n.ssid)}">Connect</button><button type="button" class="btn-sm btn-danger" data-wact="remove" data-ssid="${esc(n.ssid)}">✕</button></div></div>`;
  }).join('');
}
async function refreshWifiDialog(){
  const st=await api('/api/wifi/status');
  document.getElementById('wifiStatusText').textContent=st.mode==='sta'?`Connected to "${st.ssid}" (${st.ip} / http://${st.mdns}) | MAC: ${st.mac}`:`Offline AP "${st.apSsid}" (${st.ip}) | MAC: ${st.mac} | Saved: ${(st.savedNetworks||[]).length}`;
  renderSavedNetworks(st);
  if(st.savedSsid&&!document.getElementById('wifiSsid').value)document.getElementById('wifiSsid').value=st.savedSsid;
  if(st.mode==='sta')await refreshPortalBox();else document.getElementById('portalBox').hidden=true;
}
async function openWifiDialog(){
  document.getElementById('wifiScanList').innerHTML='';wifiDlg.showModal();
  try{await refreshWifiDialog();}catch(e){document.getElementById('wifiStatusText').textContent='Could not load Wi-Fi status.';}
}
document.getElementById('openWifiBtn').addEventListener('click',openWifiDialog);
document.getElementById('apWifiSetupBtn').addEventListener('click',openWifiDialog);
document.getElementById('bannerPortalOpenBtn').addEventListener('click',openWifiDialog);
document.getElementById('apReloadBtn').addEventListener('click',loadState);
document.getElementById('phoneWifiLink').addEventListener('click',e=>{
  const apSsid=state.apSsid||state.deviceName||'PaperCode',apPass=state.apPass||'12345678';
  if(navigator.clipboard)navigator.clipboard.writeText(apPass).catch(()=>{});
  const ua=navigator.userAgent||'';
  if(/iPad|iPhone|iPod/.test(ua)){
    e.preventDefault();
    if(document.getElementById('deviceStatus').textContent!=='Offline')window.location.href='/api/wifi/ap.mobileconfig';
    else downloadApProfile(apSsid,apPass);
  }else if(!/Android/i.test(ua)){
    e.preventDefault();
    alert(`Join Wi-Fi "${apSsid}" (password "${apPass}" copied), then tap Reload Page.`);
  }
});
document.getElementById('copyApPassBtn').addEventListener('click',()=>{const p=state.apPass||'12345678';navigator.clipboard&&navigator.clipboard.writeText(p);});
document.getElementById('savedWifiList').addEventListener('click',async e=>{
  const b=e.target.closest('button[data-wact]');if(!b)return;
  const ssid=b.dataset.ssid,act=b.dataset.wact;
  if(act==='connect'){await api('/api/wifi/config',{connectSsid:ssid});wifiDlg.close();alert('Connecting PaperCode to "'+ssid+'".');}
  else if(act==='remove'){await api('/api/wifi/config',{removeSsid:ssid});await refreshWifiDialog();await loadState();}
});
document.getElementById('saveOnlyWifiBtn').addEventListener('click',async()=>{
  const ssid=document.getElementById('wifiSsid').value.trim();if(!ssid){document.getElementById('wifiSsid').focus();return;}
  await api('/api/wifi/config',{ssid,pass:document.getElementById('wifiPass').value,saveOnly:true});
  document.getElementById('wifiPass').value='';await refreshWifiDialog();await loadState();
});
async function refreshPortalBox(){
  try{
    const p=await api('/api/wifi/portal');
    document.getElementById('portalBox').hidden=!p.detected&&!p.checked;
    document.getElementById('portalStatusTxt').textContent=p.summary||'Checked';
    if(p.formAction||p.portalUrl)document.getElementById('portalUrlIn').value=p.formAction||p.portalUrl;
    if(p.formFields)document.getElementById('portalBodyIn').value=p.formFields;
  }catch(e){}
}
document.getElementById('bannerPortalAcceptBtn').addEventListener('click',async()=>{const r=await api('/api/wifi/portal/accept',{});alert(r.message||'Done');await loadState();});
document.getElementById('checkPortalBtn').addEventListener('click',refreshPortalBox);
document.getElementById('autoAcceptPortalBtn').addEventListener('click',async()=>{const r=await api('/api/wifi/portal/accept',{});document.getElementById('portalStatusTxt').textContent=r.message||'Done';await loadState();});
document.getElementById('customSubmitPortalBtn').addEventListener('click',async()=>{const r=await api('/api/wifi/portal/submit',{url:document.getElementById('portalUrlIn').value.trim(),method:'POST',body:document.getElementById('portalBodyIn').value.trim()});document.getElementById('portalStatusTxt').textContent=r.message||'Done';await loadState();});
document.getElementById('cancelWifiBtn').addEventListener('click',()=>wifiDlg.close());
document.getElementById('togglePassBtn').addEventListener('click',e=>{const p=document.getElementById('wifiPass');p.type=p.type==='password'?'text':'password';e.currentTarget.textContent=p.type==='text'?'Hide':'Show';});
document.getElementById('scanWifiBtn').addEventListener('click',async()=>{
  const el=document.getElementById('wifiScanList');el.innerHTML='<span class="hint">Scanning...</span>';
  try{const nets=await api('/api/wifi/scan');el.innerHTML=nets.length?nets.map(n=>`<button type="button" class="chip" data-ssid="${esc(n.ssid)}">${esc(n.ssid)} (${n.rssi}dBm)</button>`).join(''):'<span class="hint">No networks.</span>';}catch(e){el.innerHTML='<span class="hint">Scan failed.</span>';}
});
document.getElementById('wifiScanList').addEventListener('click',e=>{const b=e.target.closest('button[data-ssid]');if(b){document.getElementById('wifiSsid').value=b.dataset.ssid;document.getElementById('wifiPass').focus();}});
document.getElementById('wifiForm').addEventListener('submit',async e=>{e.preventDefault();const ssid=document.getElementById('wifiSsid').value.trim();if(!ssid)return;await api('/api/wifi/config',{ssid,pass:document.getElementById('wifiPass').value,clear:false});wifiDlg.close();alert('Connecting PaperCode to "'+ssid+'".');});
document.getElementById('forgetWifiBtn').addEventListener('click',async()=>{await api('/api/wifi/config',{clear:true});wifiDlg.close();alert('Saved Wi-Fi cleared.');});
document.getElementById('saveExitBtn').addEventListener('click',async()=>{if(confirm('Save and exit Wi-Fi mode?')){await fetch('/api/save',{method:'POST'});alert('Wi-Fi turning off.');}});
document.getElementById('rebootBtn').addEventListener('click',async()=>{if(confirm('Reboot to M5Launcher?'))await fetch('/api/restart',{method:'POST'});});
function openTransferDialog(){transferDlg.showModal();}
document.getElementById('exportBtn').addEventListener('click',openTransferDialog);
document.getElementById('importBtn').addEventListener('click',openTransferDialog);
document.getElementById('libTransferBtn').addEventListener('click',openTransferDialog);
document.getElementById('settingsTransferBtn').addEventListener('click',openTransferDialog);
document.getElementById('closeTransferBtn').addEventListener('click',()=>transferDlg.close());
document.getElementById('doExportBtn').addEventListener('click',()=>{const inc=document.getElementById('expSettingsToggle').checked?1:0;window.location.href='/api/export?settings='+inc;});
document.getElementById('doImportBtn').addEventListener('click',()=>document.getElementById('importFile').click());
document.getElementById('importFile').addEventListener('change',ev=>{const f=ev.target.files[0];ev.target.value='';if(!f)return;const r=new FileReader();r.onload=async()=>{const merge=document.getElementById('importModeSel').value==='merge'?1:0,impSet=document.getElementById('impSettingsToggle').checked?1:0;const res=await fetch(`/api/import?merge=${merge}&settings=${impSet}`,{method:'POST',headers:{'Content-Type':'application/json'},body:r.result});if(res.ok){transferDlg.close();await loadState();alert('Import complete.');}else alert('Import failed');};r.readAsText(f);});

function mapScannedFormat(fmt){
  const f=String(fmt||'').toLowerCase();
  if(f.includes('qr')||f.includes('aztec')||f.includes('data_matrix')||f.includes('datamatrix')||f.includes('pdf'))return 'qr';
  if(f.includes('code_128')||f.includes('code128')||f.includes('ean')||f.includes('upc')||f.includes('code_39')||f.includes('code39')||f.includes('codabar')||f.includes('itf'))return 'code128';
  return 'auto';
}
function fillScanned(val,fmt){
  document.getElementById('itemCode').value=val;
  if(fmt)document.getElementById('itemType').value=mapScannedFormat(fmt);
  if(!document.getElementById('itemTitle').value)document.getElementById('itemTitle').value='Scanned Card';
  stopCamera();
}
async function startCameraScan(appendQ){
  openAddModal(appendQ);const video=document.getElementById('scanner-video'),prompt=document.getElementById('cameraPrompt');prompt.hidden=false;
  if(!window.isSecureContext||!navigator.mediaDevices||!navigator.mediaDevices.getUserMedia){
    prompt.textContent='Live camera requires HTTPS. Use "Snap / Upload Photo" below, or connect via the HTTPS Companion PWA.';
    return;
  }
  if(!('BarcodeDetector' in window)){
    prompt.textContent='Live browser BarcodeDetector is unavailable here. Use "Snap / Upload Photo" below or the HTTPS Companion PWA.';
    return;
  }
  prompt.textContent='Point camera at barcode, or snap a photo below:';
  try{
    videoStream=await navigator.mediaDevices.getUserMedia({video:{facingMode:'environment'}});
    video.srcObject=videoStream;video.style.display='block';await video.play();
    const det=new BarcodeDetector();
    const t=setInterval(async()=>{
      if(!videoStream){clearInterval(t);return;}
      try{const h=await det.detect(video);if(h.length){fillScanned(h[0].rawValue,h[0].format);clearInterval(t);}}catch(e){}
    },300);
  }catch(e){
    prompt.textContent='Camera blocked or unavailable ('+(e&&e.message?e.message:'permission denied')+'). Use "Snap / Upload Photo" below.';
  }
}
document.getElementById('snapPhotoBtn').addEventListener('click',()=>document.getElementById('photoFile').click());
document.getElementById('photoFile').addEventListener('change',async ev=>{
  const f=ev.target.files[0];ev.target.value='';if(!f)return;
  if(!('BarcodeDetector' in window)){alert('Offline photo decoding requires Android Chrome or the HTTPS/PWA Companion App.');return;}
  try{
    const bmp=await createImageBitmap(f),det=new BarcodeDetector(),hits=await det.detect(bmp);
    if(hits.length)fillScanned(hits[0].rawValue,hits[0].format);
    else alert('No barcode found in photo.');
  }catch(e){alert('Could not decode photo: '+(e&&e.message?e.message:'unsupported image'));}
});
document.getElementById('scanCardBtn').addEventListener('click',()=>startCameraScan(true));
document.getElementById('libScanBtn').addEventListener('click',()=>startCameraScan(false));
function stopCamera(){if(videoStream){videoStream.getTracks().forEach(t=>t.stop());videoStream=null;}document.getElementById('scanner-video').style.display='none';document.getElementById('cameraPrompt').hidden=true;}
window.addEventListener('load',loadState);
</script>
</body>
</html>
)rawliteral";
