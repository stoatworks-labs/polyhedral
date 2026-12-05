# AGENTS.md — polyhedral

The why. `CLAUDE.md` is the command reference; `README.md` is for people who
will use the plugin. This file is for whoever changes it next.

Public at github.com/stoatworks-labs/polyhedral, released at **v0.1.0** on
2026-10-04. **v0.1.1** adds fonts by name, Arena-native presets (five per plugin,
below) and the fixes under "Resolume's habits, found for v0.1.1" in the traps. On
macOS Resolume has only driven it through its REST API (the presets).
v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded and registered both plugins from the CI build and listed SW Polyhedral, then stopped answering its REST API under the dice's load on that software renderer (no crash was recorded; Arena stayed up), so the controls, pictures and presets of v0.1.1 are proven on macOS only.

## The idea

Allan asked (2026-10-04) for a plugin that rolls polyhedral dice: the usual
D&D set, a choice of font and face texture (or a wireframe), a roll duration,
and a result that is either predefined or random.

Two easy answers were both wrong. **Animate a canned tumble and swap in the
right number at the end**: the number visibly changes, or the tumble never
varies. **Simulate a throw and report whatever lands**: the result cannot be
chosen, and "random" is only as fair as the initial conditions.

What the plugin does instead rests on one fact: **every die in the set is
face-transitive.** Its rotation group acts transitively on the faces (on the
d4, on the vertices), so for any wanted face *t* and any face *l* the physics
happened to leave on top, there is a rotation `S` of the solid onto itself with
`S n_t = n_l`. Drawing the die as `R(t) · S` instead of `R(t)` changes nothing
about the solid's occupancy of space — same outline, same contacts, same
shadow, every frame — and puts face *t* where face *l* was. The physics is
honest and complete; the result is chosen afterwards and painted on.

`--silhouette` is the proof that this is not a trick of the numbers: R and R·S
render the same pixels (at most one differs, from a supersample on an edge
landing within a float rounding of it).

## Shape of the code

    Maths.h       V3, M3, quaternions, PCG hashing, Lemire's unbiased draw
    Geometry.*    the solids (built from vertices: hull, faces, edges, inertia,
                  rotation group), real-set numbering, label slots
    Physics.*     rigid bodies: vertex-plane and edge-edge contacts, sequential
                  impulses, split-impulse correction, energy guard, sleep
    Roll.*        the planner: draw results, throw, simulate, reject, snap,
                  choose S, the playback time map
    Typeface.*    font scan (downpour's), the digit SDF atlas, the built-in face
    Labels.*      laying a number out in a slot (shared with the harness)
    Picture.*     the Texture File through stb_image
    Shaders.*     one fragment pass: ray/polytope slabs, numbers, materials
    Dice.*        the plugin: parameters, clock (with the repeat guard), camera +
                  arena, uploads, draw; PlanWorker, the one planner thread
    GLState.h     HostGLState: the host's GL state saved on entry to InitGL,
                  ProcessOpenGL and DeInitGL and put back on every return
    Diag.*        the log; folder by mkdir(2), opened by InitGL (or the preset
                  installer's first line)
    ArenaPresets.*  the fleet kit's preset installer, vendored (never edit here)
    presets/      arena.json (hand-written), arena-schema.json (harvested),
                  arena/**.xml (built by the kit, compiled in, committed)
    tools/polytest  the harness

## Decisions

- **Name and ids** (Allan's, 2026-10-04): the project is **polyhedral**;
  the source is `SW Polyhedral` / `PY01`, the effect `SW Dice Over` / `PY02`,
  because "SW Polyhedral Over" is 18 characters and FFGL names stop at 16. The
  two names cover both searches in Resolume's browser ("polyhedral", "dice").
  Bundles are `Polyhedral.bundle` and `Polyhedral Over.bundle`. It was built as
  "dice" (`DI01`/`DI02`) and renamed before its first release. No fleet id
  collides (checked against every `CFFGLPluginInfo` in `~/Projects/resolume`).
  The C++ namespace stays `dice`: it names the domain, not the product.
- **A source and an effect.** The effect exists for two things the source
  cannot do: the dice over the clip in one layer, and **Texture: Clip**, the
  clip on every face. Its Texture list has one more element than the source's.
- **Real units.** A 16 mm d6 under real gravity. Size frames the die (the camera
  backs off), so the physics never changes with the framing.
- **Walls are the frame's edges** (the table footprint of the view, pulled in by
  a margin that allows for a die's height at the camera's tilt), restitution
  0.8: lively, so a throw uses the frame. Only a close-up too tight for even
  one die (3.5 circumradii) has its walls moved out, and then the whole throw is
  translated along the enlarged axes so the dice rest mid-frame.
- **Several dice widen the view.** With more than one body the camera backs off
  until the table in shot holds a square of ceil(sqrt(n)) of them with room to
  land. Before this, six pointy d4s at the default Size never settled flat in
  eight throws and fell back to the resting row (wider than the table), and
  three d20s at a moderate Size left one out of shot. Size is therefore a
  request for several dice; for one die it is exact.
- **Fonts**: downpour's scan and loader, a signed-distance atlas instead of a
  bitmap (a number is seen at every size and slant), a built-in stroked face
  as the default (the same everywhere). A family set in Font Name wins over the
  dropdown, in polytest and when a composition restores both (see below).
- **The Font dropdown's element values are `FontValue`, not positions** (after
  v0.1.0). Arena saves an option as its element VALUE, keeps its own copy of every
  parameter and never reads back the Font Name the plugin fills in after a pick;
  Resolume ignores `FF_EVENT_FLAG_VALUE` (afterglow's AGENTS.md, "Presets"), so
  raising one would change nothing. With positions as values, as in v0.1.0, a
  picked family reopened elsewhere as whatever sat at that position: Knockout,
  same design, saved `Font` = 55 and no Font Name (Arena 7.28.1, 2026-11-02).
  `FontValue` is Knockout's fix (its bb1e05b), ported: FNV-1a of the lowered
  family name folded to 24 bits so a float holds it exactly, 0 kept for
  Built-in, a taken value moving up one. Knockout's came back as the same family
  in Arena on a different font folder; this port is checked by `polytest --fonts`
  only. Saved compositions hold these values, so never change the arithmetic.
  Values below `kPositionValues` (65536) are positions from v0.1.0 compositions,
  read as v0.1.0 read them (clamped to the list) with an info line in the log; a
  name whose value lands there moves up by 65536, so the two never meet. Chosen
  2026-11-02 so an old composition opens as it always has, not as the built-in
  face; a small number can't be told from a hash otherwise.
- **No presets, no audio trigger, no total readout** in 0.1.0. All three are
  obvious next steps; none is needed for the request. v0.1.1 adds ten
  Arena-native presets in Resolume's own menu, but still no Preset control (see
  *Arena-native presets*).
- **`StoatworksAbout.h`, `ATTRIBUTIONS.md` and the issue forms are
  generated** by stoatworks-backend's `sync-about.py`, `sync-attributions.py`
  and `sync-issue-templates.py`; edit the masters there, never the copies.
  Registering added the User guide button, so the About block is four buttons
  (`PT_ABOUT_BUTTON_4`) and the effect's Mix sits one index later than it did
  before the first release (nothing had shipped).

## Meeting Roll Time, honestly

Real dice are quick. A 20 mm die thrown across a frame-sized table is still in
**0.3–0.7 s** however hard it is thrown: most of the energy goes in the first
impacts, and the motion is fast until nine tenths of the way (measured: the
last 5 cm/s is within 0.05 s of rest). Livelier walls, lower friction and less
rolling damping were all tried and move it by tenths. So:

- The planner throws, measures when the last die settled, and rescales the
  throw speed toward Roll Time (capped at 2 m/s: faster crosses the frame in
  under a tenth of a second), with a fresh sub-seed each try.
- Playback maps playback time onto simulated time so the last die stops at
  exactly Roll Time. Shorter than the throw: uniformly fast. Longer: slow
  motion, with a **gentle** ease (the end rate at least 65% of the start).
  **A hard ease was tried first and was wrong**: with the end at 15% of the
  start, the last tumbles froze and the dice sat still for a second before Roll
  Time. The throw has no long tail to stretch.
- The settle time is **quantised to a keyframe** (240 Hz). Between keys the
  last frames before Roll Time interpolated two copies of the final pose and
  `--duration`'s "still moving a frame before" failed; settling on a key fixed it.
- The default Roll Time is 1.2 s (about 0.5× slow motion).

## Rejected throws

A throw is thrown again (fresh sub-seed) if, at rest:

- a die is more than **1°** off flat (resting on another die or against a
  wall: a cocked die, rerolled as at a table), or not on the table;
- after snapping flat, two dice overlap by more than 0.1 mm (separating axes);
- anything is still moving after 14 s.

And, softly, for the first four tries (two with more than three dice): a die
resting within 1.5 reaches of a wall that is the frame's edge, i.e. cut by it.
In a close-up, dice that would not fit in shot. Eight tries; then the best;
then, if nothing settled at all, the resting layout (counted by `--outcome`
and `--rest` as "resting layouts" — zero in every run).

**The snap** turns a die flat about its bottom face's centre (not its centre
of mass: that slides the top sideways into a neighbour — measured 0.9 mm on a
d4), over its last 0.15 s, then slides it back inside any wall it crossed.

## The traps, in the order they cost time

**A left-handed camera mirrors everything, and a die hides it.** The first
basis had right × up = forward. Every die looked right — polyhedra are
symmetric — and every number read backwards. Only the digits gave it away. The
camera is now on the +z side looking at the origin, right = +x, up = right ×
forward, and screen order is what the arena's corners follow.

**`noise3` is a GLSL built-in.** So are `noise1`, `noise2` and `noise4` (they
return vectors). A user `float noise3( vec3 )` is shadowed, and Apple's
compiler says only "Incompatible types in initialization" at the line that
uses it — while **glslc accepted the shader**. The helper is `valueNoise`, and
verify.sh's reserved-word grep now looks for the noise built-ins and for
function declarations too.

**Vertices are not enough for die against die.** Two dice meet edge to edge
with neither's vertex inside the other; with vertex (and edge-midpoint) probes
only, d4s came to rest **0.9 mm** into each other. Edge-edge contacts (closest
points of each edge pair, each inside the other die, pushed apart along the
edges' common normal) fixed it; the insphere test remains as a backstop.

**A check that cannot run cannot fail.** The energy check first went through
the planner. Under its negative control (restitution 1.3, no guard) no throw
ever settled, the planner fell back to the resting layout, zero steps were
simulated, and "no solve added energy" passed. It now drives `physics::World`
directly and requires steps > 0 and contacts > 0.

**The readback's first targets were resting layouts.** At the largest Size the
arena was smaller than a die, every throw failed, and the plan fell back to
placing the dice at rest with the wanted face up — which passes a readback by
construction. The arena is now enlarged for close-ups, and `--readback`
requires a throw.

**Reading a serif number out of a picture.** A luminance threshold misses a
Georgia hairline (a pixel wide, mostly grey); pure coverage counts every
shaded paper pixel as faint ink. The readback takes ink as a ramp from 85% of
the face's own brightness (its 90th percentile) down to 25%, and judges the
wanted number against each rival only on pixels where the two disagree **by
more than a pixel**: "30" and "80" centre differently by a fraction of a pixel,
and their antialiased outline slivers otherwise outvote the stroke that
actually differs. One pixel is the tolerance because it is what antialiasing
touches.

**A side effect looked like a live control.** Line Width widened the
supersampled region on every texture, so the sweep found it live without the
Wireframe context. It now acts in Wireframe only; emptying the sweep's context
table proves it (it goes dead).

**A contact shadow with infinite reach.** The Over effect darkened the clip by
about 1% everywhere. The occlusion now ends at three circumradii, and
`--over-check` holds the clip bit-exact beyond five.

**downpour's font dedupe picks the wrong face.** Within a family the first path
won, and "Georgia Bold Italic.ttf" sorts before "Georgia.ttf" (a space is
lower than a full stop). Here the first face of a collection, then the
shortest file name, wins. downpour still has the bug.

**"Fits in shot" as a circle never fit.** The first close-up rule asked the
dice to rest within 0.45 of the frame's narrow side, which six d20s at the
default size never did, so every roll used all eight throws (34 ms, 90 ms for
twelve). The rule is now the visible rectangle, and several dice share the
frame like a tray instead of enlarging it.

**zsh does not split words.** `./polytest $ARGS` in the Bash tool passes one
argument; the harness then read argv[2] as NULL and crashed. Scripts that build
argument lists go in a bash file.

**An option's name read as 0.** `--set "Result=Fixed"` went through `strtof`,
which reads "Fixed" as 0 and says nothing: the render showed a Random die that
looked deliberate. `--set` now takes an option by name or index and refuses
anything else; cue sheets refuse any value that is not wholly a number.

**The Arena gate, against a die at rest** (`plugin-bench/arena/expect/polyhedral.json`).
The gate never presses an event, so Roll Time, Interval, Throw, Spin and Bounce
are `inert` there. Probing Auto Roll throws the dice, and after a throw the
resting preview no longer follows Result, Fixed Total or Seed, so the rows that
need a particular face showing also change Die, which lays the dice out again.
A file in Font File beats the Font list, so Font's precondition empties it. A
source's shadow over Table None falls on transparent, which Arena shows on black:
Shadow needs a table, and on the default dark green felt at the default Size
its change (0.17 levels at 320×180) is under the gate's first-pass bar. The
gate's second pass re-measures without the precondition (a gate bug), so
Shadow must clear the first pass: it holds a WHITE felt table, Size 1.0 and
Camera Angle 30° (2.5 levels offline; Arena's thumbnail reads about half what
polytest does, and Size and the camera alone came to 0.47 there).

**A d20 rests across its roll.** It tends to stop with its last edge
perpendicular to the way it was rolling, so throws from the same side of the
frame often rest the same way round, give or take the three symmetries that
carry one face onto another. That is physics, not a bug, but three natural 20s
that rest alike read as one throw replayed: the video's Fixed beat uses Seed 8.

### Resolume's habits, found for v0.1.1

Each was a real defect, and each has a check that fails on v0.1.0's code (the
figures in brackets are v0.1.0's).

**A source must write straight alpha.** Resolume reads a source's output as
straight alpha and an effect's as premultiplied. The fragment pass ended
premultiplied for both, so on SW Polyhedral every part-covered pixel at a die's
edge over Table None (and the wireframe's glow) was darkened by its coverage
twice: a dark fringe. **The source now writes `vec4( straight, acc.a )`; only the
effect premultiplies**, the dice over the premultiplied clip, as before. Opaque
pixels are unchanged. `--alpha` holds the source's 248 part-covered edge pixels
to the die's colour at any alpha (248 darkened, worst by 0.698) and every pixel
of the Over on a keyed clip premultiplied, the clip untouched away from the dice.
The demo page premultiplies the source's output on its way to the canvas.

**Repeat draws moved the throw.** Resolume draws each instant two or more times
(output, preview, thumbnails) at one SetTime. **The fleet's repeat guard is in
Dice's clock** (`IsRepeatDraw`): a draw whose host time moved by less than
`kRepeatSeconds` (0.0005 s; before the unit is voted, by exactly nothing) is the
last instant again and moves nothing, not the clock and not the readings the
next frame and the next vote are measured from, for up to `kMaxRepeats` (8) in a
row; past that the clock is stopped and every draw counts again. The unit vote
is taken only between counted draws. With no SetTime at all the plugin runs on
the wall clock, which moves between the draws of one instant, so there the
guard measures the wall step. `--clock` draws each instant three times on four
host clocks (Resolume's ms with the repeats 0.3 ms apart, ms with them late in
the frame, seconds, and none): 0 of 170 repeats move the throw in each (8 of 170
on the first and third; 170 of 170, with 120 extra pictures, on the second, whose
unit was never voted, and the fourth). The wall-to-host
switch was already right: the largest step is one frame. verify.sh's "Repeat
draws" films 90 frames through a throw once and three times an instant, both
plugins, and requires the same bytes.

**The host's GL state came back changed.** Up to 0.1.0 only ProcessOpenGL was
guarded, and not wholly: `ffglex::Scoped*` reset to 0 rather than to what was
bound, so building the quad in InitGL left the host's vertex array and array
buffer at 0, the shader binding left the program at 0, and the draw unbound units
0-3 by hand. **`HostGLState` (`GLState.h`, the fleet's) wraps InitGL, every
ProcessOpenGL and DeInitGL**: viewport, clear colour, blend (and its function),
depth, scissor, cull, program point size, program, vertex array, array buffer,
pack and unpack buffers and row lengths, the draw and read framebuffers, the
active unit and units 0-3, saved on entry and put back on every return, the
early failures included; and no blend, depth, scissor or cull, unit 0 active and
no pixel buffer for the pass. `--state` dirties all of it (and ten units, the
sixth active) and compares against a clean run: InitGL (vertex array, array
buffer, unit 5 wrong), seven draws (7 of 7 left the program, units 0-3 and 5
wrong; 6 of 6 pictures differed) and DeInitGL, both plugins, now nothing wrong
and 0 of 6 pictures different.

**A thread per throw.** The planner ran on `std::async`, one thread per Roll, and
a press while a throw was still being planned left the old one running to its
next cancellation poll beside the new one; thread creation, which can throw, sat
in the host's render call. **`PlanWorker` (Dice.h) is one thread per instance**,
started by the first roll planned off the render thread (never by the
constructor, and a thread that will not start falls back to planning on the
caller's), with one job slot: a new request replaces one still queued and
cancels the one being planned, whose plan is dropped by ticket. The render
thread never waits on it. The destructor cancels (polled every 128 steps) and
joins. `--worker`: constructors start 0 threads; five throws start 1 (5); eight
presses on eight frames start 1 (13), and the last press's throw lands; deleted
mid-plan with six d100 pairs, the destructor takes 1.3 ms, 1 started and 1 ended
(15).

**The log folder was a shell command.** Diag made it with `std::system("mkdir -p
'…'")` on macOS, forking a shell inside the host (3-8 ms), and a quote in `$HOME`
ended the command's quoting, so no folder and no log. It is now mkdir(2) one
component at a time, and InitGL opens the log. `--construct` makes a folder
through a path with quotes in it (not made).

**The font scan cannot move out of the constructor.** A dropdown's entries can
only be declared in the constructor (downpour's note), so the first constructor
in a process still scans the installed fonts' name tables: 11–12 ms for 307
families on this Mac (12.1 in the fix's run, 11.0 in the last verify.sh). Every
later constructor takes 13-19 µs. **Never write that the constructor touches no
disk**: it reads the fonts' name tables once per process, and inside Arena or
Avenue it calls `installBundled`, which writes the presets (once per process; a
ledger read once they are in place) and whose logger, `presetLog`, calls
`diag::init` itself so its line is not lost. Outside Resolume no constructor
makes a folder. `--construct` must time the process's FIRST `DicePlugin`, so it
runs in a process of its own (verify.sh runs it alone).

**The demo must register its framebuffer with emscripten.** `HostGLState` reads
the bound framebuffer back with glGet and binds it again on return. emscripten
answers glGet with the id in its own tables, so a framebuffer the page made with
WebGL calls and never entered there reads back as 0, the restore binds the
default framebuffer, and the page goes blank. `demo/plugin.js` creates the
host's framebuffer, enters it (and its texture) in `GL.framebuffers` and
`GL.textures`, renders the plugin into it, and copies it to the canvas.

**Tell the preset kit the kept controls before it harvests.** `arena_presets.py
harvest` records every control Arena lists, options and all. Font's options are
this machine's installed families, so harvested before `keep` named it, the
schema would carry a font list. Put every kept control in `presets/arena.json`'s
`keep` first; the schema then records them as `"type": "kept"` with no values.
Never commit a font list.

## Would this hold on another rasteriser, at another raster?

- `--geometry`, `--symmetry`, `--labels`, `--outcome`, `--uniform`, `--rest`,
  `--duration`, `--physics`, `--determinism`, `--defaults`, `--names`: CPU,
  double, no rasteriser. They hold on any IEEE-754 machine. **The trajectories
  are not promised identical across architectures or compilers** (clang may
  fuse multiply-adds on arm64 and not on x86_64; MSVC differs again), so the
  same seed may throw differently on a Windows rig. The RESULTS are identical
  everywhere: they come from the integer PRNG or from the Fixed Total, not
  from the physics.
- `--silhouette`: 320×180 and 640×360. Tolerance two pixels, derived: a
  supersample on an edge can flip when the plane set is rotated in a different
  order (float rounding); measured 0 or 1.
- `--readback`: 640×640 and 1280×1280 only. At 320×180 a d20's number is too
  few pixels to read a serif face; the check's tolerance (one pixel of outline)
  is raster-independent but its signal is not. The 75% agreement threshold is
  a choice; measured 81–92%.
- `--over-check`: 320×180 and 640×360, bit-exact by construction (alpha 0
  leaves the clip as sampled, nearest).
- `--data`: exact, any raster (it is a texel copy).
- `--state`, `--resize` (640×360 → 320×180), `--fonts`: raster-independent.
  `--state` (from v0.1.1) compares the state item by item, which is API, and the
  pictures drawn over a dirtied host against a clean run's at 320×180, exactly.
- `--alpha` (v0.1.1): the source's edge pixels are judged against the die's own
  colour at any alpha, the Over's against "no channel above its alpha" and the
  clip far from the dice, unchanged; a ratio and an identity, not a raster's.
- `--worker`, `--clock`, `--construct` (v0.1.1): CPU and thread counts; `--clock`
  compares the plan's poses and the pictures drawn per instant, so repeats are
  judged by equality, not tolerance. `--construct` bounds every constructor
  after the first at 1 ms; the first, which is the font scan, only at 250 ms,
  because its cost is the machine's font folder.
- verify.sh "Repeat draws" (v0.1.1): a 160×90 film, `cmp` byte for byte. The
  guard is on host time, not pixels, so the raster does not matter.

## Mutation testing

`tools/mutate.sh`, six one-character mutants, each caught by the named check:

| mutant | caught by |
| --- | --- |
| GLSL slab test: entering plane `den < 0.0` → `>` | `--readback` (fits fall to 0.18) |
| GLSL number offset `q + r3.zw` → `-` | `--readback` (every printing wrong) |
| C++ symmetry search `g a - b` → `+` | `--outcome` (the opposite face shows) |
| C++ restitution target sign `-e vn` → `+` | `--physics` (rebound 0) |
| C++ random draw `1 + Below()` → `0 +` | `--outcome` (its Random section: **added because this mutant first survived** — `--outcome` covered Fixed only) |
| C++ eased playback integral `0.5` → `0.6` | `--duration` |

## What is verified, and what is assumed

Verified (numbers in README "Status"): the result shown is the result asked for
(Fixed, every value, every die; Random; Fixed totals over several dice), read
both from the geometry and out of the pixels; S changes no pixel of the
outline; groups, numbering and uniformity; rest, duration, free flight, energy,
restitution; fonts by name, list value, file and missing; GL state; the clip
untouched by the effect. From v0.1.1 also: the host's GL state handed back from
InitGL, seven draws and DeInitGL with the picture unchanged (`--state`); the
source straight and the Over premultiplied (`--alpha`); one planner thread
(`--worker`); repeat draws on four host clocks (`--clock`, and verify.sh's
"Repeat draws"); the constructor's cost and the quoted log folder
(`--construct`); the compiled-in presets current (verify.sh's "Arena presets").
Mutants 6 of 6, the sweep 43 parameters live, negative controls 10 of 10.
`tools/verify.sh` is green on this Mac, the oxbow step included.

In Arena 7.29 on macOS, through its REST API: both plugins loaded, all ten
presets listed and recalled exactly (`arena_presets.py check`) and drawn as
stills on a test picture (`arena_presets.py shots`, a contact sheet). Nothing
more: no throw watched, no composition saved, no control moved by hand.

Assumed or chosen, not measured:

- The physical constants: table friction 0.3, die friction 0.3, walls 0.2 and
  restitution 0.8, rolling damping 0.6 s⁻¹, resin density. Chosen to look
  like a felt table; not fitted to filmed dice.
- The d10's proportions (1.1 times as tall as wide) and every die's size.
- The look of every material; the Gem's single refraction.
- That Resolume restores Font Name and Font in the same pause between frames
  (the name-wins logic depends on it). Never seen in Arena; it matters only when
  a typed Font Name and the dropdown disagree.
- That Arena's FFGL clock behaves as boreal measured it (seconds or
  milliseconds, voted on against the wall clock). From v0.1.1 `--clock` runs the
  vote and the repeat guard as Resolume sends time, three draws an instant; in
  Arena it has only drawn stills.
- **Size and Camera Angle after a throw (known, not fixed in v0.1.1).** They
  reframe the table at once, but a thrown die keeps the walls of the framing it
  was planned in until the next Roll: 3 d20s thrown at Size 0.3, then Size 0.95,
  left 0 of 1,158 die pixels in shot. The user docs say "Roll again after
  reframing".

## The browser demo (2026-10-04)

`demo/` is <https://polyhedral-demo.stoatworks-labs.com>, built to the fleet's
`resolume-demo` kit rules by a sub-agent of the release session. Unlike every
other demo in the fleet it **runs the plugin rather than a port of it**:

- **`polyhedral-core.wasm` is the plugin's C++, unmodified**: Dice.cpp (the
  plugin class: constructor, clock and its unit vote, Roll and Auto Roll, the
  request, font resolution, uploads, every uniform) and everything it calls,
  plus the FFGL SDK's CFFGLPluginManager/CFFGLPlugin, FFGLLog, FFGLShader,
  FFGLScreenQuad and scoped bindings. Left out: SourcePlugin.cpp and
  EffectPlugin.cpp. GL is emscripten's WebGL2 library on the page's context.
  `-D__linux__` on the SDK files only: FFGLPlatform.h stops on any other
  platform, and emscripten provides the <GL/glew.h> Linux asks for.
- **The page's parts**: `demo/wasm/glue.cpp` is the host (constructs the
  plugin, reads its declarations through the SDK's host getters -- the panel
  is built from them -- forwards parameters, SetTime, ProcessOpenGL, and the
  harness's own accessors for the status line). `demo/wasm/gl_shim.cpp`
  replaces glShaderSource (the page REQUIRES the text to equal its checked
  copy of Shaders.cpp, then applies the kit's `port()`) and
  glEnable/glDisable/glIsEnabled (GL_PROGRAM_POINT_SIZE does not exist in
  WebGL2). It calls `SetSynchronousForTest(true)`: no threads in this build.
- **From v0.1.1 the plugin draws into the page's own framebuffer**, as into a
  host's, and the page copies it to the canvas, premultiplying the source's
  straight output (the canvas is premultiplied) and copying the Over's as it
  is. The framebuffer and its texture are entered in emscripten's
  `GL.framebuffers`/`GL.textures`, so `HostGLState`'s glGet names it and its
  restore binds it back (see the trap). `demo/wasm/arena_presets_stub.cpp`
  stands in for `source/ArenaPresets.cpp`, which carries CMake's embedded XML
  and writes nothing outside Resolume anyway; `build-wasm.sh` compiles it and
  hashes it with the other inputs.
- **Checked**: `demo/tools/check_shaders.py` (verify.sh) holds shaders.js to
  Shaders.cpp and fails when any input of the .wasm has changed since the
  build (`demo/wasm/inputs.sha256`); both negative-controlled.
- **Compared once with polytest** (this Mac, SwiftShader against the GPU): the
  resting layout and Auto Roll throws of 1 and 6 d20s, 3 d100 pairs, 4 gem d4s
  and 2 pip d6s came to rest where the harness's did, within 3/255 per pixel.
  Two numbered d6s did not match exactly: same places, same total, but some
  numbers turned differently on their faces.
- **That was a plugin fact, not a page fact, and it is fixed.** Geometry.cpp
  sorted each face's loop, and the d10's upper faces, by `atan2`, and a
  square's far corner or a kite's far point lies exactly opposite the
  reference: at +pi in one build and -pi in another, depending on fused
  multiply-adds (arm64 clang fuses by default) and on the libm (x86_64
  differed again in the d10). So the universal bundle's two halves, and the
  wasm, printed a d6 or d10 number a different way up for the same
  composition; results were never affected. `SortAngle` moves the cut just
  past -pi, and verify.sh's "Tables across builds" builds `tools/geodump`
  three ways (arm64 fused, arm64 `-ffp-contract=off`, x86_64) and requires
  identical tables, with the cut put back as its negative control. Fixed
  before v0.1.0 was tagged; the demo's wasm was rebuilt from it.

## Arena-native presets (v0.1.1)

Ten presets in Resolume's own preset menu, five per plugin, written by the fleet
kit (`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`). SW
Polyhedral (Sources): Casino Red (red plastic, pips, Dot marks, green felt),
Crystal (blue gem, no table), Brass (engraved brass, dropped, Bounce e = 0.31,
wood table), Nebula (galaxy, from the left, more spin), Neon Wire (cyan
wireframe, pink numbers, no shadow, e = 0.59). SW Dice Over (Video Effects):
Marble and Gold (the defaults, set explicitly), Clip Faces (Texture Clip), Ghost
Glass (near-clear gem, dark numbers, dropped, e = 0.415), Gold Coin (engraved
gold, from the right, e = 0.345), Neon Wire (as the source's). arena.json holds
the host's 0..1 values, so Bounce 0.5714 there is the default e = 0.5. Every one sets Throw, Spin, Bounce, every
Dice and Numbers control but the kept ones, Light Angle, Shadow, Table and
Table Colour. One ledger, keyed `PY01`
(`arena_presets_embed(polyhedral_core … PY01)`): the core is shared, so both
bundles carry all ten and the first instance of either writes them.

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake` compiles that
  in, so commit both: the build needs nothing but CMake. verify.sh's "Arena
  presets" step runs the kit's `build . --check` and fails if the XML is stale;
  it is skipped loudly when the kit is missing (`ARENA_PRESETS_KIT` overrides
  the path).
- **Choices are written by option NAME** ("Felt", "Engraved", "Underline"),
  looked up in `presets/arena-schema.json`'s stored values, never by position.
  Colours are three controls each (`Colour`, `Colour_Green`, `Colour_Blue`).
- **`keep` (no preset touches them):** what is thrown and how it lands (Die,
  Count, Roll Time, Result, Fixed Total, Seed, Auto Roll, Interval), the framing
  (Size, Camera Angle), what belongs to one machine (Font, Font File, Texture
  File), and on the effect Mix and Arena's Opacity. Font Name is text, which the
  kit never carries, so it is left alone too; so is the About block.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the
  control list into `presets/arena-schema.json` (redo it when a control changes,
  and only with `keep` already listing Font: see the trap). `check` and `shots`
  need Arena restarted on the new build, because it reads the preset folder
  once, at startup.
- **The install:** the constructor calls `installBundled` every time; it runs
  once per process, only inside Arena or Avenue. It replaces only a preset it
  wrote and the user hasn't edited, and never deletes one, so a renamed or
  dropped preset stays on users' disks: keep the names stable.
  `STOATWORKS_ARENA_PRESETS=off` stops it. `source/ArenaPresets.{h,cpp}` and
  `cmake/ArenaPresets.cmake` are vendored by the kit's `sync.sh`: fix the
  master, never here.
- Names are file names: Arena drops commas from a listed name, and the kit's
  `build` refuses one. Both plugins have a "Neon Wire"; they are different
  folders.
- In Arena 7.29 on macOS all ten were listed, recalled exactly and drawn as
  stills, never watched moving.

## Not done

In Resolume on macOS, only driven through Arena's REST API (the presets, above);
on Windows only the fleet's Arena gate for v0.1.0, on software rendering (see
the README's Status); v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded and registered both plugins from the CI build and listed SW Polyhedral, then stopped answering its REST API under the dice's load on that software renderer (no crash was recorded; Arena stayed up), so the controls, pictures and presets of v0.1.1 are proven on macOS only. No Preset control, no
OpenFX port.
