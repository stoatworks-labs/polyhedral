# polyhedral

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. In Resolume on macOS it's only been
> driven through Arena's REST API: v0.1.1 loads both plugins in Arena 7.29, and their ten
> presets are listed, recalled exactly and drawn there as stills on a test picture, never
> watched moving. On Windows a build of v0.1.0 loads, registers and renders in Resolume Arena
> 7.27.1, but on software rendering with no GPU; v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded and registered both plugins from the CI build and listed SW Polyhedral, then stopped answering its REST API under the dice's load on that software renderer (no crash was recorded; Arena stayed up), so the controls, pictures and presets of v0.1.1 are proven on macOS only.
> Everything else is measured by an offline harness that drives the real plugin classes in a
> headless GL context. The full rundown, and the list of things I haven't tried yet, is under
> [Status](#status).

Polyhedral dice for Resolume Arena and Avenue, as two FFGL plugins: **SW Polyhedral**, a
source that throws a d4, d6, d8, d10, d12, d20 or d100 onto the table, and
**SW Dice Over**, an effect that throws them over your clip. Press **Roll** and the
dice tumble, bounce off the edges of the frame and each other, and come to rest
on a random result, or on the **Fixed Total** you set, at exactly **Roll Time**. Useful for
when the story needs a natural 20 and can't wait for one to turn up.

![A blue gem d20 at rest on 7 on green felt, its far faces' numbers showing through](docs/hero.png)

<sub>A gem d20 come to rest on 7: the numbers on the faces beneath show through,
mirrored, refracted and deepened by the blue. Rendered by the plugin's offline
harness (`polytest`) rather than captured from Resolume.</sub>

**[Try it in your browser](https://polyhedral-demo.stoatworks-labs.com)**: both
plugins, with every control, running the plugin's own C++ (physics, planner,
numbering, fonts, the plugin class itself) compiled unmodified to WebAssembly,
and its own GLSL in WebGL2. It isn't the plugin in Resolume, though: throws are
planned on the page's thread, there are no installed fonts (pick a font file
instead), and the effect runs on a generated clip. Have a read of
[what the page itself says it doesn't reproduce](https://polyhedral-demo.stoatworks-labs.com).

[![Polyhedral: rigid-body polyhedral dice for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=7dv01OafMJg)

*[Watch it](https://www.youtube.com/watch?v=7dv01OafMJg) (95 seconds): a d20 thrown twice, the
set from d4 to d100, Result Fixed landing three natural 20s, seven finishes, 6d6 with pips,
Georgia painted and engraved with the 6 and 9 underlined, wireframe, and the Over effect on two
of Resolume's demo clips, plain and with the Clip finish. It's all the plugins' own output. An
FFGL plugin doesn't have a window to film, so the footage comes from this repo's offline harness
(`polytest --film` and `--over --pipe`, driven by cue sheets) rather than a screen recording of
Resolume.*

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/polyhedral/releases/tag/v0.1.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`polyhedral-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/polyhedral/releases/download/v0.1.0/polyhedral-0.1.0-macos-universal.dmg) | 1.1 MB |
| Universal (Apple Silicon + Intel) · .zip archive | [`polyhedral-macos-universal.zip`](https://github.com/stoatworks-labs/polyhedral/releases/latest/download/polyhedral-macos-universal.zip) | 1.0 MB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`polyhedral-0.1.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/polyhedral/releases/download/v0.1.0/polyhedral-0.1.0-windows-x86_64-setup.exe) | 368 KB |
| x64 · .zip archive | [`polyhedral-windows-x86_64.zip`](https://github.com/stoatworks-labs/polyhedral/releases/latest/download/polyhedral-windows-x86_64.zip) | 546 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/polyhedral/releases](https://github.com/stoatworks-labs/polyhedral/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

**A die's rotation group lets the result be chosen without touching the
physics.** Every die in a set is face-transitive: for any two faces there's a
rotation of the solid onto itself that carries one to the other (twelve of them
for the d4, twenty-four for the d6 and d8, ten for the d10, sixty for the d12 and
d20). So the plugin:

1. **throws the dice honestly**, ahead of time: rigid bodies, gravity, an
   impulse at every contact, friction, restitution, from the edge of the frame
   to rest;
2. **reads which face the physics left on top** (on a d4, which vertex);
3. **draws each die as R(t)·S**, where S is the symmetry that carries the wanted
   face onto that one.

Because S maps the solid onto itself, every frame of the outline, every bounce and
every shadow is exactly what the physics produced. Only the paint has turned, so
the die lands on the number asked for and nothing in the motion gives it away.
Random results come from an integer PRNG (uniform by construction, rather than
trusting a simulation to be fair), Fixed ones come from you, and both go through
the same trick.

What you get for free:

- **Any die, any result, any duration**, with a proper tumble every time. The
  planner throws, measures how long the dice took to settle, and throws again
  harder or softer with a fresh sub-seed; playback then runs the throw at
  whatever rate makes the last die stop on Roll Time.
- **Several dice at once** (Count, up to six; six pairs for the d100), colliding
  with each other and the frame's edges. A Fixed result is a **total**, split
  across the dice uniformly over every combination that makes it.
- **The d100 the way it's done at the table**: a tens die (00–90) and a units die (0–9)
  thrown together; 100 is 00 and 0.
- **A real set's numbering**: opposite faces sum to n + 1 (d6, d8, d12, d20) or 9
  (the d10's 0–9); the d6 has 1, 2, 3 counter-clockwise round a corner; the
  d8, d12 and d20 are balanced so no corner hoards the high numbers (the d20's
  corners are within 3% of the mean); the d4 prints each number three times, at
  its vertex, and is read at the top; 6 and 9 are marked on the dice that have
  both.
- **A cocked die is rerolled**, as at a table: a throw that leaves a die leaning
  on another or on a wall is thrown again. So is one that leaves dice jammed
  against the edge of the frame, for the first few tries.

![Eight throws: d4s in red marble, d6s with pips, pearl d8s, a gold metal d100 pair, stone d12s, blue gem d20s, a green wireframe d20, galaxy d10s on a wooden table](docs/set.png)

<sub>Eight throws, eight textures: marble d4s, engraved pips on d6s, pearl d8s,
a metal d100 pair in Georgia, stone d12s, gem d20s, a wireframe d20 with nothing
behind it, galaxy d10s on the wooden table. Rendered by `polytest`.</sub>

## Controls

- **Roll:** Die (*D4 D6 D8 D10 D12 D20 D100*), Count (1–6), **Roll** (the
  button), Roll Time (0.4–8 s), Result (*Random*, *Fixed*), Fixed Total (the
  sum of the dice), Seed (the same seed replays the same sequence of throws),
  Auto Roll and Interval (1–60 s), Throw (*Left*, *Right*, *Bottom*, *Top*,
  *Drop* from above, *Any*), Spin, Bounce (the table's restitution, 0.1–0.8).
- **Dice:** Texture (*Plastic*, *Marble*, *Pearl*, *Metal*, *Gem* (refracts, and
  shows the far faces' numbers through the near ones), *Stone*, *Wood*,
  *Galaxy*, *Image* (the Texture File on every face), *Wireframe*, and on the
  effect *Clip*, the clip itself on every face), Texture File, Colour, Second
  Colour (marble's veins, stone's flecks, wood's grain, the galaxy's nebula),
  Gloss, Edge (how rounded the edges look), Line Width (Wireframe).
- **Numbers:** Font (*Built-in*, then every font installed on the machine),
  Font File (any .ttf/.otf/.ttc), Font Name (the family, as text; see below),
  Number Size, Weight, Ink, Number Style (*Painted*, *Engraved*), Mark 6 and 9
  (*None*, *Dot*, *Underline*), D6 Faces (*Numbers*, *Pips*).
- **Scene:** Size (the die as a fraction of the frame's height; with several
  dice the view widens as far as it must for all of them to land in shot), Camera Angle
  (30° to straight down), Light Angle, Shadow, Table (*None*, transparent apart
  from the shadows so the layer goes over whatever's under it, then *Felt* and *Wood*),
  Table Colour.
- **Over only:** Mix. The effect's Table *None* is the clip, with the dice's
  shadows on it.

**Fonts travel by name, from v0.1.1.** Each family in the Font dropdown
carries a number made from its name rather than its place in *this* machine's list,
and that number is what Arena saves, so a composition finds the same family on a
rig with a different set of fonts. On one without it, the numbers fall back to the
built-in face with a warning in the log, and the composition keeps the choice for
the next machine that has it. Font Name is the same choice typed, and wins over the
list when the composition opens; once you've typed one, change font by typing
another. **v0.1.0 saves a picked family as its place in the list**, which is a
different font on the next rig, and Arena never reads back the name the plugin
writes into Font Name: with v0.1.0, type the name for a composition that's going
anywhere. A composition saved by v0.1.0 still opens as it did, its place read the
way v0.1.0 read it: names' numbers start at 65,536, so a place can't be mistaken
for one. Arena's list will show nothing picked for it, as for any number none of
its entries has; pick the font again and save, and from then on it goes by name.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the panel) has
five presets for each plugin. Polyhedral has no Preset control, so all ten are
Arena-only. SW Polyhedral's, under Sources:

- **Casino Red**: glossy red plastic, white numbers, pips on the d6 and a dot after
  6 and 9, on the green felt.
- **Crystal**: a blue Gem with white numbers, the far faces' showing through, and
  no table.
- **Brass**: polished brass with the numbers engraved in near-black, dropped from
  above with a low bounce onto the wooden table.
- **Nebula**: a dark blue Galaxy with violet nebulae and white numbers, thrown from
  the left with more spin, and no table.
- **Neon Wire**: a cyan Wireframe with pink numbers, a livelier bounce, no shadow
  and no table.

SW Dice Over's, under Video Effects:

- **Marble and Gold**: the look of the defaults, set explicitly: red marble with
  cream veins and gold numbers, the clip as the table.
- **Clip Faces**: the clip on every face (Texture *Clip*), with bolder white
  numbers.
- **Ghost Glass**: a near-clear Gem with dark numbers, dropped from above with a
  softer bounce.
- **Gold Coin**: gold Metal with the numbers engraved in dark brown, thrown from the
  right with a low bounce.
- **Neon Wire**: the source's Neon Wire, over the clip.

`presets/arena.json` has the exact names and values; [Controls](#controls) says
what each control does.

There's nothing to install: the first time Arena or Avenue loads either plugin, it
writes all ten into `Documents/Resolume Arena/Presets/Sources/SW Polyhedral/` and
`Documents/Resolume Arena/Presets/Video Effects/SW Dice Over/` (Avenue's own folders
in Avenue) before Resolume reads them. Loaded anywhere but Resolume, it writes
nothing. A preset sets the look and how the dice leave the hand (Throw, Spin,
Bounce). None touches what's thrown and how it lands (Die, Count, Roll Time, Result,
Fixed Total, Seed, Auto Roll, Interval), your framing (Size, Camera Angle), the
things that belong to one machine (Font, Font File, Font Name, Texture File), or,
on the effect, Mix and Arena's Opacity. Polyhedral only replaces a preset it wrote
and you haven't changed: edit one and yours stays, delete one and it stays gone.
Delete the `SW Polyhedral` or `SW Dice Over` folder to get its presets back, or set
`STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

## Status

**v0.1.1, and still early days.** v0.1.0 came out on 4 October 2026. User guide:
[stoatworks-labs.com/software/polyhedral/guide](https://stoatworks-labs.com/software/polyhedral/guide/).
v0.1.1 adds the presets above, fonts by name (Controls above), and:

- **SW Polyhedral's die edges are no longer darkened.** Resolume reads a source's
  output as straight alpha, and v0.1.0 wrote premultiplied colour, so every
  part-covered pixel at a die's edge came out darker than the die (248 of 248 in the
  harness's test, the worst by 0.698), which shows over whatever's under a Table
  *None* layer. SW Dice Over was right already and hasn't changed.
- **Every view shows the same throw.** Resolume draws each moment more than once,
  for its preview, its output and its thumbnails, and each of those draws used to
  move a throw on; in a host that never sends a time, every draw stepped it. Now
  only the first draw of a moment counts.
- **It gives Resolume's drawing state back as it found it**, from InitGL, every draw
  and DeInitGL. v0.1.0 unbound the host's vertex array and buffer in InitGL, and its
  program and the textures on units 0–3 in every draw, and Resolume's own settings
  could change its picture.
- **One planner thread per instance**, made at the first throw, instead of a thread
  for every throw; a newer Roll cancels the throw still being planned.
- **Loading no longer runs a shell command.** Making the log folder forked a shell
  inside Resolume, and on macOS a quote in your home folder's name stopped the log
  being written; the folder is now made without one. The first instance in a
  session still reads the names of your installed fonts for the Font list (11–12 ms
  for 307 families on this Mac), because a dropdown's entries can only be declared
  when the plugin is made; later instances take 13–19 µs. Inside Resolume the first
  instance also installs the presets.

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through
its REST API. Both plugins load, and every one of the ten presets is listed under
its plugin and recalls exactly the values `presets/arena.json` asks for, read back
through the API. Each was drawn there as a still on a test picture; none was
watched moving, so the fixes above are proven by the harness, not in Resolume.

`polytest --fonts` checks fonts by name; no composition has been saved and reopened
with them in Arena. `oxbow probe` reads the bundles as a host does (`SW Polyhedral` /
`PY01` / source, `SW Dice Over` / `PY02` / effect) and `oxbow selftest` renders 120
frames through each. Built and measured on macOS (Apple Silicon); no OpenFX port.

**Windows, v0.1.0 in Resolume Arena 7.27.1** (win-lab, Mesa llvmpipe, no GPU,
2026-10-04): a CI build of v0.1.0 loads from Extra Effects, `SW Polyhedral`
registers as `PY01`, a source, and `SW Dice Over` as `PY02`, an effect; all 47
and 49 host controls match the declaration (the two names at Resolume's length
limit complete); both render with a font and a picture loaded from file
(the fixtures), and Arena's log stays clean. Every control that can change the
picture without a throw was shown doing so: 33 on the source and 35 on the effect
(the two file controls load their fixtures and have no values to probe). Roll
Time, Interval, Throw, Spin and Bounce act only during a throw, and the gate never
presses Roll. On llvmpipe the first instance after Arena starts holds Arena's REST
API for about 50 s, most likely the shader being compiled in software; I haven't
timed a GPU's compiler. Software rendering says nothing about a GPU or about
speed. v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded and registered both plugins from the CI build and listed SW Polyhedral, then stopped answering its REST API under the dice's load on that software renderer (no crash was recorded; Arena stayed up), so the controls, pictures and presets of v0.1.1 are proven on macOS only.

What's measured, on this Mac:

| | |
| --- | --- |
| outcome | Fixed: every value of every die, **220 throws, all showed the value asked for**; 63 throws of 2, 4 and 6 dice, every total right; 84 Random throws of two dice, every die showed its draw |
| readback | the number on top **read out of the picture**, 7 dice × 2 faces (built-in, Georgia), 82 printings: the wanted number fits the ink best every time, and where it and any rival number of that die disagree about ink, the picture sides with it **81–92%** of the time |
| silhouette | a die drawn at R and at R·S, for the plan's S and up to twenty more symmetries, at 320×180 and 640×360: **at most 1** of 6,000–45,000 covered pixels differs |
| symmetry | groups of order 12, 24, 24, 10, 60, 60, closed, proper, carrying vertices onto vertices; every S a throw uses is in its group |
| labels | every value once; opposite faces sum to 7, 9, 9, 13, 21; the western d6; each d4 vertex printed on its three faces |
| uniform | Random's draws, chi-square at p = 0.001 for all seven dice (d100: 121 against 148 over 40,000 draws); a 2d6 Fixed 7 splits evenly over its six combinations |
| rest | 84 throws of 1, 3 and 6 dice: every die flat to 0.0000°, on the table to 10⁻⁹ m, still, inside the walls, no two overlapping (separating-axis test) |
| duration | Roll Time 0.5, 1, 2, 4, 8 s × four dice: the last die settles at Roll Time to 10⁻⁹ s and is still moving one frame before |
| physics | free flight is the exact parabola to **2.5×10⁻¹⁵ m** over 0.5 s; in 40,000 steps of hard throws no kept contact solve added kinetic energy; a flat drop rebounds at e = 0.209, 0.515, 0.818 for Bounce 0.2, 0.5, 0.8 (tolerance 0.026: one step's travel over the drop) |
| geometry | volume and inertia tensor of every solid against a million-point Monte Carlo of its planes, to 0.04–0.25% and 0.2–0.7% |
| fonts | the built-in strokes' field is the half-width on every centreline to 0.006 H; Georgia's ten digits fill 0.005–0.995 H; the name, dropdown, file and missing-font paths each resolve as described above; the dropdown's values follow each family's name, not its place, and a value saved on another machine finds its family or the built-in face |
| Over | the clip is **bit-exact** more than five die radii from any die, and Mix 0 is the clip, at 320×180 and 640×360 |
| determinism | the same seed and roll: identical keyframes, byte for byte |
| tables | every face loop, the rotation groups' order, each number's slot and up vector and every label: **identical** from arm64 with fused multiply-adds, arm64 without, and x86_64, so both halves of the universal bundle and the browser demo print every number the same way up |
| data | the shader's row constants and the C++ layout agree, read back through the GPU bit for bit |
| GL state | from v0.1.1, a host state that is none of the defaults (blend, depth test, scissor and culling on, its own program, vertex array, buffers, framebuffers and textures, pixel buffers bound, odd row lengths) comes back unchanged from InitGL, seven draws (a roll, a new die, a new number size) and DeInitGL, both plugins, and **0 of 6** pictures drawn over it differ from a clean run's. v0.1.0 changed it in InitGL and in 7 of 7 draws, and 6 of 6 pictures differed |
| alpha | from v0.1.1, the source over Table *None*: 248 part-covered edge pixels carry the die's own colour at any alpha, **0** darkened (v0.1.0: 248, worst by 0.698); the Over on a keyed clip is premultiplied in every pixel and leaves the clip alone away from the dice |
| planner thread | from v0.1.1, constructors start no thread; five throws, and eight presses on eight frames, start **1** (v0.1.0: 5, and 13); a newer request drops the throw being planned; deleted mid-plan, the destructor joins it in 1.3 ms |
| repeat draws | from v0.1.1, each instant drawn three times, on Resolume's milliseconds (the repeats early in the frame, and late), a seconds clock, and no SetTime at all: **0 of 170** repeat draws move the throw in each, the unit settles by frame 4 where there is one, and the dice land at Roll Time (v0.1.0: 8 of 170 moved on Resolume's clock, and 170 of 170 with the repeats late or no SetTime). A 90-frame film drawn once and drawn three times an instant is the same, byte for byte, for both plugins |
| construction | the process's first constructor 11–12 ms (it reads 307 font families' names for the Font list), every later one 13–19 µs; no constructor makes a folder outside Resolume; the log folder is made through a path with quotes in it (v0.1.0: not made) |
| Arena presets | from v0.1.1, the preset XML compiled into both plugins is what `presets/arena.json` says (the preset kit's `build . --check`) |
| negative controls | **10** deliberately wrong models, **all 10** detected |
| mutants | **6** one-character changes (two GLSL, four C++), **all 6** caught |
| dead controls | **43** parameters over both plugins, all live |

Render cost (`polytest --bench`, mid-throw, felt table and shadows, the median
frame on an Apple M-series GPU, the range over two runs on a machine shared
with other builds): one marble d20 **0.7–1.5 / 1.0–1.7 / 2.3–2.5 ms** at
720p / 1080p / 4K; six gem d20s **1.8–2.3 / 3.5 / 8–10.5 ms**; six d100 pairs
(twelve dice) **2.5–2.7 / 3.5–4.0 / 11.3–11.7 ms**. Planning a throw runs on the
instance's worker thread, so the roll starts a frame or two after the press: **0.5 ms**
for one die, **12 ms** for six (worst 15), **28–30 ms** for twelve (worst 70),
most of it rethrowing cocked dice.

What **isn't** verified yet:

- **In Resolume, only driven through Arena's REST API.** On macOS, v0.1.1 loads in
  Arena 7.29 and its presets list, recall and draw as stills; on Windows, v0.1.0 ran
  only on software rendering (v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded and registered both plugins from the CI build and listed SW Polyhedral, then stopped answering its REST API under the dice's load on that software renderer (no crash was recorded; Arena stayed up), so the controls, pictures and presets of v0.1.1 are proven on macOS only). Nothing here has
  met Arena's clock through a real throw, the order Arena restores parameters in
  from a saved composition, or any real GPU but mine. The v0.1.1 fixes are proven by
  the harness against what Arena does, not watched in Arena.
- **Moving Size or Camera Angle after a throw strands the dice.** It reframes the
  table at once, but the thrown dice stay where the old framing's walls put them
  until the next Roll: three d20s thrown with the Size slider at 0.3, then moved to
  0.95, left none of the dice in shot. Not fixed in v0.1.1. Roll again after reframing.
- **The font fix rests on Knockout's test.** Knockout did fonts the way v0.1.0
  does, and Arena 7.28.1 on a Mac saved a picked one as its place in the list. Its
  fix, the number made from the name that v0.1.1 now has too, came back as the same
  family in Arena on a different set of fonts. Polyhedral's own build of it is
  checked by `polytest --fonts` only.
- **Real dice are quick.** A 20 mm die thrown across a frame-sized table is
  still in 0.3–0.7 s however hard it's thrown. A Roll Time longer than that
  plays the throw in slow motion (2 s is about 0.3×), easing a little toward the
  end so the reveal lingers. That's how a tabletop close-up gets filmed, but it's
  still slow motion rather than a longer throw.
- **The contact model is my own, not a library's**: vertices against planes,
  edges against edges, sequential impulses, a sleep test. It's checked for
  energy, restitution, free flight and the resting state, not against a
  measured die. The rolling damping (felt) is a constant picked because it looked right.
- **The rest is snapped.** A die the sleep test leaves under 1° off flat is
  turned flat over its last 0.15 s; more than 1° is a cocked die and a rethrow.
- **With several dice, Size is more of a request.** A frame too tight for
  Count of them is widened until they fit, so six dice at a close-up Size come
  out smaller than asked. One die keeps any close-up: its walls move past the
  frame instead and the throw is moved to rest mid-frame.
- **Dice can cross the frame's edge mid-throw**: they come in over it, and a
  die bouncing high toward the camera is bigger than the frame in perspective.
  At rest every die is in shot.
- **Edge rounding is shading only.** The outline is the sharp polyhedron; Edge
  bends the normals near an edge so the light rounds it.
- The Gem is a single refraction to the far face and out, with the colour as
  Beer–Lambert transmission across the die; no caustics, no second bounce.
- "Mark 6 and 9", not "6/9 Mark": a slash would be a separator in Arena's OSC
  address for the parameter.

## Build

C++17 + GLSL 4.10, CMake, FFGL 2.1 (SDK vendored as a submodule). macOS builds
are universal (arm64 + x86_64); Windows needs GLEW via vcpkg.

    git clone --recursive https://github.com/stoatworks-labs/polyhedral
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    cmake --install build          # both bundles into Resolume's Extra Effects

## Building and testing

The offline harness renders the real plugin classes headlessly, planning each
throw on the render thread so every run is the same run:

    ./build/polytest --out /tmp/dice.png                    one throw to rest
    ./build/polytest --over --out /tmp/over.png             the effect, on a card
    ./build/polytest --set "Die=D6" --set "Count=3" --set "Result=Fixed" --set "Fixed Total=12"
    ./build/polytest --geometry       the solids against a Monte Carlo of their planes
    ./build/polytest --symmetry       the rotation groups, and every S a throw uses
    ./build/polytest --labels         a real set's numbering
    ./build/polytest --outcome        every value of every die, Fixed totals, Random
    ./build/polytest --readback       the number on top, read out of the pixels
    ./build/polytest --silhouette     R and R S cover the same pixels
    ./build/polytest --uniform        chi-square of Random's draws
    ./build/polytest --rest           flat, still, inside, apart
    ./build/polytest --duration       the last die stops at Roll Time
    ./build/polytest --physics        parabola, energy, restitution
    ./build/polytest --determinism --fonts --defaults --names --data
    ./build/polytest --over-check --state --resize
    ./build/polytest --alpha          the source's straight alpha, the Over's premultiplied
    ./build/polytest --worker         one planner thread per instance
    ./build/polytest --clock          repeat draws and the clock's unit, four host clocks
    ./build/polytest --construct      the constructor's cost (a process of its own)
    ./build/polytest --negative       every check above against a wrong model
    ./build/polytest --offline        the no-GL subset and its negative controls (what CI runs)
    tools/mutate.sh                 one character changed, a check must fail
    python3 tools/sweep.py          no control is silently dead
    ./build/polytest --bench          720p through 4K, and the planner's cost
    tools/verify.sh                 all of it, in about a minute and a half

`--set` takes an option by its name or its index, and refuses a value that's
neither (cue sheets take numbers only). `--repeat N` draws every frame N times at
one host time, as Resolume does; verify.sh films a throw both ways and requires
the same bytes, and checks the compiled-in presets against `presets/arena.json`. Filming uses the fleet's frame format
and cue sheets (a press of Roll is three cues, 0 1 0, or `--roll N`):

    ./build/polytest --film 300 --size 1280x720 --roll 10 --set "Table=1" \
      | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - dice.mp4

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT.

The dice are the Platonic solids and the pentagonal trapezohedron; the contact
solver is sequential impulses (Catto) with split-impulse position correction;
the uniform rotations are Shoemake's; the unbiased draw is Lemire's; the glyph
distance fields are stb_truetype's. Nothing is copied from anyone's source but
the vendored headers in `external/`.
