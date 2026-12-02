// Runs inside the editor: Window > Test Automation > "LevelQA", or from the
// command line with -ExecCmds="Automation RunTests LevelQA; Quit".
#include "Misc/AutomationTest.h"

#include "LevelQA/Core/Analyzers.h"
#include "LevelQA/Core/DemoFixture.h"
#include "LevelQA/Core/Report.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelQAAnalyzerTest,
	"LevelQA.Core.Analyzers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelQAAnalyzerTest::RunTest(const FString& Parameters)
{
	const LevelQA::LevelSnapshot Snapshot = LevelQA::BuildDemoSnapshot();
	const LevelQA::Settings Settings;
	const LevelQA::AnalysisResult Result = LevelQA::RunAll(Snapshot, Settings);

	TestEqual(TEXT("actor count"), Result.ActorCount, 53);
	TestEqual(TEXT("visible mesh components"), Result.MeshComponentCount, 59);
	TestEqual(TEXT("estimated draw calls"), Result.TotalEstimatedDrawCalls, 113);
	TestEqual(TEXT("actors without collision"), Result.CountByRule(LevelQA::Rules::NoCollision), 4);
	TestEqual(TEXT("broken material slots"), Result.CountByRule(LevelQA::Rules::BrokenMaterial), 4);
	TestEqual(TEXT("duplicate asset names"), Result.CountByRule(LevelQA::Rules::DuplicateName), 3);
	TestEqual(TEXT("oversized textures"), Result.CountByRule(LevelQA::Rules::OversizedTexture), 5);
	TestEqual(TEXT("actors over the draw call budget"), Result.CountByRule(LevelQA::Rules::DrawCallBudget), 2);

	const FString Markdown = UTF8_TO_TCHAR(LevelQA::RenderMarkdown(Snapshot, Result, Settings).c_str());
	TestTrue(TEXT("markdown has a summary"), Markdown.Contains(TEXT("## Summary")));
	TestTrue(TEXT("markdown lists a real finding"), Markdown.Contains(TEXT("SM_Statue")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
