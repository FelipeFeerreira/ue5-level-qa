#include "LevelQA/Core/Types.h"

namespace LevelQA
{
const char* SeverityName(Severity Level)
{
	switch (Level)
	{
	case Severity::Info: return "info";
	case Severity::Warning: return "warning";
	case Severity::Error: return "error";
	}
	return "unknown";
}
} // namespace LevelQA
