# ESP32-Pet — Agent Instructions

## Build & run

```bash
# Build (auto-fetches managed_components on first run)
idf.py build

# Flash (override port: `make flash PORT=COM5`)
idf.py -p COM5 flash

# Monitor
idf.py -p COM5 monitor --print-filter '*:I' --disable-auto-color

# Menuconfig → project settings under "Pet Project Configuration"
idf.py menuconfig

# Convenience
make build flash monitor
```

Windows PS1 wrappers (`build.ps1`, `flash.ps1`) source the Espressif PowerShell profile from `$env:IDF_TOOLS_PATH`; pass `-Port COM5` to `flash.ps1`.

## Project structure

```
CMakeLists.txt          # cmake_minimum_required 3.16, project(esp32-pet)
sdkconfig.defaults      # esp32s3, 16MB flash, 8MB oct PSRAM, NimBLE, LVGL 16bpp
partitions.csv          # factory 3MB + SPIFFS 12MB
main/
  main.cpp              # app_main init order: NVS → I2C → PCA9557 → LCD → Touch
                        #   → QMI8658 → LVGL → pet_ui → BootKey → ScreenPower → AIUsage
  bsp/                  # Singleton BSP drivers: bsp::I2C, bsp::PCA9557, bsp::LCD, etc.
  lvgl/                 # LVGL port (lvgl_app::init)
  app/                  # Business logic in namespace pet
    pet_state.cpp       # State machine (fullness/happy/energy/health, level, coins)
    pet_save.cpp        # NVS auto-save (5s throttle)
    pet_pages.cpp       # Multi-page tab manager (Status/Games/Shop/Settings/AIUsage)
    pet_ui.cpp          # Main UI + pet_task (FreeRTOS, periodic decay + render)
    screen_power.cpp    # Auto-off timer, wake by BOOT key or IMU shake
    ble_pet.cpp         # NimBLE GATT service 0x1234, notify 0x1235, write 0x1236
    wifi_manager.cpp    # Wi-Fi scan/connect/auto-reconnect
    pet_ai_usage.cpp    # 5-min poll of Kimi + MiniMax usage APIs
```

## Key dependencies (idf_component.yml)

- `lvgl/lvgl ~9.4.0` — 16bpp, RGB565A8 (CONFIG_LV_DRAW_SW_SUPPORT_RGB565A8=y)
- `espressif/esp_lvgl_port ~2.6.0`
- `espressif/cjson ~1.7.18` — Kimi/MiniMax JSON parsing
- IDF `>=6.0`, target `esp32s3`

## Config quirks

| Setting | Why |
|---------|-----|
| `CONFIG_LV_COLOR_16_SWAP=n` | ST7789 expects little-endian per-pixel RGB565 |
| `CONFIG_LV_DRAW_SW_SUPPORT_RGB565A8=y` | Sprite compositing on 16bpp display |
| `CONFIG_BT_NIMBLE_ENABLED=y` | BLE via NimBLE (not Bluedroid) |
| `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y` | Required for HTTPS AI usage API calls |
| `CONFIG_SPIRAM_MODE_OCT=y` | 8MB octal PSRAM |

API keys (Wi-Fi SSID/password, Kimi, MiniMax) are set via `idf.py menuconfig` → Pet Project Configuration, or passed as env vars: `CONFIG_PET_WIFI_SSID="..." idf.py build`.

## Critical init order (`main.cpp`)

1. `nvs_flash_init()` — must come first
2. `bsp::I2C` → `PCA9557` → `LCD` — hardware bring-up
3. `bsp::Touch` → `QMI8658` — sensors
4. `lvgl_app::init()` — LVGL + touch registration
5. `pet::start_ui()` — creates pet_task FreeRTOS task
6. **`bsp::BootKey` must init before `pet::ScreenPower`** — BootKey ISR queue feeds ScreenPower worker
7. `pet::ai_usage::start()` — no-op if API keys are empty

## LVGL threading

All LVGL API calls outside `lvgl_init.cpp` must be wrapped in:
```cpp
lvgl_port_lock(0);
// ... lvgl calls ...
lvgl_port_unlock();
```

## Compile flags (main/CMakeLists.txt)

`-Wno-missing-field-initializers -Wno-deprecated-enum-enum-conversion`

## Code style

- `.clang-format` in repo root (LLVM-derived, 4-space indent, 120 cols, Allman braces)
- Run `clang-format -i main/**/*.cpp main/**/*.h` to format
- Namespaces: `bsp`, `lvgl_app`, `pet`
- Singleton BSP drivers via `bsp::Foo::instance().init()`

## Tests

No test framework is set up. No `test/` directory.

## Chinese font generation & usage

The project uses a compiled-in Chinese font (`main/app/ui_font.cpp`) for all Chinese UI text.

### Adding/updating Chinese characters

1. Collect all Chinese characters used in the codebase:
   ```python
   python -c "
   import glob, os
   chars = set()
   for ext in ['*.cpp', '*.h']:
       for f in glob.glob('main/**/' + ext, recursive=True):
           try:
               with open(f, 'rb') as fh:
                   data = fh.read()
               i = 0
               while i < len(data):
                   if data[i] >= 0xE0 and data[i] <= 0xEF and i+2 < len(data):
                       if data[i+1] >= 0x80 and data[i+1] <= 0xBF and data[i+2] >= 0x80 and data[i+2] <= 0xBF:
                           try:
                               c = data[i:i+3].decode('utf-8')
                               if '\u4e00' <= c <= '\u9fff': chars.add(c)
                           except: pass
                   i += 1
           except: pass
   with open('/tmp/all_chars.txt','w',encoding='utf-8') as f: f.write(''.join(sorted(chars)))
   print(len(chars), 'chars')
   "
   ```

2. Download the font (思源宋体/Noto Serif CJK SC from Adobe):
   ```bash
   python -c "
   import urllib.request
   url = 'https://github.com/adobe-fonts/source-han-serif/raw/release/OTF/SimplifiedChinese/SourceHanSerifSC-Bold.otf'
   data = urllib.request.urlopen(url).read()
   open('/tmp/font.otf', 'wb').write(data)
   "
   ```

3. Regenerate the LVGL font with `lv_font_conv`:
   ```bash
   npx lv_font_conv \
     --font /path/to/SourceHanSerifSC-Bold.otf \
     --size 16 \
     --bpp 4 \
     --no-compress \
     --format lvgl \
     --output main/app/ui_font.cpp \
     --lv-font-name ui_font \
     --range 0x20-0x7E \
     $(python -c "
   chars = open('/tmp/all_chars.txt').read().strip()
   codepoints = sorted(set(ord(c) for c in chars))
   # Build --range args...
   for cp in codepoints: print(f'--range 0x{cp:04X}')
   ")
   ```

4. Patch the generated file:
   ```bash
   # Fix include path
   sed -i 's|#include "lvgl/lvgl.h"|#include "lvgl.h"|' main/app/ui_font.cpp
   # Fix C++ linkage (file is .cpp, needs extern for const)
   sed -i 's|^const lv_font_t ui_font =|extern const lv_font_t ui_font =|' main/app/ui_font.cpp
   ```

5. Apply `&ui_font` to labels in the UI code (`pet_ui.cpp`, `pet_pages.cpp`):
   ```cpp
   lv_obj_set_style_text_font(label, &ui_font, 0);
   ```

6. Ensure `extern lv_font_t ui_font;` is declared in any file that uses it.

### Font format constraints
- Must use `--no-compress` (bitmap_format=0 PLAIN, compatible with Montserrat fonts)
- Must compile as C (`.c`) or use `extern const` in C++ (`.cpp`)
- LVGL 9 font loader can load from LittleFS via `lv_binfont_create()` but requires FS_STDIO

## Debugging

Monitor with `--print-filter '*:I'` filters info logs. Key log tags:

| Tag | Purpose |
|-----|---------|
| `pet_ui` | UI build, font loading, streak |
| `storage` | LittleFS mount status, disk usage |
| `wifi_manager` | Wi-Fi scan/connect/disconnect |
| `pet_save` | NVS snapshot save/load |
| `ai_usage` | Kimi/MiniMax API polling |

To check if the Chinese font loaded:
```
python idf.py -p COM5 monitor --print-filter '*:I' --disable-auto-color | Select-String "CN font|pet_ui:|storage:"
```

If font shows as squares (口), check:
1. `storage: Mounted` log confirms LittleFS is mounted
2. Character is in the font (regenerate with updated char list)
3. Font file is compiled with `--no-compress`
4. File is `.c` or uses `extern const` in `.cpp`
