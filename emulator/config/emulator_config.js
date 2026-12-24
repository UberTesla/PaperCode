export const EMULATOR_CONFIG = Object.freeze({
    version: "0.1.0",
    displayWidth: 960,
    displayHeight: 540,
    palette: Object.freeze({
        paperWhite: Object.freeze([242, 241, 235]),
        inkBlack: Object.freeze([22, 22, 22]),
        frontlightWarmTint: "rgba(255, 244, 214, "
    }),
    frontlightMaxAlpha: 0.28,
    tickIntervalMs: 16,
    buttonTapMs: 70,
    s3DoubleClickGapMs: 150,
    s3LongPressMs: 2100,
    defaultBatteryPct: 85,
    storageKey: "papercode_emu_v0_1_0",
    maxSerialLogLines: 120,
    wasmBasePath: "./build/",
    wasmJsFile: "./build/papercode_emu.js",
    refreshLabels: Object.freeze({
        0: "NONE",
        1: "FULL",
        2: "PARTIAL"
    }),
    sleepLabels: Object.freeze({
        0: "AWAKE",
        1: "LIGHT SLEEP",
        2: "DEEP SLEEP",
        3: "REBOOTED"
    }),
    shortcuts: Object.freeze({
        s3Click: [" ", "ArrowRight"],
        s3Double: ["d", "D"],
        s3Long: ["l", "L"],
        bootWake: ["b", "B", "w", "W"]
    }),
    serialPresets: Object.freeze([
        Object.freeze({ label: "State", cmd: 'PC:{"cmd":"state"}' }),
        Object.freeze({ label: "Queue", cmd: 'PC:{"cmd":"queue"}' }),
        Object.freeze({
            label: "Add Sample",
            cmd: 'PC:{"cmd":"add","title":"Emu Test","code":"EMU-12345","type":"code128"}'
        }),
        Object.freeze({ label: "Next", cmd: 'PC:{"cmd":"select","index":1}' })
    ]),
    serverHost: "127.0.0.1",
    serverPort: 4173
});
