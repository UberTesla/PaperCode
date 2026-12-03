#pragma once

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>PaperCode — Queue Manager</title>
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
}
* { box-sizing: border-box; margin: 0; padding: 0; font-family: system-ui, -apple-system, sans-serif; }
body { background: var(--bg); color: var(--text); padding-bottom: 92px; }
header { background: var(--surface); border-bottom: 1px solid var(--border); padding: 14px 16px; position: sticky; top: 0; z-index: 50; display: flex; justify-content: space-between; align-items: center; gap: 8px; }
.logo-title { font-size: 1.05rem; font-weight: 700; color: var(--heading); }
.hdr-right { display: flex; align-items: center; gap: 8px; }
.status-pill { font-size: 0.75rem; padding: 5px 10px; border-radius: 12px; background: rgba(88,166,255,0.15); color: var(--accent); border: 1px solid rgba(88,166,255,0.3); }
.container { max-width: 640px; margin: 0 auto; padding: 16px; }
.toolbar { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 18px; }
button { cursor: pointer; border: none; border-radius: 8px; font-weight: 600; font-size: 0.95rem; min-height: 48px; padding: 10px 14px; display: inline-flex; align-items: center; justify-content: center; gap: 6px; color: var(--heading); background: var(--card); border: 1px solid var(--border); }
button:focus-visible, input:focus-visible, select:focus-visible { outline: 3px solid var(--accent); outline-offset: 2px; }
.btn-primary { background: var(--primary); border-color: transparent; color: #fff; }
.btn-accent { background: #1f6feb; border-color: transparent; color: #fff; }
.btn-danger { background: var(--danger); border-color: transparent; color: #fff; }
.btn-sm { min-height: 40px; padding: 6px 10px; font-size: 0.82rem; }
.section-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
.section-title { font-size: 0.85rem; text-transform: uppercase; letter-spacing: 0.05em; color: #8b949e; }
.card-list { display: flex; flex-direction: column; gap: 12px; }
.item-card { background: var(--surface); border: 1px solid var(--border); border-radius: 12px; padding: 14px; }
.item-card.active { border-color: var(--accent); box-shadow: 0 0 12px rgba(88,166,255,0.2); }
.card-top { display: flex; justify-content: space-between; align-items: flex-start; gap: 8px; margin-bottom: 8px; }
.card-title { font-size: 1.05rem; font-weight: 600; color: var(--heading); }
.badge { font-size: 0.7rem; font-weight: 700; text-transform: uppercase; padding: 2px 8px; border-radius: 6px; border: 1px solid var(--border); color: #8b949e; }
.badge-code128 { color: #ff7b72; border-color: rgba(255,123,114,0.35); }
.badge-qr { color: #79c0ff; border-color: rgba(121,192,255,0.35); }
.card-code { font-family: monospace; font-size: 0.92rem; background: var(--bg); padding: 8px 10px; border-radius: 6px; border: 1px solid var(--card); margin-bottom: 6px; word-break: break-all; color: #79c0ff; }
.card-notes { font-size: 0.82rem; color: #8b949e; margin-bottom: 10px; }
.card-actions { display: flex; justify-content: space-between; align-items: center; border-top: 1px solid var(--border); padding-top: 10px; gap: 8px; }
.action-group { display: flex; gap: 6px; }
.bottom-bar { position: fixed; bottom: 0; left: 0; right: 0; background: var(--surface); border-top: 1px solid var(--border); padding: 12px 16px; display: flex; gap: 10px; max-width: 640px; margin: 0 auto; z-index: 50; }
.bottom-bar button { flex: 1; }
dialog { margin: auto; background: var(--surface); color: var(--text); border: 1px solid var(--border); border-radius: 14px; width: min(94vw, 480px); max-height: 90vh; overflow-y: auto; padding: 20px; }
dialog:modal { overscroll-behavior: contain; }
dialog::backdrop { background: rgba(0,0,0,0.75); backdrop-filter: blur(3px); overflow: hidden; overscroll-behavior: contain; }
.dlg-title { font-size: 1.2rem; font-weight: 700; color: var(--heading); margin-bottom: 14px; }
.field { display: flex; flex-direction: column; gap: 0.3rem; margin-block-end: 1rem; }
label { font-size: 0.85rem; font-weight: 600; color: #8b949e; }
input, select { width: 100%; background: var(--card); border: 1px solid var(--border); border-radius: 8px; color: #fff; padding: 0.7rem; font: inherit; font-size: max(1rem, 1em); min-height: 48px; }
.pass-row { display: flex; gap: 8px; }
.pass-row input { flex: 1; }
.dlg-footer { display: flex; justify-content: flex-end; gap: 10px; margin-top: 16px; flex-wrap: wrap; }
.scan-list { display: flex; flex-wrap: wrap; gap: 6px; margin-bottom: 12px; }
.chip { min-height: 36px; padding: 4px 10px; font-size: 0.8rem; border-radius: 16px; }
.hint { font-size: 0.82rem; color: #8b949e; margin-bottom: 10px; line-height: 1.4; }
#scanner-video { width: 100%; border-radius: 8px; background: #000; display: none; margin-bottom: 10px; }
</style>
</head>
<body>

<header>
  <div class="logo-title">PaperCode</div>
  <div class="hdr-right">
    <button type="button" class="btn-sm" id="openWifiBtn">Wi-Fi</button>
    <div class="status-pill" id="deviceStatus" role="status" aria-live="polite">Connecting...</div>
  </div>
</header>

<div class="container">
  <div class="toolbar">
    <button type="button" class="btn-primary" id="openAddBtn">+ Add Barcode</button>
    <button type="button" id="scanCardBtn">Scan Card</button>
  </div>

  <div class="section-header">
    <span class="section-title">Barcode Queue (<span id="queueCount">0</span>)</span>
    <div class="action-group">
      <button type="button" class="btn-sm" id="exportBtn">Backup JSON</button>
      <button type="button" class="btn-sm" id="importBtn">Import</button>
      <input type="file" id="importFile" hidden accept=".json">
    </div>
  </div>

  <div id="queueList" class="card-list"></div>
</div>

<div class="bottom-bar">
  <button type="button" class="btn-accent" id="saveExitBtn">Save &amp; Exit</button>
  <button type="button" id="rebootBtn" style="max-width:110px;">M5Boot</button>
</div>

<dialog id="itemDialog" closedby="any" aria-labelledby="itemDlgTitle">
  <h1 id="itemDlgTitle" class="dlg-title">Add New Barcode</h1>
  <video id="scanner-video" playsinline></video>
  <div id="cameraPrompt" class="hint" hidden>Point phone camera at barcode to auto-fill...</div>
  <form id="itemForm">
    <div class="field">
      <label for="itemTitle">Title / Label</label>
      <input type="text" id="itemTitle" name="title" placeholder="e.g. Costco Membership" enterkeyhint="next" autofocus>
    </div>
    <div class="field">
      <label for="itemCode">Barcode Value / Payload *</label>
      <input type="text" id="itemCode" name="code" required autocorrect="off" autocapitalize="none" spellcheck="false" enterkeyhint="next" placeholder="e.g. 111894235889 or URL">
    </div>
    <div class="field">
      <label for="itemType">Format</label>
      <select id="itemType" name="type">
        <option value="auto">Auto-detect (1D numbers, 2D URLs)</option>
        <option value="code128">1D Barcode (Code 128)</option>
        <option value="qr">2D Barcode (QR Code)</option>
      </select>
    </div>
    <div class="field">
      <label for="itemNotes">Notes / Subtext (Optional)</label>
      <input type="text" id="itemNotes" name="notes" enterkeyhint="done" placeholder="e.g. Primary card #1">
    </div>
    <div class="dlg-footer">
      <button type="button" id="cancelItemBtn">Cancel</button>
      <button type="submit" class="btn-primary" id="saveItemBtn">Save to Queue</button>
    </div>
  </form>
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
      <input type="text" id="wifiSsid" name="ssid" required autocorrect="off" autocapitalize="none" spellcheck="false" enterkeyhint="next" autofocus>
    </div>
    <div class="field">
      <label for="wifiPass">Password</label>
      <div class="pass-row">
        <input type="password" id="wifiPass" name="pass" autocomplete="current-password" enterkeyhint="done">
        <button type="button" id="togglePassBtn" aria-pressed="false" aria-label="Show password">Show</button>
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
let queueData = [];
let activeIndex = 0;
let editIndex = -1;
let videoStream = null;

const itemDlg = document.getElementById('itemDialog');
const wifiDlg = document.getElementById('wifiDialog');

if (!('closedBy' in HTMLDialogElement.prototype)) {
  for (const dlg of document.querySelectorAll('dialog[closedby="any"]')) {
    let downOutside = false;
    const isOut = (e) => {
      const r = dlg.getBoundingClientRect();
      return e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom;
    };
    dlg.addEventListener('pointerdown', (e) => { downOutside = isOut(e); });
    dlg.addEventListener('pointerup', (e) => { if (downOutside && isOut(e)) dlg.close(); });
  }
}

itemDlg.addEventListener('close', () => { stopCamera(); itemDlg.returnValue = ''; });
wifiDlg.addEventListener('close', () => { wifiDlg.returnValue = ''; });

function esc(t) {
  return t ? String(t).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;') : '';
}

async function loadQueue() {
  try {
    const res = await fetch('/api/queue');
    const data = await res.json();
    queueData = data.items || [];
    activeIndex = data.activeIndex || 0;
    const modeTag = data.wifiMode === 'sta' ? 'LAN' : 'AP';
    document.getElementById('deviceStatus').textContent = `${modeTag} | ${data.storage === 'SD' ? 'SD' : 'Flash'} | ${data.battery || ''}`;
    document.getElementById('queueCount').textContent = queueData.length;
    renderQueue();
  } catch (e) {
    document.getElementById('deviceStatus').textContent = 'Offline';
  }
}

function renderQueue() {
  const box = document.getElementById('queueList');
  if (!queueData.length) {
    box.innerHTML = '<div class="hint" style="text-align:center;padding:36px 10px;">No barcodes in queue.</div>';
    return;
  }
  box.innerHTML = queueData.map((item, idx) => {
    const active = idx === activeIndex;
    const label = item.type === 'code128' ? '1D Code 128' : (item.type === 'qr' ? '2D QR' : 'Auto');
    const cls = item.type === 'code128' ? 'badge-code128' : (item.type === 'qr' ? 'badge-qr' : '');
    return `<div class="item-card ${active ? 'active' : ''}">
      <div class="card-top"><div class="card-title">${esc(item.title || 'Untitled')}</div><span class="badge ${cls}">${label}</span></div>
      <div class="card-code">${esc(item.code)}</div>
      ${item.notes ? `<div class="card-notes">${esc(item.notes)}</div>` : ''}
      <div class="card-actions">
        <div class="action-group">
          <button type="button" class="btn-sm ${active ? 'btn-primary' : ''}" data-act="select" data-idx="${idx}">${active ? 'On Screen' : 'Show on PaperCode'}</button>
          <button type="button" class="btn-sm" data-act="edit" data-idx="${idx}">Edit</button>
        </div>
        <div class="action-group">
          <button type="button" class="btn-sm" data-act="up" data-idx="${idx}" ${idx === 0 ? 'disabled' : ''}>▲</button>
          <button type="button" class="btn-sm" data-act="down" data-idx="${idx}" ${idx === queueData.length - 1 ? 'disabled' : ''}>▼</button>
          <button type="button" class="btn-sm btn-danger" data-act="del" data-idx="${idx}">✕</button>
        </div>
      </div>
    </div>`;
  }).join('');
}

document.getElementById('queueList').addEventListener('click', async (e) => {
  const btn = e.target.closest('button[data-act]');
  if (!btn) return;
  const idx = Number(btn.dataset.idx);
  const act = btn.dataset.act;
  if (act === 'select') {
    await fetch('/api/select?index=' + idx, { method: 'POST' });
    activeIndex = idx;
    renderQueue();
  } else if (act === 'edit') {
    editIndex = idx;
    const item = queueData[idx];
    document.getElementById('itemDlgTitle').textContent = 'Edit Barcode';
    document.getElementById('itemTitle').value = item.title || '';
    document.getElementById('itemCode').value = item.code || '';
    document.getElementById('itemType').value = item.type || 'auto';
    document.getElementById('itemNotes').value = item.notes || '';
    itemDlg.showModal();
  } else if (act === 'up') {
    await fetch(`/api/reorder?from=${idx}&to=${idx - 1}`, { method: 'POST' });
    loadQueue();
  } else if (act === 'down') {
    await fetch(`/api/reorder?from=${idx}&to=${idx + 1}`, { method: 'POST' });
    loadQueue();
  } else if (act === 'del' && confirm('Delete this barcode?')) {
    await fetch('/api/delete?index=' + idx, { method: 'POST' });
    loadQueue();
  }
});

function openAddModal() {
  editIndex = -1;
  document.getElementById('itemDlgTitle').textContent = 'Add New Barcode';
  document.getElementById('itemForm').reset();
  itemDlg.showModal();
}

document.getElementById('openAddBtn').addEventListener('click', openAddModal);
document.getElementById('cancelItemBtn').addEventListener('click', () => itemDlg.close());

document.getElementById('itemForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const codeEl = document.getElementById('itemCode');
  if (!codeEl.value.trim()) { codeEl.focus(); return; }
  const btn = document.getElementById('saveItemBtn');
  btn.disabled = true;
  try {
    const res = await fetch('/api/add', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        title: document.getElementById('itemTitle').value.trim(),
        code: codeEl.value.trim(),
        type: document.getElementById('itemType').value,
        notes: document.getElementById('itemNotes').value.trim(),
        index: editIndex
      })
    });
    if (res.ok) { itemDlg.close(); loadQueue(); }
    else alert('Error saving item');
  } finally {
    btn.disabled = false;
  }
});

document.getElementById('openWifiBtn').addEventListener('click', async () => {
  document.getElementById('wifiScanList').innerHTML = '';
  wifiDlg.showModal();
  try {
    const res = await fetch('/api/wifi/status');
    const st = await res.json();
    document.getElementById('wifiStatusText').textContent =
      st.mode === 'sta'
        ? `Connected to "${st.ssid}" (${st.ip} / http://${st.mdns})`
        : `Offline AP (${st.ip}). Saved Wi-Fi: ${st.savedSsid || 'None'}`;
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
    const res = await fetch('/api/wifi/scan');
    const nets = await res.json();
    listEl.innerHTML = nets.length
      ? nets.map(n => `<button type="button" class="chip" data-ssid="${esc(n.ssid)}">${esc(n.ssid)} (${n.rssi}dBm)</button>`).join('')
      : '<span class="hint">No networks found.</span>';
  } catch (e) {
    listEl.innerHTML = '<span class="hint">Scan failed.</span>';
  }
});

document.getElementById('wifiScanList').addEventListener('click', (e) => {
  const btn = e.target.closest('button[data-ssid]');
  if (btn) {
    document.getElementById('wifiSsid').value = btn.dataset.ssid;
    document.getElementById('wifiPass').focus();
  }
});

document.getElementById('wifiForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const ssid = document.getElementById('wifiSsid').value.trim();
  if (!ssid) return;
  await fetch('/api/wifi/config', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ ssid, pass: document.getElementById('wifiPass').value, clear: false })
  });
  wifiDlg.close();
  alert('Connecting PaperCode to "' + ssid + '". Check the PaperCode screen for the new LAN URL (or SoftAP fallback if unreachable).');
});

document.getElementById('forgetWifiBtn').addEventListener('click', async () => {
  await fetch('/api/wifi/config', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ clear: true })
  });
  wifiDlg.close();
  alert('Saved Wi-Fi cleared. PaperCode is switching back to offline SoftAP mode.');
});

document.getElementById('saveExitBtn').addEventListener('click', async () => {
  if (confirm('Save queue and exit Wi-Fi mode to save battery?')) {
    await fetch('/api/save', { method: 'POST' });
    alert('Wi-Fi turning off.');
  }
});

document.getElementById('rebootBtn').addEventListener('click', async () => {
  if (confirm('Reboot device to M5Launcher?')) {
    await fetch('/api/restart', { method: 'POST' });
  }
});

document.getElementById('exportBtn').addEventListener('click', () => { window.location.href = '/api/export'; });
document.getElementById('importBtn').addEventListener('click', () => document.getElementById('importFile').click());
document.getElementById('importFile').addEventListener('change', (ev) => {
  const file = ev.target.files[0];
  if (!file) return;
  const r = new FileReader();
  r.onload = async (e) => {
    const res = await fetch('/api/import', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: e.target.result });
    if (res.ok) loadQueue(); else alert('Import failed');
  };
  r.readAsText(file);
});

document.getElementById('scanCardBtn').addEventListener('click', async () => {
  openAddModal();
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
});

function stopCamera() {
  if (videoStream) {
    videoStream.getTracks().forEach(t => t.stop());
    videoStream = null;
  }
  document.getElementById('scanner-video').style.display = 'none';
  document.getElementById('cameraPrompt').hidden = true;
}

window.addEventListener('load', loadQueue);
</script>
</body>
</html>
)rawliteral";
