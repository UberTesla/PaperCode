import { EMULATOR_CONFIG as CFG } from "./config/emulator_config.js";
import { bindEmulatorControls } from "./emulator_controls.js";

const canvas = document.getElementById("epd-canvas");
const ctx = canvas.getContext("2d", { alpha: false });
const imageData = ctx.createImageData(CFG.displayWidth, CFG.displayHeight);
const statusMsg = document.getElementById("status-msg");
const refreshBadge = document.getElementById("refresh-badge");
const refreshCounts = document.getElementById("refresh-counts");
const dirtyRectEl = document.getElementById("dirty-rect");
const lightBadge = document.getElementById("light-badge");
const powerBadge = document.getElementById("power-badge");
const frontlightOverlay = document.getElementById("frontlight-overlay");
const serialLog = document.getElementById("serial-log");

let emu = null;
let api = null;
let lastSeq = 0;
let lastSleepState = -1;
let lastLightPct = -1;
let lastStorageJson = "";
let dirtyPtr = 0;
const logLines = [];

function appendLog(prefix, line) {
    logLines.push(`${prefix} ${line}`);
    if (logLines.length > CFG.maxSerialLogLines) logLines.shift();
    serialLog.textContent = logLines.join("\n");
    serialLog.scrollTop = serialLog.scrollHeight;
}

function blitFramebuffer() {
    const fbPtr = api.getFramebuffer();
    const fb = emu.HEAPU8.subarray(fbPtr, fbPtr + CFG.displayWidth * CFG.displayHeight);
    const px = imageData.data;
    const [wR, wG, wB] = CFG.palette.paperWhite;
    const [bR, bG, bB] = CFG.palette.inkBlack;

    for (let i = 0; i < fb.length; i++) {
        const o = i * 4;
        if (fb[i] === 0) {
            px[o] = bR; px[o + 1] = bG; px[o + 2] = bB; px[o + 3] = 255;
        } else {
            px[o] = wR; px[o + 1] = wG; px[o + 2] = wB; px[o + 3] = 255;
        }
    }
    ctx.putImageData(imageData, 0, 0);
}

function persistStorageIfChanged() {
    try {
        const json = api.getStorageJson();
        if (json && json !== lastStorageJson) {
            lastStorageJson = json;
            localStorage.setItem(CFG.storageKey, json);
        }
    } catch {
        // Ignore storage quota or private-mode errors.
    }
}

function updateTelemetry() {
    const seq = api.getRefreshSeq();
    if (seq !== lastSeq) {
        lastSeq = seq;
        blitFramebuffer();
        const kind = api.getLastRefreshKind();
        const label = CFG.refreshLabels[kind] || "NONE";
        refreshBadge.textContent = `REFRESH: ${label}`;
        refreshBadge.className = `badge ${kind === 1 ? "full" : kind === 2 ? "partial" : "muted"}`;
        refreshCounts.textContent = `Full: ${api.getFullCount()} · Partial: ${api.getPartialCount()}`;
        api.getDirtyRect(dirtyPtr);
        const rect = emu.HEAP32.subarray(dirtyPtr >> 2, (dirtyPtr >> 2) + 4);
        dirtyRectEl.textContent = `Dirty: ${rect[0]},${rect[1]} ${rect[2]}×${rect[3]}`;
        persistStorageIfChanged();
    }

    const lightPct = api.getFrontlightPct();
    if (lightPct !== lastLightPct) {
        lastLightPct = lightPct;
        lightBadge.textContent = `Light: ${lightPct}%`;
        const alpha = (lightPct / 100) * CFG.frontlightMaxAlpha;
        frontlightOverlay.style.background = `${CFG.palette.frontlightWarmTint}${alpha.toFixed(3)})`;
    }

    const sleepState = api.getSleepState();
    if (sleepState !== lastSleepState) {
        lastSleepState = sleepState;
        powerBadge.textContent = CFG.sleepLabels[sleepState] || "UNKNOWN";
        powerBadge.className = sleepState === 0 ? "badge muted" : "badge full";
    }
}

function drainSerial() {
    while (true) {
        const line = api.serialPopTx();
        if (!line) break;
        appendLog("RX>", line);
    }
}

function clearStorage() {
    localStorage.removeItem(CFG.storageKey);
    lastStorageJson = "";
    appendLog("SYS>", "Saved browser state cleared. Reload page to re-seed defaults.");
}

async function main() {
    document.getElementById("version-badge").textContent = `v${CFG.version}`;
    bindEmulatorControls({
        cfg: CFG,
        canvas,
        getApi: () => api,
        updateTelemetry,
        appendLog,
        clearStorage
    });

    if (typeof window.PaperCodeEmu !== "function") {
        statusMsg.textContent = "Missing ./build/papercode_emu.js — run build script first.";
        return;
    }

    emu = await window.PaperCodeEmu({ locateFile: (path) => `${CFG.wasmBasePath}${path}` });
    api = {
        init: emu.cwrap("emu_init", null, []),
        reset: emu.cwrap("emu_reset", null, []),
        tick: emu.cwrap("emu_tick", null, ["number"]),
        touch: emu.cwrap("emu_touch", null, ["number", "number", "number"]),
        setS3: emu.cwrap("emu_set_s3", null, ["number"]),
        setBoot: emu.cwrap("emu_set_boot", null, ["number"]),
        wake: emu.cwrap("emu_wake", null, []),
        setBattery: emu.cwrap("emu_set_battery", null, ["number", "number"]),
        getFramebuffer: emu.cwrap("emu_get_framebuffer", "number", []),
        getRefreshSeq: emu.cwrap("emu_get_refresh_seq", "number", []),
        getLastRefreshKind: emu.cwrap("emu_get_last_refresh_kind", "number", []),
        getFullCount: emu.cwrap("emu_get_full_refresh_count", "number", []),
        getPartialCount: emu.cwrap("emu_get_partial_refresh_count", "number", []),
        getDirtyRect: emu.cwrap("emu_get_dirty_rect", null, ["number"]),
        getFrontlightPct: emu.cwrap("emu_get_frontlight_pct", "number", []),
        getSleepState: emu.cwrap("emu_get_sleep_state", "number", []),
        serialRx: emu.cwrap("emu_serial_rx", null, ["string"]),
        serialPopTx: emu.cwrap("emu_serial_pop_tx", "string", []),
        getStorageJson: emu.cwrap("emu_get_storage_json", "string", []),
        loadStorageJson: emu.cwrap("emu_load_storage_json", null, ["string"])
    };
    dirtyPtr = emu._malloc(16);

    const saved = localStorage.getItem(CFG.storageKey);
    if (saved) {
        lastStorageJson = saved;
        api.loadStorageJson(saved);
    }
    api.setBattery(CFG.defaultBatteryPct, 0);
    api.init();
    updateTelemetry();
    drainSerial();
    statusMsg.textContent = "Ready";

    setInterval(() => {
        api.tick(Math.floor(performance.now()));
        drainSerial();
        updateTelemetry();
    }, CFG.tickIntervalMs);
}

main().catch((err) => {
    statusMsg.textContent = `Init error: ${err.message}`;
    appendLog("ERR>", String(err));
});
