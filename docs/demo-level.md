# Demo level and the fixture

The checked-in example report comes from **`LevelQA::BuildDemoSnapshot()`** (`Source/LevelQACore/Private/DemoFixture.cpp`), a deterministic snapshot with the same shape as the demo level below. It exists so the tests can assert exact counts and so the report has a reference output without an engine in the loop.

## The snapshot, by the numbers

| Group | Count | Made on purpose |
|---|---|---|
| Clean props `SM_Crate_00`…`SM_Crate_43` | 44 | one component, one material slot, collision on |
| `SM_Fence_01`…`03` | 3 | collision disabled |
| `SM_Statue` | 1 | visible mesh with no collision body |
| `SM_Console` | 1 | 4 slots, 2 pointing at deleted materials |
| `SM_Door_01`, `SM_Door_02` | 2 | 1 deleted material each |
| `SM_Tower_A`, `SM_Tower_B` | 2 | 30 and 27 estimated draw calls, budget is 24 |
| Textures | 30 | 24 at 2048×1024, 5 over budget up to 8192×8192, 1 with no reported size |
| Assets | 48 | 40 unique, 3 duplicate name pairs, 2 redirectors sharing a name |

Totals the tests pin down: **53 actors, 59 visible mesh components, 113 estimated draw calls, 30 textures, 48 assets, 4 + 4 errors, 3 + 5 + 2 warnings.**

## Recreating this in the editor

A UE version of the same level is what the first run on a machine with the engine should use: a floor with the 44 crates in a ring, three fence meshes with collision set to *No Collision*, one statue mesh imported without simple collision, one console and two doors with a material slot pointing at an asset deleted from the project, two towers with several components and material slots, and a few 4K textures. Then **Tools → Run Level QA** and the counts should land in the same range as the fixture.

Until that run happens, the numbers in this repository describe the fixture only. They are counts, not estimates, but they are counts of a snapshot — not of an Unreal level.
