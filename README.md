# LevelQA — one command level QA for Unreal Engine 5

An editor plugin that inspects the level you have open and writes a **Markdown report plus a log**: actors that render but cannot be collided with, material references that no longer resolve, assets duplicated by name, estimated draw calls per actor, and textures above a size budget.

One command, no Blueprint in the path. The analysis core is plain C++20 with no Unreal headers, so it is unit tested outside the editor and can run in CI without an engine.

![Example report](docs/print-report.png)

*The report above is generated from `docs/example-report.md`, the checked-in output of the same core over the demo fixture (53 actors). Every number in it is a count taken from that data, not a mock-up.*

## What it checks

| Rule | What it finds | Severity | How the number is obtained |
|---|---|---|---|
| `ActorNoCollision` | Visible mesh actors with collision disabled, or whose mesh has no collision body | error | `UPrimitiveComponent::GetCollisionEnabled()`, `UStaticMesh::GetBodySetup()` |
| `BrokenMaterialReference` | A material slot that still holds a reference but resolves to nothing | error | `UMeshComponent::GetMaterial(i)` against `OverrideMaterials` |
| `AssetDuplicateName` | Same asset name in two folders (soft references become ambiguous) | warning | Asset registry sweep of `/Game`, redirectors excluded |
| `OversizedTexture` | Texture whose largest dimension is above the budget (default 2048) | warning | Loaded `UTexture2D::GetSizeX/Y`; size 0 means unknown and is skipped, never guessed |
| `DrawCallBudgetPerActor` | Actor above the per actor draw call budget (default 24) | warning | Visible components × material sections — **an upper bound**, see below |

## Install in 3 steps

1. Copy the `LevelQA` folder (this repository) into `YourProject/Plugins/LevelQA`.
2. Open the project in Unreal Editor 5.x — it compiles the two modules on load (needs a C++ project, i.e. a compiler and the Engine source/build tools installed).
3. **Tools → Run Level QA**. The report appears in `YourProject/Saved/LevelQA/<Level>_<timestamp>.md` and a `.log` next to it.

Prefer the console? `LevelQA.Run` does the same, with optional settings:

```
LevelQA.Run
LevelQA.Run --max-texture 1024 --budget 16
LevelQA.Run --out D:/QA/Reports
```

## Example output

- [`docs/example-report.md`](docs/example-report.md) — the Markdown report
- [`docs/example-report.log`](docs/example-report.log) — the log, one line per finding, grep-able

From the demo fixture in the repository: **53 actors, 59 visible mesh components, 113 estimated draw calls, 8 errors, 10 warnings** (4 actors without collision, 4 broken material slots, 3 duplicate names, 5 oversized textures, 2 actors over budget).

## Why the core is separate from the editor

```
Source/LevelQACore   portable C++20: snapshot types, five analyzers, Markdown and log writers
Source/LevelQA       editor module: reads UWorld and the asset registry, runs the core, writes the files
Tests/               standalone unit tests of the core (no engine needed)
Tools/levelqa-cli    command line front end to the same core
```

`FLevelQASnapshotBuilder` is the only file that knows Unreal types; it reads the level into a small struct tree. Every rule and both report writers work on that tree, which is why the tests run with `g++` and finish in milliseconds.

## Tests

```
make run     # builds the core and runs the unit tests: 29/29 checks
make report  # regenerates docs/example-report.md and .log from the fixture
```

| Where | What | Result here |
|---|---|---|
| Linux, g++ 15.2, `-std=c++20 -Wall -Wextra -Werror` | 29 checks: every rule's exact count, edge cases (redirectors, unknown texture size), budget changes, error-first ordering, per rule truncation, report and log contents | **29/29 pass**, 2.7 ms per run |
| Unreal Editor, `Session Frontend → Automation → LevelQA.Core.Analyzers` | same counts inside the engine | implemented, **not yet run** — see status |
| GitHub Actions | builds and runs the suite on every push | see the badge run in the Actions tab |

## Status, honestly

| Part | State |
|---|---|
| Core (analyzers, report, log, CLI) | built and tested here on Linux: 29/29, `-Werror` clean |
| Editor module (snapshot builder, runner, menu, console command, automation test) | **written, not compiled yet** — there is no Unreal Engine on the machine this was developed on. First build happens on a Windows machine with UE 5.x |
| Report from a real level | pending the same first build; the checked-in example comes from the fixture |

## Known limits

- **Draw calls are an estimate and are labelled as such.** Sections × visible components ignores instancing and HISM merging, which only ever lower the real number, so this is an upper bound per actor, not a GPU measurement.
- **Collision geometry** is decided by the presence of a body setup on the static mesh; a mesh with a body setup but no simple collision would be missed.
- **Texture dimensions** are read by loading each texture asset, which costs time in a project with tens of thousands of textures (`FCaptureOptions::MaxTextureLoads` caps it).
- Actors are captured from the persistent level and its loaded sublevels; unloaded streaming levels are not inspected.

MIT licensed. No data leaves the machine: the plugin only reads the level and writes two files under `Saved/`.
