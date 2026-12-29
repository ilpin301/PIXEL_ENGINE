# Changelog

All notable changes to Pixel Game Engine are listed here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Status words come from the STATUS.md feature tracker: "host only" = built and tested on the development PC, nothing run on a board; "board-checked" = the user confirmed it on the STM32F429I-DISCO; "compile-only" = it builds, nothing ran; "incomplete" and "out of scope" as in the tracker. This file states no performance numbers; measured numbers with their conditions are in `docs/benchmarks/`.

## [Unreleased]

### Fixed
- Save damage after a reset that lost the last sector write (F429 USB stick): a returned `.tmp` / `.bak` entry sharing the good save's cluster chain is now detached before the FatFs backend truncates or removes it (host tests on the FatFs fake).
- F429 USB disk: `CTRL_SYNC` rewrites sector 1 unchanged to push the previous write to the medium, and a stuck read/write now fails after 10 s for the whole transfer instead of 10 s per sector. A failed read/write (timeout, or a SCSI error the ST library reports as success) now returns an error and stops the USB host, so the next mount re-enumerates the stick. Compile-only.

### Added
- `tileRowSpans` and `TileLayer::row_span`: `tilemapRotated` of a transparent tileset can skip the empty ends of each row. Run on the STM32F429I-DISCO with the OREBELT bench; board-checked.
- `Canvas::rowSpan(y, x, n)`: clipped pointer to a row span for direct row output (one clip per row instead of one per pixel() call). Host only.
- `SaveOptions{bool verify = true}` as the last parameter of `Storage::saveAtomic` and `saveGame`: `verify = false` skips only the read-back of the `.tmp` file, the write-pass length/CRC check stays. Host only.
- UTF-8 text: `Canvas::text` and `textWidth` decode UTF-8; an invalid byte draws one `?`. ASCII output is unchanged.
- `kFont5x7` covers German `Ä Ö Ü ä ö ü ß`, Cyrillic `А..я`, `Ё`, `ё` (73 glyphs) through the new `FontRange` table. Host only.
- `pge::FontRange` and the `Font::ranges` / `nranges` fields.
- `tools/pge_assets.py font` converts a PNG glyph grid into a font blob and C header; `assetFont()` loads the blob zero-copy with validation.

### Changed
- `Canvas::fillRect` / `clear` fill with 32-bit stores. Run on the STM32F429I-DISCO with the OREBELT bench; board-checked.
- F429 landscape flush (`PGE_F429_ROT` 0): the panel column copy uses 32-bit stores. Run on the STM32F429I-DISCO with the OREBELT bench; board-checked.
- F429 vsync uses a third frame buffer (FB0..FB2, `0x26000` apart): `frame_end` no longer waits for the swap it queues. Run on the STM32F429I-DISCO with the OREBELT bench; board-checked.
- `tilemapRotated` is faster for a layer with tiles in plain order. Run on the STM32F429I-DISCO with the OREBELT bench; board-checked.
- `tilemapRotated` skips the band rows outside the screen box of the turned layer, clips each row with 32-bit division (64-bit only for a canvas wider than 16383 px, or for rows whose layer x or y at screen column 0, measured from the layer origin, is below -16384 px or at least 16384 px, so a layer longer than that can take it too) and has a tighter pixel loop (constant shifts for square 8 x 8 and 16 x 16 tiles in plain order); the output is unchanged. Run on the STM32F429I-DISCO with the OREBELT bench; board-checked. Measured numbers: `docs/benchmarks/raw/f429-s9.10-orebelt.txt`.
- F429 memory: the debug log defaults to 8192 B (was 32768, override with `PGE_DBG_LOG_BYTES`) and lives in `.bss`; the display init no longer links the BSP `Font24` table (`BSP_LCD_*` drawing is unusable); new CMake cache variable `PGE_USER_CONFIG_DIR`. Not run on a board.
- PGE can be added to a game's own CMake project with `add_subdirectory`: engine CMake files no longer use `CMAKE_SOURCE_DIR`, `PGE_BUILD_EXAMPLES` (new) and `PGE_BUILD_TESTS` default to `OFF` in that case, `pge_f429_firmware()` moved to `cmake/pge_f429_firmware.cmake`, `pge_core` passes C++17 on to its users. Example: `examples/subproject`; see `docs/user/install.md` section 7. Host and F429 builds; nothing new run on a board.

## [0.1.1] - 2026-11-17

Documentation release; no engine behaviour change. `pge_version()` returns "0.1.1".

### Added
- User help in English, German and Russian: `docs/help/en.md` (main), `docs/help/de.md`, `docs/help/ru.md`, with 4 SVG diagrams and 9 host screenshots in `docs/help/img/`.
- Step-by-step tutorial "Coin Catcher": five host targets `pge_tutorial_step1` .. `pge_tutorial_step5` in `examples/tutorial/` (host only; checked with scripted `--auto` runs, not played by keyboard).

### Fixed
- `docs/user/api-core.md` version table showed 0.0.1.

## [0.1.0] - 2026-11-17

First feature-complete preview. Version constants in `core/include/pge/version.h`, `pge_version()` returns "0.1.0".

### Core engine
- Lifecycle, fixed-timestep loop with catch-up and overrun counters, compile-time profiles SMALL / MEDIUM / LARGE (`config.h`), init and frame arenas, fixed pools, error codes, `PGE_CHECK`. Host and F429 (bench programs and examples ran on the board).
- Statistics (tick, band, flush time, pool high-water marks). Host and F429 bench runs.

### Rendering
- Band renderer with RGB565 band buffers, clipping, pixels, lines, rectangles, circles, 5x7 bitmap text, palettes. Host and F429, board-checked.
- Sprites and sprite sheets, flip, 90-degree rotation, transparency, frame animation helper. Host and F429.
- Integer output scale 1x / 2x / 3x. Implemented; the engine path with scale above 1 was only compile-checked, and its cost on the F429 is not measured.
- Tilemaps, multiple layers, camera with world clamp, parallax. Host and F429, board-checked.
- STM32F429I-DISCO display: landscape 320x240 with CPU transpose, vsync back buffer, DMA2D flush option. F429, board-checked.
- Band-skip, windowed flush and tile lighting: planned, not done. Free sprite rotation and free camera zoom: out of scope.

### World
- Chunk-based world store with LRU chunk cache, sorted change log, lazy loading, world bounds. Host only.
- Procedural terrain generator (caves, ores, walls) and interactive-tile activation hook. Host only; board timing was not measured for generation.
- Tile properties are flags only (solid, one-way, hazard, climb, activatable, breakable, transparent).

### Entities and physics
- Tile-sweep collision (TileGrid on host and F429 bench; World overload host only), entity pool with gravity and sweep, overlap queries, health and damage events, particles. Entities, health and particles: host only.
- Enemies and basic AI: planned as example-game code only; the sandbox slimes are example code.

### Storage
- Storage HAL and host file backend, two-slot atomic save with CRC-32 and a `.bak` fallback, run-length change records, settings file, resource manager and asset blob checks. Host only.
- FatFs and LittleFS HAL backends (`drivers/`), tested against own fakes on the host; the LittleFS backend was also run against real littlefs in a scratch directory (not part of the repository). No SD, USB MSC or flash block-device driver exists: incomplete.

### Audio
- Mixer with PCM8 / PCM16 effects, pattern music, SPSC command queue, host null and SDL backends. Host tested; real SDL playback was heard by the user.
- F429 SAI1 (I2S) backend: compile-only, no board run. PWM and DAC audio: incomplete, not scheduled.

### UI and debug
- Stateless UI widgets (label, bar, icon grid, list menu, menu navigation) and a debug overlay. Host only.

### Tools
- `tools/pge_assets.py` (PNG to indexed sprite sheet with RGB565 palette, CSV and Tiled JSON tilemaps, self-test) and `tools/memreport.py` (linker map memory report). Host tools; the map report was checked on an F429 build. Tested on generated samples only, not on a real Tiled export.
- The AssetId table generator is not written.

### Platforms
- Host (SDL2 window or headless null backends, keyboard and mouse input): tested.
- STM32F429I-DISCO (180 MHz, LTDC, SDRAM, buttons, KY-023 stick, STMPE811 touch): display, input and touch board-checked; benchmarks measured on the board (see `docs/benchmarks/`).
- Input: GPIO buttons, joystick, touch, unified input API: host and F429, board-checked. USB HID: out of scope.

### Tier B skeletons (untested)
- Shared stub HAL plus `cmake/tier_b.cmake` for rp2040, rp2350, stm32h7 and stm32f4_generic: core and stub compile with arm-none-eabi-g++, not linked, never run, profiles assumed. esp32: not built (no Xtensa toolchain).

### Examples
- Host: `proto`, `gfxdemo`, `scroller`, `platformer`, `audiodemo`, `sandbox`, `empty`. F429 firmware targets for scene, benchmarks, input, scroller, platformer, audio (compile-only backend) and sandbox. Platformer and scroller were played on the board; sandbox ran as a board bench, with no save medium (SAVE and LOAD show NO STORAGE).
- `examples/sandbox` uses only public `pge/*.h` headers (checked by the CTest target `sandbox_includes`).

### Documentation and build
- README, user docs in `docs/user/` (install, hardware, modules, examples, benchmarks, porting, API reference), architecture and research notes, `STATUS.md`.
- Host unit tests with CTest, no test-framework dependency.
- `THIRD_PARTY_NOTICES.md` added. MIT licence.
- Packaging: PlatformIO native env (verified), VS Code tasks (untested), STM32CubeIDE import notes (untested), third-party notices; see `docs/user/wrappers.md`.

### Known limits
- No save medium on the F429: no diskio or block device, so saving works on the host only.
- F429 SAI audio is compile-only; nothing was wired or heard on a board.
- ESP32-S3 is deferred (session S4.5, user decision 2026-11-15); `platform/esp32s3` is a placeholder. The claim that the core needs no change for a second board is not proven.
- ESP-IDF is not installed on the development machine.
- Tier B skeletons are untested and unlinked; no vendor SDK for them is installed.
- USB HID input is out of scope for v1.
- Most features are host only (see the tracker in `STATUS.md`); world size is limited by 16.16 positions to about 2,047 tiles per axis at 16 px.
- The F429 build needs your own STM32CubeF4 checkout (`PGE_CUBE_DIR`); see `THIRD_PARTY_NOTICES.md` before redistributing firmware.

## [0.0.1]

Prior prototype state (internal, before the 0.1.0 preparation); not a supported release.
