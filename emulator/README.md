# PaperCode Web Emulator (`v0.1.0`)

Browser-based `960×540` 1-bit monochrome display and input emulator that compiles PaperCode's real C++ firmware (`src/main.cpp`, UI controllers, display renderers, barcode engine, and command parser) to WebAssembly via Emscripten.

## Prerequisites
- **Emscripten SDK (`em++` / `emcc`)** activated on `PATH`
- **Node.js** (zero npm dependencies required for the local static server)
- **PlatformIO library dependencies** installed under `./.pio/libdeps/T5-ePaper-S3-Pro/` (`ArduinoJson`, `QRCode`, `FastEPD`)

## Build (from repo root)

**PowerShell:**
```powershell
./emulator/build.ps1
```

**Bash / macOS / Linux:**
```bash
chmod +x ./emulator/build.sh
./emulator/build.sh
```

Output is written to `./emulator/build/papercode_emu.js` and `./emulator/build/papercode_emu.wasm` (gitignored).

## Run Locally
```powershell
node ./emulator/serve.mjs
```
Then open `http://127.0.0.1:4173` in your browser.

## Controls & Shortcuts
- **Touchscreen (GT911):** Click/tap directly on the `960×540` canvas.
- **S3 Button:** On-screen `S3 Hold`, `S3 1× Click`, `S3 2× Sync`, `S3 Long (2s)`.
  - Keyboard: `Space` / `ArrowRight` (1×), `D` (2×), `L` (2s hold).
- **BOOT / Wake:** On-screen button or `B` / `W`.
- **Battery & Power:** Slider (`0–100%`) and `USB Charging` toggle.
- **USB Serial Mock:** Send `PC:{...}` JSON lines (e.g. `PC:{"cmd":"state"}`) and inspect TX/RX responses.
- **Persistence:** Queue, library, playlists, and settings persist in browser `localStorage` under `papercode_emu_v0_1_0`.

## Display Notes
- Renders strictly in 1-bit monochrome (`paperWhite` / `inkBlack`) with `image-rendering: pixelated` and zero transitions or animations.
- Tracks **FULL** vs **PARTIAL** refresh mode, total counts, and last dirty rectangle coordinates in the header bar.
- Frontlight percentage is previewed via a non-animated warm overlay without altering the 1-bit framebuffer.

## GitHub Pages Deployment
- [pages.yml](../.github/workflows/pages.yml) builds the WASM emulator in CI and publishes both `docs/` (at `/PaperCode/`) and the emulator (at `/PaperCode/emulator/`) on pushes to `main` or manual dispatch.
- One-time repository setup: **Settings → Pages → Build and deployment → Source: GitHub Actions**.
- Once deployed, access the emulator at `https://ubertesla.github.io/PaperCode/emulator/`.
