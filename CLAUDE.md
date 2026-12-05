# polyhedral

Polyhedral dice for Resolume Arena/Avenue, as two FFGL plugins from one core:
`SW Polyhedral` (`PY01`, source: dice on a table, or on nothing but their shadows) and
`SW Dice Over` (`PY02`, effect: the same over the clip, which can also be the
faces' texture). C++/GLSL, CMake MODULE → two universal `.bundle`s (macOS) +
Windows `.dll`s (built by CI, MSVC). MIT. Bundle ids `com.stoatworks.ffgl.polyhedral` and
`com.stoatworks.ffgl.polyhedral.over`.

Read `AGENTS.md` before touching the planner, the physics, the symmetry choice,
the label layout or the data texture's rows.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build` (never from `~/Projects`)
- One throw to rest: `./build/polytest --out /tmp/polyhedral.png`
- The effect on the harness's card: `./build/polytest --over --out /tmp/o.png`
- List parameters: `./build/polytest --list` (`--over` for the effect's)
- Set anything by name, text and file parameters too:
  `./build/polytest --set "Die=1" --set "Count=3" --set "Font Name=Georgia"`
- Press Roll on frame N: `--roll N` (repeatable; default frame 0). `--frames N`
  renders exactly N frames instead of one throw to rest.
- Film: `./build/polytest --film 300 --size 1280x720 --roll 10 --set "Table=1" | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - -c:v libx264 -pix_fmt yuv420p dice.mp4`
- A clip through the effect: `ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - | ./build/polytest --over --pipe --size WxH | ffmpeg …`
  A cue line is `frame  Parameter Name  value` (`#` starts a comment), in the same
  units as `--set`. Values interpolate linearly between a name's cues and hold
  before the first and after the last, so a step needs two cues a frame apart and
  a button press is three (0, 1, 0). Frame *n* is clocked at n / 60 s. An unknown
  name exits 2 before any frame; a partial frame at EOF ends the stream with exit
  0; a reader that hangs up ends `--pipe`/`--film` with exit 1 (SIGPIPE is
  ignored), never a silent 141.
- Debug a readback: `DITEST_DUMP=/tmp/d.png DITEST_DUMP_WANT=17 ./build/polytest --readback`
  writes the slot's pixels as red = ink seen, green = the wanted number, blue =
  the rival it disputes worst.

## Verify
- Everything: `tools/verify.sh` (~1.5 min: reserved words, shaders through
  glslc, fresh universal build, both bundles through lipo/plist/codesign/oxbow
  probe+selftest, every check, `--offline`, the `--pipe` format, "Repeat
  draws", the negative controls, the mutants, the sweep, "Arena presets", the
  bench)
- **The result**: `--outcome` (every value of every die, Fixed totals, Random),
  `--readback` (the number on top read out of the pixels, built-in face and
  Georgia), `--silhouette` (R and R·S cover the same pixels, two rasters),
  `--symmetry`, `--labels`, `--uniform`.
- **The throw**: `--rest`, `--duration`, `--physics`, `--determinism`,
  `--geometry` (volume and inertia against a Monte Carlo of the planes).
- **The plugin**: `--fonts`, `--defaults`, `--names`, `--data` (shader rows vs
  C++ rows, read back through the GPU), `--over-check`, `--state` (dirties the
  host's GL state, then checks InitGL, seven draws and DeInitGL hand it back and
  the pictures equal a clean run's, both plugins), `--resize`.
- **The host's habits (v0.1.1)**: `--alpha` (the source writes straight alpha,
  the Over premultiplied), `--worker` (one planner thread per instance, started
  by the first throw, joined by the destructor), `--clock` (each instant drawn
  three times on four host clocks: Resolume's ms, ms with late repeats, seconds,
  no SetTime; no repeat moves the throw), `--construct` (the first constructor
  pays for the font scan, later ones under 1 ms, the log folder made through a
  quoted path). **Run `--construct` in a process of its own**: it must time the
  process's first constructor.
- `--repeat N` (any mode): every instant drawn N times at one host time, as
  Resolume does. verify.sh's "Repeat draws" films 90 frames through a throw at
  160x90 once and with `--repeat 3`, both plugins, and `cmp`s them.
- **The checks can fail**: `--negative` (10 wrong models), `tools/mutate.sh`
  (two GLSL and four C++ one-character mutants).
- What CI runs: `--offline` (the checks that need no GL context, and their
  negative controls; says loudly that the pixel checks were not run) and
  `tools/glslc.sh`.
- No dead controls: `python3 tools/sweep.py` (43 parameters, both plugins).
- Cost: `--bench` (720p/1080p/4K for 1, 6 and 12 dice; the planner's ms).
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with
  `ARENA_PRESETS_KIT`; skipped loudly without the backend checkout).

## Arena presets
- Ten, all Arena-only (there is no Preset control). SW Polyhedral
  (`presets/arena/Sources/SW Polyhedral/`): Casino Red, Crystal, Brass, Nebula,
  Neon Wire. SW Dice Over (`presets/arena/Video Effects/SW Dice Over/`): Marble
  and Gold (the defaults), Clip Faces, Ghost Glass, Gold Coin, Neon Wire. One
  ledger, `PY01` (`arena_presets_embed(polyhedral_core … PY01)`); both bundles
  carry all ten.
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit
  both: the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`; values are the host's 0..1.
- `keep`: Die, Count, Roll Time, Result, Fixed Total, Seed, Auto Roll, Interval,
  Size, Camera Angle, Texture File, Font File, Font; on the effect also Mix and
  Opacity. Font Name (text) and the About block are never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. **List the kept controls in
  `keep` BEFORE harvesting**, or the schema records this machine's font list
  (Font's options): never commit a font list. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by
  the kit's `sync.sh`; edit the master. The constructor calls `installBundled`,
  which writes only inside Arena/Avenue, once per process, and never deletes:
  keep preset names stable once shipped.

## Notes
- **Units are metres, kilograms, seconds.** A real set's sizes: a 16 mm d6, a
  d20 20 mm across its faces. Every host parameter is 0..1 (Count, Fixed Total
  and Seed are real integers) and mapped in `Controls.cpp`.
- **A die is drawn at `R(t) · S`.** `R(t)` is the simulated rotation, `S` the
  symmetry that puts the wanted item on top. Anything that reads "the face on
  top" must use the RENDERED rotation (`Plan::RenderRotation`), never `R` alone.
- **The planner runs on one worker thread per instance** (`PlanWorker`,
  Dice.h), started by the first throw, never by the constructor; a roll starts
  on the frame its plan is ready. A new request replaces a queued one and
  cancels the one being planned (its plan is dropped by ticket); the render
  thread never waits; the destructor cancels and joins. Up to 0.1.0 it was
  `std::async`, a thread per throw. The harness plans on the render thread
  (`SetSynchronousForTest`).
- **The source writes straight alpha; the effect premultiplied.** Resolume
  reads a source's output straight: premultiplied, every soft die edge over
  Table None came out darker (v0.1.0). Opaque pixels are the same either way.
  `--alpha` checks both.
- **Repeat draws:** Resolume draws every instant 2+ times at one SetTime.
  `IsRepeatDraw` (Dice.cpp): a step under `kRepeatSeconds` (0.0005 s; exactly 0
  before the unit is voted; the wall step with no SetTime) moves nothing, for
  up to `kMaxRepeats` (8) in a row; more is a stopped clock. The unit vote is
  taken only between counted draws.
- **`HostGLState` (`GLState.h`)** wraps InitGL, every ProcessOpenGL and
  DeInitGL: the host's state saved on entry and restored on every return
  (viewport, clear colour, blend and its function, depth, scissor, cull,
  program point size, program, VAO, array buffer, pack/unpack buffers and row
  lengths, draw and read framebuffers, active unit, units 0-3), and blend,
  depth, scissor and cull off, unit 0 active, no pixel buffer, for the pass.
  `ffglex::Scoped*` reset to 0, not to what was bound. `--state` dirties it all.
- **The constructor**: the first in a process scans the installed fonts
  (11–12 ms, 307 families here), because a dropdown's entries can only be
  declared in the constructor: the scan cannot move to InitGL. Later ones take
  13-19 µs. Inside Arena/Avenue it also calls `installBundled` (the presets),
  whose logger opens the log itself. Never write that it touches no disk.
- **The data texture's rows are written twice**: `DataRow` in `Dice.h` and the
  `ROW_` constants in `Shaders.cpp`. `--data` checks they agree.
- **`noise1`–`noise4` are GLSL built-ins**: a user function called `noise3`
  is shadowed by the built-in (which returns vec3), and only Apple's driver
  said so. `verify.sh` greps for them with the reserved words.
- **The camera basis must be right-handed as a view** (right × up = toward the
  viewer). The other way round mirrors the picture, and only the numbers show it.
- **Arena addresses parameters by name**, lower case, spaces removed: names
  must be unique that way (`--names`) and must not contain `/` (it is the OSC
  separator), hence "Mark 6 and 9".
- Option parameters arrive as the element's value; `OptionIndex()` clamps.
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no
  host can instantiate the plugin.
- `polyhedral_core` is an OBJECT library: the registrations are file-scope
  constructors nothing references.
- Randomness is PCG integer hashing, never `fract(sin(...))`; draws are
  Lemire's unbiased multiply-shift.
- Public at `stoatworks-labs/polyhedral`, released v0.1.0 on 2026-10-04;
  v0.1.1 next (fonts by name, the Arena presets and the host fixes). A
  `v*` tag runs `release.yml` (both platforms, the Windows installer, the
  release); `workflow_dispatch` on a branch builds the same without publishing.
- `polytest --set` takes an option by name or index and refuses anything else;
  until v0.1.0 a name went through `strtof` and silently became 0. Either way it
  sets that element's value, as a host does: Font's are `FontValue`, not indices.

## Browser demo
- `demo/` is https://polyhedral-demo.stoatworks-labs.com (Worker
  `polyhedral-demo`, a ROUTE on a proxied AAAA 100:: record -- the zone's custom
  domains are full; deleting the record takes the page dark with a green
  deploy). `deploy.yml` redeploys it on a push to main; by hand:
  `cf-run npx wrangler deploy`.
- It runs the plugin's C++ (Dice.cpp and everything it calls, plus the FFGL
  SDK's plugin/param/shader classes) as `demo/polyhedral-core.wasm`, COMMITTED.
  **After changing anything under `source/`, run `demo/tools/build-wasm.sh`**
  (emscripten); verify.sh fails until you do (`demo/wasm/inputs.sha256`).
- `demo/shaders.js` is GENERATED: `python3 demo/tools/check_shaders.py --write`.
- The page's own parts: `demo/wasm/glue.cpp` (the host), `demo/wasm/gl_shim.cpp`
  (glShaderSource, PROGRAM_POINT_SIZE), `demo/wasm/arena_presets_stub.cpp` (in
  place of the preset installer; compiled and hashed by build-wasm.sh),
  `demo/plugin.js` (panel, units, files, the host framebuffer).
- **The plugin draws into a page framebuffer entered in emscripten's
  `GL.framebuffers`** (and its texture in `GL.textures`), so `HostGLState`'s
  glGet names it and its restore binds it back. Unregistered, the restore binds
  framebuffer 0 and the page goes blank. The page copies it to the canvas,
  premultiplying the source's straight output.
- `demo/vendor/` is the shared kit: never edit it, re-vendor with
  `stoatworks-backend/resolume-demo/sync.sh`.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena
  7.29, all ten presets listed and recalled exactly (`arena_presets.py check`)
  and drawn as stills (`shots`), never checked moving. On Windows, v0.1.0 was
  gated in Arena 7.27.1 on software rendering only (plugin-bench
  `arena/expect/polyhedral.json`); v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded and registered both plugins from the CI build and listed SW Polyhedral, then stopped answering its REST API under the dice's load on that software renderer (no crash was recorded; Arena stayed up), so the controls, pictures and presets of v0.1.1 are proven on macOS only. No
  OpenFX port, no Preset control (the presets are Arena-only).
- **Known, not fixed in v0.1.1**: Size or Camera Angle moved after a throw
  reframes the table while the thrown dice keep the old framing's walls until
  the next Roll (3 d20 at Size 0.3, then 0.95: none left in shot).
- `StoatworksAbout.h`, `ATTRIBUTIONS.md` and the issue forms are generated by
  stoatworks-backend's sync scripts: never edit them here.

## Diagnostics

`source/Diag.{h,cpp}` is a log file only, with no crash handler (this runs
inside Resolume). It records the GL vendor/renderer, a shader that failed to
compile, the font in use (and a named font that is not installed), a Texture
File that will not load, and every roll: results, throws (cocked, unsettled),
natural time, warp, planning ms, and inside Resolume the preset install. The
folder is made by mkdir(2), never a shell (a quote in `$HOME` broke `mkdir -p`
through `std::system`), and opened by InitGL, or earlier by the preset
installer's logger.

    ~/Library/Logs/polyhedral/polyhedral.YYYY-MM-DD.log
