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
:root {
  --bg: #0d1117;
  --surface: #161b22;
  --card: #21262d;
  --border: #30363d;
  --primary: #238636;
  --accent: #58a6ff;
  --danger: #da3633;
  --text: #c9d1d9;
  --heading: #f0f6fc;
  --muted: #8b949e;
}
* { box-sizing: border-box; margin: 0; padding: 0; font-family: system-ui, -apple-system, sans-serif; }
body { background: var(--bg); color: var(--text); padding-bottom: 92px; }
header { background: var(--surface); border-bottom: 1px solid var(--border); padding: 12px 14px; position: sticky; top: 0; z-index: 50; display: flex; justify-content: space-between; align-items: center; gap: 8px; flex-wrap: wrap; }
.logo-title { font-size: 1.05rem; font-weight: 700; color: var(--heading); }
.hdr-right { display: flex; align-items: center; gap: 6px; flex-wrap: wrap; }
.status-pill { font-size: 0.72rem; padding: 5px 9px; border-radius: 12px; background: rgba(88,166,255,0.15); color: var(--accent); border: 1px solid rgba(88,166,255,0.3); }
.container { max-width: 660px; margin: 0 auto; padding: 14px; }
.tabs { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; background: var(--surface); padding: 4px; border-radius: 10px; border: 1px solid var(--border); margin-bottom: 14px; }
.tab-btn { min-height: 40px; background: transparent; border: none; color: var(--muted); font-size: 0.88rem; border-radius: 7px; }
.tab-btn.active { background: var(--card); color: var(--heading); border: 1px solid var(--border); }
.toolbar { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 14px; }
button { cursor: pointer; border-radius: 8px; font-weight: 600; font-size: 0.92rem; min-height: 46px; padding: 9px 12px; display: inline-flex; align-items: center; justify-content: center; gap: 6px; color: var(--heading); background: var(--card); border: 1px solid var(--border); }
button:disabled { opacity: 0.45; cursor: not-allowed; }
button:focus-visible, input:focus-visible, select:focus-visible { outline: 3px solid var(--accent); outline-offset: 2px; }
.btn-primary { background: var(--primary); border-color: transparent; color: #fff; }
.btn-accent { background: #1f6feb; border-color: transparent; color: #fff; }
.btn-danger { background: var(--danger); border-color: transparent; color: #fff; }
.btn-sm { min-height: 36px; padding: 5px 9px; font-size: 0.8rem; }
.section-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; gap: 8px; flex-wrap: wrap; }
.section-title { font-size: 0.82rem; text-transform: uppercase; letter-spacing: 0.05em; color: var(--muted); }
.card-list { display: flex; flex-direction: column; gap: 10px; }
.item-card { background: var(--surface); border: 1px solid var(--border); border-radius: 12px; padding: 12px; }
.item-card.active { border-color: var(--accent); box-shadow: 0 0 12px rgba(88,166,255,0.2); }
.card-top { display: flex; justify-content: space-between; align-items: flex-start; gap: 8px; margin-bottom: 6px; }
.card-title { font-size: 1rem; font-weight: 600; color: var(--heading); }
.badge { font-size: 0.68rem; font-weight: 700; text-transform: uppercase; padding: 2px 7px; border-radius: 6px; border: 1px solid var(--border); color: var(--muted); white-space: nowrap; }
.badge-code128 { color: #ff7b72; border-color: rgba(255,123,114,0.35); }
.badge-qr { color: #79c0ff; border-color: rgba(121,192,255,0.35); }
.card-code { font-family: monospace; font-size: 0.88rem; background: var(--bg); padding: 7px 9px; border-radius: 6px; border: 1px solid var(--card); margin-bottom: 6px; word-break: break-all; color: #79c0ff; }
.card-notes { font-size: 0.8rem; color: var(--muted); margin-bottom: 8px; }
.card-actions { display: flex; justify-content: space-between; align-items: center; border-top: 1px solid var(--border); padding-top: 8px; gap: 6px; flex-wrap: wrap; }
.action-group { display: flex; gap: 6px; flex-wrap: wrap; }
.bottom-bar { position: fixed; bottom: 0; left: 0; right: 0; background: var(--surface); border-top: 1px solid var(--border); padding: 10px 14px; display: flex; gap: 10px; max-width: 660px; margin: 0 auto; z-index: 50; }
.bottom-bar button { flex: 1; }
dialog { margin: auto; background: var(--surface); color: var(--text); border: 1px solid var(--border); border-radius: 14px; width: min(94vw, 500px); max-height: 90vh; overflow-y: auto; padding: 18px; }
dialog:modal { overscroll-behavior: contain; }
dialog::backdrop { background: rgba(0,0,0,0.75); backdrop-filter: blur(3px); }
.dlg-title { font-size: 1.15rem; font-weight: 700; color: var(--heading); margin-bottom: 12px; }
.field { display: flex; flex-direction: column; gap: 0.3rem; margin-block-end: 0.9rem; }
label { font-size: 0.82rem; font-weight: 600; color: var(--muted); }
input[type="text"], input[type="password"], input[type="search"], select { width: 100%; background: var(--card); border: 1px solid var(--border); border-radius: 8px; color: #fff; padding: 0.65rem; font: inherit; font-size: max(1rem, 1em); min-height: 44px; }
input[type="range"] { width: 100%; accent-color: var(--accent); min-height: 32px; }
.check-row { display: flex; align-items: center; justify-content: space-between; gap: 10px; background: var(--card); border: 1px solid var(--border); border-radius: 8px; padding: 10px 12px; margin-bottom: 10px; }
.check-row input[type="checkbox"] { width: 22px; height: 22px; accent-color: var(--accent); }
.pass-row { display: flex; gap: 8px; }
.pass-row input { flex: 1; }
.dlg-footer { display: flex; justify-content: flex-end; gap: 8px; margin-top: 14px; flex-wrap: wrap; }
.scan-list { display: flex; flex-wrap: wrap; gap: 6px; margin-bottom: 10px; }
.chip { min-height: 34px; padding: 4px 10px; font-size: 0.78rem; border-radius: 16px; }
.hint { font-size: 0.8rem; color: var(--muted); margin-bottom: 8px; line-height: 1.4; }
.info-box { background: var(--bg); border: 1px solid var(--border); border-radius: 8px; padding: 10px; font-size: 0.82rem; margin-bottom: 12px; line-height: 1.5; }
.pl-row { display: flex; justify-content: space-between; align-items: center; gap: 6px; padding: 6px 8px; background: var(--card); border: 1px solid var(--border); border-radius: 8px; margin-bottom: 6px; }
#scanner-video { width: 100%; border-radius: 8px; background: #000; display: none; margin-bottom: 10px; }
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
  <div class="tabs" role="tablist">
    <button type="button" class="tab-btn active" data-tab="queue" role="tab" aria-selected="true">Queue (<span id="tabQueueCnt">0</span>)</button>
    <button type="button" class="tab-btn" data-tab="library" role="tab" aria-selected="false">Library (<span id="tabLibCnt">0</span>)</button>
    <button type="button" class="tab-btn" data-tab="playlists" role="tab" aria-selected="false">Playlists (<span id="tabPlCnt">0</span>)</button>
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
        <button type="button" class="btn-sm" id="exportBtn">Backup</button>
        <button type="button" class="btn-sm" id="importBtn">Import</button>
        <input type="file" id="importFile" hidden accept=".json">
      </div>
    </div>
    <div id="queueList" class="card-list"></div>
  </section>

  <section id="panel-library" hidden>
    <div class="toolbar">
      <button type="button" class="btn-primary" id="libAddBtn">+ New Barcode</button>
      <button type="button" id="libScanBtn">Scan Card</button>
    </div>
    <div class="field">
      <input type="search" id="libSearch" placeholder="Filter library by title, code, or notes...">
    </div>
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

<dialog id="itemDialog" closedby="any" aria-labelledby="itemDlgTitle">
  <h1 id="itemDlgTitle" class="dlg-title">Add Barcode</h1>
  <video id="scanner-video" playsinline></video>
  <div id="cameraPrompt" class="hint" hidden>Point phone camera at barcode to auto-fill...</div>
  <form id="itemForm">
    <div class="field">
      <label for="itemTitle">Title / Label</label>
      <input type="text" id="itemTitle" placeholder="e.g. Costco Membership" autofocus>
    </div>
    <div class="field">
      <label for="itemCode">Barcode Value / Payload *</label>
      <input type="text" id="itemCode" required autocorrect="off" autocapitalize="none" spellcheck="false">
    </div>
    <div class="field">
      <label for="itemType">Format</label>
      <select id="itemType">
        <option value="auto">Auto-detect (1D numbers, 2D URLs)</option>
        <option value="code128">1D Barcode (Code 128)</option>
        <option value="qr">2D Barcode (QR Code)</option>
      </select>
    </div>
    <div class="field">
      <label for="itemNotes">Notes / Subtext (Optional)</label>
      <input type="text" id="itemNotes" placeholder="e.g. Primary card #1">
    </div>
    <label class="check-row" id="addToQueueWrap">
      <span>Also append to Active Queue</span>
      <input type="checkbox" id="itemAddToQueue" checked>
    </label>
    <div class="dlg-footer">
      <button type="button" id="cancelItemBtn">Cancel</button>
      <button type="submit" class="btn-primary" id="saveItemBtn">Save</button>
    </div>
  </form>
</dialog>

<dialog id="playlistDialog" closedby="any" aria-labelledby="plDlgTitle">
  <h1 id="plDlgTitle" class="dlg-title">Edit Playlist</h1>
  <form id="plForm">
    <div class="field">
      <label for="plName">Playlist Name *</label>
      <input type="text" id="plName" required placeholder="e.g. Travel, Errands, Gym">
    </div>
    <div class="section-title" style="margin-bottom:6px;">Items in Playlist (Ordered)</div>
    <div id="plSelectedList" style="margin-bottom:12px;"></div>
    <div class="section-title" style="margin-bottom:6px;">Add from Library</div>
    <div id="plLibraryPicker" class="scan-list"></div>
    <div class="dlg-footer">
      <button type="button" id="cancelPlBtn">Cancel</button>
      <button type="submit" class="btn-primary">Save Playlist</button>
    </div>
  </form>
</dialog>

<dialog id="settingsDialog" closedby="any" aria-labelledby="settingsDlgTitle">
  <h1 id="settingsDlgTitle" class="dlg-title">Device Settings</h1>
  <div class="info-box" id="deviceInfoBox">Loading device info...</div>
  <label class="check-row">
    <span>Auto-Sleep after 3 min inactivity</span>
    <input type="checkbox" id="sleepEnToggle">
  </label>
  <div class="field">
    <label for="lightRange">Frontlight Brightness: <span id="lightPctText">0%</span></label>
    <div class="scan-list" id="lightSlotBtns" style="margin:4px 0 8px;">
      <button type="button" class="chip" data-slot="0" id="slotBtn0">Off</button>
      <button type="button" class="chip" data-slot="1" id="slotBtn1">Low 25%</button>
      <button type="button" class="chip" data-slot="2" id="slotBtn2">Med 55%</button>
      <button type="button" class="chip" data-slot="3" id="slotBtn3">High 90%</button>
    </div>
    <input type="range" id="lightRange" min="0" max="100" step="5" value="0">
    <div class="scan-list" style="margin-top:6px;">
      <button type="button" class="chip" id="lightDecBtn">-5%</button>
      <button type="button" class="chip" id="lightIncBtn">+5%</button>
    </div>
  </div>
  <div class="field">
    <label>Sun-Button Presets (5% steps)</label>
    <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:8px;">
      <div><label for="preset1Sel">Low</label><select id="preset1Sel"></select></div>
      <div><label for="preset2Sel">Med</label><select id="preset2Sel"></select></div>
      <div><label for="preset3Sel">High</label><select id="preset3Sel"></select></div>
    </div>
  </div>
  <div class="dlg-footer">
    <button type="button" id="closeSettingsBtn">Done</button>
  </div>
</dialog>

<dialog id="wifiDialog" closedby="any" aria-labelledby="wifiDlgTitle">
  <h1 id="wifiDlgTitle" class="dlg-title">Wi-Fi Connection Settings</h1>
  <p class="hint" id="wifiStatusText" role="status" aria-live="polite">Checking Wi-Fi...</p>
  <div style="margin-bottom:10px;">
    <button type="button" class="btn-sm" id="scanWifiBtn">Scan Nearby Networks</button>
  </div>
  <div id="wifiScanList" class="scan-list"></div>
  <form id="wifiForm">
    <div class="field">
      <label for="wifiSsid">Network SSID *</label>
      <input type="text" id="wifiSsid" required autocorrect="off" autocapitalize="none" spellcheck="false" autofocus>
    </div>
    <div class="field">
      <label for="wifiPass">Password</label>
      <div class="pass-row">
        <input type="password" id="wifiPass" autocomplete="current-password">
        <button type="button" id="togglePassBtn" aria-pressed="false">Show</button>
      </div>
    </div>
    <div class="dlg-footer">
      <button type="button" class="btn-danger btn-sm" id="forgetWifiBtn">Forget (Use AP)</button>
      <button type="button" id="cancelWifiBtn">Cancel</button>
      <button type="submit" class="btn-primary">Save &amp; Connect</button>
    </div>
  </form>
</dialog>

<script>
let state = {
  items: [], library: [], playlists: [], queue: [],
  activeIndex: 0, activePlaylistId: '', sleepEnabled: true, frontlight: 0,
  deviceName: 'PaperCode', mac: '', battery: '', storage: 'Flash', wifiMode: 'ap', charging: false
};
let editLibId = '';
let editPlId = '';
let editPlItemIds = [];
let videoStream = null;

const itemDlg = document.getElementById('itemDialog');
const plDlg = document.getElementById('playlistDialog');
const settingsDlg = document.getElementById('settingsDialog');
const wifiDlg = document.getElementById('wifiDialog');

itemDlg.addEventListener('close', () => stopCamera());

function esc(t) {
  return t ? String(t).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;') : '';
}

async function api(url, bodyObj = null) {
  const opts = bodyObj === null ? { method: 'GET' } : {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(bodyObj)
  };
  const r = await fetch(url, opts);
  if (!r.ok) throw new Error('Request failed');
  return r.json();
}

async function loadState() {
  try {
    const data = await api('/api/queue');
    state = Object.assign(state, data);
    const modeTag = state.wifiMode === 'sta' ? 'LAN' : 'AP';
    const chg = state.charging ? ' ⚡' : '';
    document.getElementById('deviceStatus').textContent = `${modeTag} | ${state.storage} | ${state.battery}${chg}`;
    document.getElementById('tabQueueCnt').textContent = (state.items || []).length;
    document.getElementById('tabLibCnt').textContent = (state.library || []).length;
    document.getElementById('tabPlCnt').textContent = (state.playlists || []).length;
    const pl = (state.playlists || []).find(p => p.id === state.activePlaylistId);
    document.getElementById('activePlLabel').textContent = pl ? `Active Queue (${pl.name})` : 'Active Queue';
    renderQueue();
    renderLibrary();
    renderPlaylists();
  } catch (e) {
    document.getElementById('deviceStatus').textContent = 'Offline';
  }
}

function renderQueue() {
  const box = document.getElementById('queueList');
  const items = state.items || [];
  if (!items.length) {
    box.innerHTML = '<div class="hint" style="text-align:center;padding:30px 10px;">Active queue is empty. Add items from Library or load a Playlist.</div>';
    return;
  }
  box.innerHTML = items.map((item, idx) => {
    const active = idx === state.activeIndex;
    const label = item.type === 'code128' ? '1D Code 128' : (item.type === 'qr' ? '2D QR' : 'Auto');
    const cls = item.type === 'code128' ? 'badge-code128' : (item.type === 'qr' ? 'badge-qr' : '');
    return `<div class="item-card ${active ? 'active' : ''}">
      <div class="card-top"><div class="card-title">${esc(item.title || 'Untitled')}</div><span class="badge ${cls}">${label}</span></div>
      <div class="card-code">${esc(item.code)}</div>
      ${item.notes ? `<div class="card-notes">${esc(item.notes)}</div>` : ''}
      <div class="card-actions">
        <div class="action-group">
          <button type="button" class="btn-sm ${active ? 'btn-primary' : ''}" data-act="select" data-idx="${idx}">${active ? 'On Screen' : 'Show'}</button>
          <button type="button" class="btn-sm" data-act="edit-lib" data-id="${esc(item.id)}">Edit</button>
        </div>
        <div class="action-group">
          <button type="button" class="btn-sm" data-act="up" data-idx="${idx}" ${idx === 0 ? 'disabled' : ''}>▲</button>
          <button type="button" class="btn-sm" data-act="down" data-idx="${idx}" ${idx === items.length - 1 ? 'disabled' : ''}>▼</button>
          <button type="button" class="btn-sm btn-danger" data-act="qrem" data-idx="${idx}">Remove</button>
        </div>
      </div>
    </div>`;
  }).join('');
}

function renderLibrary() {
  const box = document.getElementById('libraryList');
  const q = (document.getElementById('libSearch').value || '').toLowerCase().trim();
  const list = (state.library || []).filter(it =>
    !q || (it.title || '').toLowerCase().includes(q) || (it.code || '').toLowerCase().includes(q) || (it.notes || '').toLowerCase().includes(q)
  );
  if (!list.length) {
    box.innerHTML = '<div class="hint" style="text-align:center;padding:30px 10px;">No matching library items.</div>';
    return;
  }
  box.innerHTML = list.map(item => {
    const label = item.type === 'code128' ? '1D Code 128' : (item.type === 'qr' ? '2D QR' : 'Auto');
    const cls = item.type === 'code128' ? 'badge-code128' : (item.type === 'qr' ? 'badge-qr' : '');
    return `<div class="item-card">
      <div class="card-top"><div class="card-title">${esc(item.title || 'Untitled')}</div><span class="badge ${cls}">${label}</span></div>
      <div class="card-code">${esc(item.code)}</div>
      ${item.notes ? `<div class="card-notes">${esc(item.notes)}</div>` : ''}
      <div class="card-actions">
        <div class="action-group">
          <button type="button" class="btn-sm btn-primary" data-act="qadd" data-id="${esc(item.id)}">+ Queue</button>
          <button type="button" class="btn-sm" data-act="edit-lib" data-id="${esc(item.id)}">Edit</button>
        </div>
        <button type="button" class="btn-sm btn-danger" data-act="del-lib" data-id="${esc(item.id)}">Delete</button>
      </div>
    </div>`;
  }).join('');
}

function renderPlaylists() {
  const box = document.getElementById('playlistList');
  const pls = state.playlists || [];
  if (!pls.length) {
    box.innerHTML = '<div class="hint" style="text-align:center;padding:30px 10px;">No playlists yet. Create one to group barcodes for trips or stores.</div>';
    return;
  }
  const byId = Object.fromEntries((state.library || []).map(i => [i.id, i]));
  box.innerHTML = pls.map(pl => {
    const active = pl.id === state.activePlaylistId;
    const names = (pl.itemIds || []).map(id => byId[id] ? byId[id].title : '').filter(Boolean);
    return `<div class="item-card ${active ? 'active' : ''}">
      <div class="card-top"><div class="card-title">${esc(pl.name)}</div><span class="badge">${(pl.itemIds || []).length} items</span></div>
      <div class="card-notes">${esc(names.join(' • ') || 'Empty playlist')}</div>
      <div class="card-actions">
        <div class="action-group">
          <button type="button" class="btn-sm ${active ? 'btn-primary' : 'btn-accent'}" data-act="pl-load" data-id="${esc(pl.id)}">Load Queue</button>
          <button type="button" class="btn-sm" data-act="pl-append" data-id="${esc(pl.id)}">+ Append</button>
        </div>
        <div class="action-group">
          <button type="button" class="btn-sm" data-act="pl-edit" data-id="${esc(pl.id)}">Edit</button>
          <button type="button" class="btn-sm btn-danger" data-act="pl-del" data-id="${esc(pl.id)}">✕</button>
        </div>
      </div>
    </div>`;
  }).join('');
}

document.querySelectorAll('.tab-btn').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.tab-btn').forEach(b => {
      const on = b === btn;
      b.classList.toggle('active', on);
      b.setAttribute('aria-selected', String(on));
    });
    for (const name of ['queue', 'library', 'playlists']) {
      document.getElementById('panel-' + name).hidden = (btn.dataset.tab !== name);
    }
  });
});

document.querySelector('.container').addEventListener('click', async (e) => {
  const btn = e.target.closest('button[data-act]');
  if (!btn) return;
  const act = btn.dataset.act;
  const idx = Number(btn.dataset.idx);
  const id = btn.dataset.id;

  if (act === 'select') {
    await fetch('/api/select?index=' + idx, { method: 'POST' });
    state.activeIndex = idx;
    renderQueue();
  } else if (act === 'up') {
    await fetch(`/api/reorder?from=${idx}&to=${idx - 1}`, { method: 'POST' });
    await loadState();
  } else if (act === 'down') {
    await fetch(`/api/reorder?from=${idx}&to=${idx + 1}`, { method: 'POST' });
    await loadState();
  } else if (act === 'qrem') {
    await fetch('/api/delete?index=' + idx, { method: 'POST' });
    await loadState();
  } else if (act === 'qadd') {
    await api('/api/queue/add', { id });
    await loadState();
  } else if (act === 'edit-lib') {
    const item = (state.library || []).find(i => i.id === id);
    if (!item) return;
    editLibId = item.id;
    document.getElementById('itemDlgTitle').textContent = 'Edit Barcode';
    document.getElementById('itemTitle').value = item.title || '';
    document.getElementById('itemCode').value = item.code || '';
    document.getElementById('itemType').value = item.type || 'auto';
    document.getElementById('itemNotes').value = item.notes || '';
    document.getElementById('addToQueueWrap').hidden = true;
    itemDlg.showModal();
  } else if (act === 'del-lib' && confirm('Delete from Library, all Playlists, and Active Queue?')) {
    await api('/api/library/delete', { id });
    await loadState();
  } else if (act === 'pl-load') {
    await api('/api/playlists/load', { id, append: false });
    await loadState();
  } else if (act === 'pl-append') {
    await api('/api/playlists/load', { id, append: true });
    await loadState();
  } else if (act === 'pl-edit') {
    const pl = (state.playlists || []).find(p => p.id === id);
    if (pl) openPlaylistModal(pl);
  } else if (act === 'pl-del' && confirm('Delete this playlist?')) {
    await api('/api/playlists/delete', { id });
    await loadState();
  }
});

document.getElementById('libSearch').addEventListener('input', renderLibrary);

function openAddModal(appendDefault) {
  editLibId = '';
  document.getElementById('itemDlgTitle').textContent = 'Add Barcode';
  document.getElementById('itemForm').reset();
  document.getElementById('addToQueueWrap').hidden = false;
  document.getElementById('itemAddToQueue').checked = appendDefault;
  itemDlg.showModal();
}

document.getElementById('openAddBtn').addEventListener('click', () => openAddModal(true));
document.getElementById('libAddBtn').addEventListener('click', () => openAddModal(false));
document.getElementById('cancelItemBtn').addEventListener('click', () => itemDlg.close());

document.getElementById('itemForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const codeEl = document.getElementById('itemCode');
  if (!codeEl.value.trim()) { codeEl.focus(); return; }
  const btn = document.getElementById('saveItemBtn');
  btn.disabled = true;
  try {
    await api('/api/library/upsert', {
      id: editLibId,
      title: document.getElementById('itemTitle').value.trim(),
      code: codeEl.value.trim(),
      type: document.getElementById('itemType').value,
      notes: document.getElementById('itemNotes').value.trim(),
      addToQueue: !editLibId && document.getElementById('itemAddToQueue').checked
    });
    itemDlg.close();
    await loadState();
  } finally {
    btn.disabled = false;
  }
});

function openPlaylistModal(pl = null) {
  editPlId = pl ? pl.id : '';
  editPlItemIds = pl ? [...(pl.itemIds || [])] : [];
  document.getElementById('plDlgTitle').textContent = pl ? 'Edit Playlist' : 'New Playlist';
  document.getElementById('plName').value = pl ? pl.name : '';
  renderPlaylistEditor();
  plDlg.showModal();
}

function renderPlaylistEditor() {
  const byId = Object.fromEntries((state.library || []).map(i => [i.id, i]));
  const selEl = document.getElementById('plSelectedList');
  selEl.innerHTML = editPlItemIds.length ? editPlItemIds.map((id, idx) => {
    const it = byId[id];
    if (!it) return '';
    return `<div class="pl-row">
      <span>${idx + 1}. ${esc(it.title || it.code)}</span>
      <div class="action-group">
        <button type="button" class="btn-sm" data-plact="up" data-idx="${idx}" ${idx === 0 ? 'disabled' : ''}>▲</button>
        <button type="button" class="btn-sm" data-plact="down" data-idx="${idx}" ${idx === editPlItemIds.length - 1 ? 'disabled' : ''}>▼</button>
        <button type="button" class="btn-sm btn-danger" data-plact="rem" data-idx="${idx}">✕</button>
      </div>
    </div>`;
  }).join('') : '<div class="hint">No items yet. Tap items below to add.</div>';

  const pickEl = document.getElementById('plLibraryPicker');
  pickEl.innerHTML = (state.library || []).map(it =>
    `<button type="button" class="chip" data-plpick="${esc(it.id)}">+ ${esc(it.title || it.code)}</button>`
  ).join('') || '<span class="hint">Library is empty.</span>';
}

document.getElementById('newPlBtn').addEventListener('click', () => openPlaylistModal(null));
document.getElementById('cancelPlBtn').addEventListener('click', () => plDlg.close());
document.getElementById('plSelectedList').addEventListener('click', (e) => {
  const b = e.target.closest('button[data-plact]');
  if (!b) return;
  const idx = Number(b.dataset.idx);
  const act = b.dataset.plact;
  if (act === 'up' && idx > 0) [editPlItemIds[idx - 1], editPlItemIds[idx]] = [editPlItemIds[idx], editPlItemIds[idx - 1]];
  else if (act === 'down' && idx < editPlItemIds.length - 1) [editPlItemIds[idx + 1], editPlItemIds[idx]] = [editPlItemIds[idx], editPlItemIds[idx + 1]];
  else if (act === 'rem') editPlItemIds.splice(idx, 1);
  renderPlaylistEditor();
});
document.getElementById('plLibraryPicker').addEventListener('click', (e) => {
  const b = e.target.closest('button[data-plpick]');
  if (b) { editPlItemIds.push(b.dataset.plpick); renderPlaylistEditor(); }
});
document.getElementById('plForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const name = document.getElementById('plName').value.trim();
  if (!name) return;
  await api('/api/playlists/upsert', { id: editPlId, name, itemIds: editPlItemIds });
  plDlg.close();
  await loadState();
});

function pwmToPct5(pwm) {
  return Math.min(100, Math.max(0, Math.round((Number(pwm || 0) * 100) / 255 / 5) * 5));
}
function pctToPwm(pct) {
  return Math.min(255, Math.max(0, Math.round((Number(pct || 0) * 255) / 100)));
}
const pctOpts = Array.from({length: 20}, (_, i) => {
  const v = (i + 1) * 5;
  return `<option value="${v}">${v}%</option>`;
}).join('');
for (const id of ['preset1Sel', 'preset2Sel', 'preset3Sel']) {
  document.getElementById(id).innerHTML = pctOpts;
}
function renderSettingsLight(st) {
  const presets = st.lightPresets || [25, 55, 90];
  const slot = Number(st.lightSlot || 0);
  const pct = pwmToPct5(st.frontlight);
  document.getElementById('lightRange').value = pct;
  document.getElementById('lightPctText').textContent = pct + '%';
  document.getElementById('slotBtn1').textContent = `Low ${presets[0]}%`;
  document.getElementById('slotBtn2').textContent = `Med ${presets[1]}%`;
  document.getElementById('slotBtn3').textContent = `High ${presets[2]}%`;
  for (let s = 0; s <= 3; s++) {
    document.getElementById('slotBtn' + s).classList.toggle('btn-primary', slot === s);
  }
  document.getElementById('preset1Sel').value = String(presets[0]);
  document.getElementById('preset2Sel').value = String(presets[1]);
  document.getElementById('preset3Sel').value = String(presets[2]);
}
async function setLightPct(pct, save) {
  const p = Math.min(100, Math.max(0, Math.round(pct / 5) * 5));
  document.getElementById('lightRange').value = p;
  document.getElementById('lightPctText').textContent = p + '%';
  if (save) renderSettingsLight(await api('/api/settings', { frontlight: pctToPwm(p) }));
}
async function savePresetsFromUi() {
  const presets = [
    Number(document.getElementById('preset1Sel').value),
    Number(document.getElementById('preset2Sel').value),
    Number(document.getElementById('preset3Sel').value)
  ];
  renderSettingsLight(await api('/api/settings', { lightPresets: presets }));
}
document.getElementById('openSettingsBtn').addEventListener('click', async () => {
  settingsDlg.showModal();
  const st = await api('/api/settings');
  document.getElementById('deviceInfoBox').innerHTML =
    `<strong>Device:</strong> ${esc(st.deviceName)}<br><strong>MAC:</strong> ${esc(st.mac)}<br><strong>Power:</strong> ${esc(st.battery)}`;
  document.getElementById('sleepEnToggle').checked = !!st.sleepEnabled;
  renderSettingsLight(st);
});
document.getElementById('closeSettingsBtn').addEventListener('click', () => settingsDlg.close());
document.getElementById('sleepEnToggle').addEventListener('change', async (e) => {
  await api('/api/settings', { sleepEnabled: e.target.checked });
  await loadState();
});
document.getElementById('lightRange').addEventListener('input', (e) => setLightPct(Number(e.target.value), false));
document.getElementById('lightRange').addEventListener('change', (e) => setLightPct(Number(e.target.value), true));
document.getElementById('lightDecBtn').addEventListener('click', () => setLightPct(Number(document.getElementById('lightRange').value) - 5, true));
document.getElementById('lightIncBtn').addEventListener('click', () => setLightPct(Number(document.getElementById('lightRange').value) + 5, true));
document.getElementById('lightSlotBtns').addEventListener('click', async (e) => {
  const b = e.target.closest('button[data-slot]');
  if (b) renderSettingsLight(await api('/api/settings', { lightSlot: Number(b.dataset.slot) }));
});
for (const id of ['preset1Sel', 'preset2Sel', 'preset3Sel']) {
  document.getElementById(id).addEventListener('change', savePresetsFromUi);
}

document.getElementById('clearQueueBtn').addEventListener('click', async () => {
  if (confirm('Clear active queue? (Barcodes remain in your Library)')) {
    await api('/api/queue/clear', {});
    await loadState();
  }
});

document.getElementById('openWifiBtn').addEventListener('click', async () => {
  document.getElementById('wifiScanList').innerHTML = '';
  wifiDlg.showModal();
  try {
    const st = await api('/api/wifi/status');
    document.getElementById('wifiStatusText').textContent =
      st.mode === 'sta'
        ? `Connected to "${st.ssid}" (${st.ip} / http://${st.mdns}) | MAC: ${st.mac}`
        : `Offline AP "${st.apSsid}" (${st.ip}) | MAC: ${st.mac} | Saved: ${st.savedSsid || 'None'}`;
    if (st.savedSsid) document.getElementById('wifiSsid').value = st.savedSsid;
  } catch (e) {
    document.getElementById('wifiStatusText').textContent = 'Could not load Wi-Fi status.';
  }
});
document.getElementById('cancelWifiBtn').addEventListener('click', () => wifiDlg.close());
document.getElementById('togglePassBtn').addEventListener('click', (e) => {
  const p = document.getElementById('wifiPass');
  const show = p.type === 'password';
  p.type = show ? 'text' : 'password';
  e.currentTarget.setAttribute('aria-pressed', String(show));
  e.currentTarget.textContent = show ? 'Hide' : 'Show';
});
document.getElementById('scanWifiBtn').addEventListener('click', async () => {
  const listEl = document.getElementById('wifiScanList');
  listEl.innerHTML = '<span class="hint">Scanning...</span>';
  try {
    const nets = await api('/api/wifi/scan');
    listEl.innerHTML = nets.length
      ? nets.map(n => `<button type="button" class="chip" data-ssid="${esc(n.ssid)}">${esc(n.ssid)} (${n.rssi}dBm)</button>`).join('')
      : '<span class="hint">No networks found.</span>';
  } catch (e) {
    listEl.innerHTML = '<span class="hint">Scan failed.</span>';
  }
});
document.getElementById('wifiScanList').addEventListener('click', (e) => {
  const btn = e.target.closest('button[data-ssid]');
  if (btn) { document.getElementById('wifiSsid').value = btn.dataset.ssid; document.getElementById('wifiPass').focus(); }
});
document.getElementById('wifiForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const ssid = document.getElementById('wifiSsid').value.trim();
  if (!ssid) return;
  await api('/api/wifi/config', { ssid, pass: document.getElementById('wifiPass').value, clear: false });
  wifiDlg.close();
  alert('Connecting PaperCode to "' + ssid + '". Check the PaperCode screen for the new LAN URL.');
});
document.getElementById('forgetWifiBtn').addEventListener('click', async () => {
  await api('/api/wifi/config', { clear: true });
  wifiDlg.close();
  alert('Saved Wi-Fi cleared. Switching back to Offline AP.');
});

document.getElementById('saveExitBtn').addEventListener('click', async () => {
  if (confirm('Save and exit Wi-Fi mode to save battery?')) {
    await fetch('/api/save', { method: 'POST' });
    alert('Wi-Fi turning off.');
  }
});
document.getElementById('rebootBtn').addEventListener('click', async () => {
  if (confirm('Reboot device to M5Launcher?')) await fetch('/api/restart', { method: 'POST' });
});
document.getElementById('exportBtn').addEventListener('click', () => { window.location.href = '/api/export'; });
document.getElementById('importBtn').addEventListener('click', () => document.getElementById('importFile').click());
document.getElementById('importFile').addEventListener('change', (ev) => {
  const file = ev.target.files[0];
  if (!file) return;
  const r = new FileReader();
  r.onload = async (e) => {
    const res = await fetch('/api/import', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: e.target.result });
    if (res.ok) loadState(); else alert('Import failed');
  };
  r.readAsText(file);
});

async function startCameraScan(appendQueue) {
  openAddModal(appendQueue);
  const video = document.getElementById('scanner-video');
  const prompt = document.getElementById('cameraPrompt');
  if ('BarcodeDetector' in window) {
    try {
      videoStream = await navigator.mediaDevices.getUserMedia({ video: { facingMode: 'environment' } });
      video.srcObject = videoStream;
      video.style.display = 'block';
      prompt.hidden = false;
      await video.play();
      const detector = new BarcodeDetector();
      const timer = setInterval(async () => {
        if (!videoStream) { clearInterval(timer); return; }
        try {
          const hits = await detector.detect(video);
          if (hits.length) {
            document.getElementById('itemCode').value = hits[0].rawValue;
            if (!document.getElementById('itemTitle').value) document.getElementById('itemTitle').value = 'Scanned Card';
            stopCamera();
            clearInterval(timer);
          }
        } catch (err) {}
      }, 300);
    } catch (err) {}
  } else {
    alert('Camera BarcodeDetector requires HTTPS (or use the BLE Companion Web App on HTTPS).');
  }
}
document.getElementById('scanCardBtn').addEventListener('click', () => startCameraScan(true));
document.getElementById('libScanBtn').addEventListener('click', () => startCameraScan(false));
function stopCamera() {
  if (videoStream) { videoStream.getTracks().forEach(t => t.stop()); videoStream = null; }
  document.getElementById('scanner-video').style.display = 'none';
  document.getElementById('cameraPrompt').hidden = true;
}

window.addEventListener('load', loadState);
</script>
</body>
</html>
)rawliteral";
