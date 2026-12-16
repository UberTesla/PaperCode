# PaperCode AIdeas

Substantive hardware and format enhancements outside current prompt scope:

- **[2026-12-15] [LoRa / SX1262]:** Add peer-to-peer barcode and playlist beaming between PaperCode devices using the on-board SX1262 (`PIN_LORA_CS`, `PIN_PCA_LORA_EN`). *Value:* Enables zero-infrastructure offline barcode sharing without Wi-Fi or a companion phone.
- **[2026-12-15] [RTC / PCF8563]:** Read and sync the on-board PCF8563 real-time clock (`ADDR_PCF8563`) to stamp backup exports and optionally display date/time in the status bar. *Value:* Prevents backup filename/version ambiguity across multiple SD exports and enables time-aware displays.
- **[2026-12-15] [Barcode Engine]:** Extend `src/core/barcode_engine.cpp` with Code 128C numeric compression, EAN-13/UPC-A, and Code 39 renderers. *Value:* Shrinks long numeric membership cards for easier scanning and supports retail/legacy scanner formats natively.
