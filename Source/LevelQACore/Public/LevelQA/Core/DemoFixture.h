#pragma once

#include "LevelQA/Core/Types.h"

namespace LevelQA
{
// Deterministic snapshot used by the unit tests and by the UE automation test.
// It mirrors the layout described in docs/demo-level.md, with a known number of
// each defect, so a count that drifts fails a test instead of shipping silently.
LevelSnapshot BuildDemoSnapshot();
} // namespace LevelQA
