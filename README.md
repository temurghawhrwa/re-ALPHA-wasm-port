# re-ALPHA in the browser

Half-Life Alpha 0.52 engine (enginegl) and game module (hl.dll), built with
Emscripten. The page does not ship any game files. The user chooses their own
`valve/` folder once, and it is kept in IndexedDB at `/valve`.

## Build

    emcmake cmake -S . -B build-wasm
    cmake --build build-wasm -j1

Output: `build-wasm/enginegl.html`, `build-wasm/enginegl.js`, `build-wasm/enginegl.wasm`.

Options:
- `-DRA_DEBUG=ON`  runtime assertions and debug info (for diagnosing traps)
- `-DGAME_DATA=/path/to/valve-parent`  bakes a local copy into the page.
  Developer use only. Do not publish a build made this way.

## Run

Serve the output folder over HTTP (not `file://`), for example:

    python3 -m http.server 8080 --directory build-wasm

Open `http://127.0.0.1:8080/enginegl.html`, choose the `valve` folder, then start.
Add `?autostart` to skip the start button once files are stored.

## Credits & License

- **Upstream Engine & Game Recompilation:** Based on [reBlackShadow/re-ALPHA](https://github.com/reBlackShadow/re-ALPHA) by **reBlackShadow** (decompilation of *Half-Life* Alpha 0.52's `enginegl.exe`, `hl.dll`, and tools).
- **Base Engine:** Built on id Software's open-source Quake / GLQuake engine.
- **License:** Distributed under the **GNU General Public License v2.0** (see `LICENSE`). No copyrighted Valve game assets are included in this repository.


## Layout

- `CMakeLists.txt`, `wasm/sources.cmake`  build (sources generated from the
  original `.vcxproj` files)
- `wasm/compat/`  Win32/MSVC name shims used by the unmodified engine code
- `wasm/platform/`  replacements for the Win32 files:
  - `sys_emscripten.c`  entry point, frame loop, timing, file I/O
  - `sdl_video.c`  SDL2/WebGL window, keyboard, mouse
  - `snd_web.c`  sound output (Web Audio / SDL audio)
  - `net_wasm.c`, `net_ipx_stubs.c`  networking disabled (single player only)
  - `cd_null.c`  CD audio disabled
  - `dl_static.c`, `dl_names.inc`  `LoadLibrary`/`GetProcAddress` for the linked game module
  - `win32_shim.c`  a few Windows API calls with neutral results
- `wasm/shell.html`  page shell: data picker, IndexedDB storage, start button

## Tests

`wasm/tests/` has two Puppeteer scripts (run with `puppeteer-core` and a
Chromium build, e.g. `@sparticuz/chromium`):
- `startup-check.mjs`  page loads and shows the setup screen
- `storage-check.mjs`  uploads a folder, reloads, confirms persistence, starts the engine

## Known limits

- Tested with a real Half-Life Alpha 0.52 install: runs well in hardware-accelerated
  browsers, though frames are very slow in headless Chromium with software GL.
- No LAN or Internet multiplayer. Single player and loopback work.
- The GL path uses Emscripten's legacy GL emulation. Expect rendering bugs.
- Large game folders are held in memory while copying. Browsers vary in
  how much they allow.
- Files are copied from a folder pick only. Zip input is not supported yet.
