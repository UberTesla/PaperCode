function isTypingInInput(target) {
    if (!target) return false;
    const tag = target.tagName;
    return tag === "INPUT" || tag === "TEXTAREA" || target.isContentEditable;
}

function canvasPointFromEvent(canvas, cfg, ev) {
    const rect = canvas.getBoundingClientRect();
    const x = Math.round(((ev.clientX - rect.left) / rect.width) * cfg.displayWidth);
    const y = Math.round(((ev.clientY - rect.top) / rect.height) * cfg.displayHeight);
    return {
        x: Math.max(0, Math.min(cfg.displayWidth - 1, x)),
        y: Math.max(0, Math.min(cfg.displayHeight - 1, y))
    };
}

export function bindEmulatorControls({ cfg, canvas, getApi, updateTelemetry, appendLog, clearStorage }) {
    const battSlider = document.getElementById("batt-slider");
    const battVal = document.getElementById("batt-val");
    const battCharging = document.getElementById("batt-charging");
    const serialForm = document.getElementById("serial-form");
    const serialInput = document.getElementById("serial-input");
    const serialPresets = document.getElementById("serial-presets");

    const pulseS3 = (holdMs) => {
        const api = getApi();
        if (!api) return;
        if (api.getSleepState() === 1) { api.wake(); updateTelemetry(); return; }
        if (api.getSleepState() !== 0) return;
        api.setS3(1);
        setTimeout(() => api.setS3(0), holdMs);
    };

    const pulseS3Double = () => {
        const api = getApi();
        if (!api || api.getSleepState() !== 0) return;
        api.setS3(1);
        setTimeout(() => {
            api.setS3(0);
            setTimeout(() => {
                api.setS3(1);
                setTimeout(() => api.setS3(0), cfg.buttonTapMs);
            }, cfg.s3DoubleClickGapMs);
        }, cfg.buttonTapMs);
    };

    const pulseBootWake = () => {
        const api = getApi();
        if (!api) return;
        if (api.getSleepState() !== 0) { api.wake(); updateTelemetry(); return; }
        api.setBoot(1);
        setTimeout(() => api.setBoot(0), cfg.buttonTapMs);
    };

    const sendSerial = (raw) => {
        const api = getApi();
        const line = raw.trim();
        if (!line || !api) return;
        appendLog("TX>", line);
        api.serialRx(line);
    };

    const s3Hold = document.getElementById("btn-s3-hold");
    const releaseS3 = () => { const api = getApi(); if (api) api.setS3(0); };
    s3Hold.addEventListener("pointerdown", () => {
        const api = getApi();
        if (!api) return;
        if (api.getSleepState() === 1) { api.wake(); updateTelemetry(); return; }
        api.setS3(1);
    });
    s3Hold.addEventListener("pointerup", releaseS3);
    s3Hold.addEventListener("pointercancel", releaseS3);
    s3Hold.addEventListener("pointerleave", releaseS3);

    document.getElementById("btn-s3-click").addEventListener("click", () => pulseS3(cfg.buttonTapMs));
    document.getElementById("btn-s3-double").addEventListener("click", pulseS3Double);
    document.getElementById("btn-s3-long").addEventListener("click", () => pulseS3(cfg.s3LongPressMs));
    document.getElementById("btn-boot").addEventListener("click", pulseBootWake);
    document.getElementById("btn-reset").addEventListener("click", () => {
        const api = getApi();
        if (!api) return;
        api.reset();
        updateTelemetry();
        appendLog("SYS>", "Emulator reset.");
    });
    document.getElementById("btn-clear-storage").addEventListener("click", clearStorage);

    const syncBattery = () => {
        const pct = Number(battSlider.value);
        battVal.textContent = `${pct}%`;
        const api = getApi();
        if (api) api.setBattery(pct, battCharging.checked ? 1 : 0);
    };
    battSlider.addEventListener("input", syncBattery);
    battCharging.addEventListener("change", syncBattery);

    canvas.addEventListener("pointerdown", (ev) => {
        const api = getApi();
        if (!api) return;
        const pt = canvasPointFromEvent(canvas, cfg, ev);
        api.touch(pt.x, pt.y, 1);
    });
    const touchUp = () => { const api = getApi(); if (api) api.touch(0, 0, 0); };
    canvas.addEventListener("pointerup", touchUp);
    canvas.addEventListener("pointercancel", touchUp);

    serialForm.addEventListener("submit", (ev) => {
        ev.preventDefault();
        sendSerial(serialInput.value);
        serialInput.value = "";
    });
    for (const preset of cfg.serialPresets) {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.className = "btn";
        btn.textContent = preset.label;
        btn.addEventListener("click", () => sendSerial(preset.cmd));
        serialPresets.appendChild(btn);
    }

    window.addEventListener("keydown", (ev) => {
        if (ev.repeat || isTypingInInput(ev.target)) return;
        if (cfg.shortcuts.s3Click.includes(ev.key)) { ev.preventDefault(); pulseS3(cfg.buttonTapMs); }
        else if (cfg.shortcuts.s3Double.includes(ev.key)) { ev.preventDefault(); pulseS3Double(); }
        else if (cfg.shortcuts.s3Long.includes(ev.key)) { ev.preventDefault(); pulseS3(cfg.s3LongPressMs); }
        else if (cfg.shortcuts.bootWake.includes(ev.key)) { ev.preventDefault(); pulseBootWake(); }
    });
}
