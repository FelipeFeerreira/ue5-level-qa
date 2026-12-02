#include "LevelQAModule.h"

#include "LevelQARunner.h"

#include "HAL/IConsoleManager.h"
#include "ToolMenus.h"
#include "UObject/NameTypes.h"

static FAutoConsoleCommandWithWorldAndArgs GLevelQARunCommand(
	TEXT("LevelQA.Run"),
	TEXT("Runs the level QA checks on the current editor level and writes a Markdown report and a log to Saved/LevelQA. Options: --max-texture N --budget N --out DIR"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FLevelQARunner::RunFromConsole));

void FLevelQAModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::Bind(&FLevelQAModule::RegisterMenus));
}

void FLevelQAModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
}

void FLevelQAModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(FName(TEXT("LevelQA")));
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
	if (Menu == nullptr)
	{
		return;
	}

	FToolMenuSection& Section = Menu->FindOrAddSection(TEXT("LevelQA"));
	Section.AddMenuEntry(
		TEXT("LevelQA.Run"),
		FText::FromString(TEXT("Run Level QA")),
		FText::FromString(TEXT("Check the current level for missing collision, broken materials, duplicate assets, draw calls per actor and oversized textures")),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&FLevelQARunner::RunFromMenu)));
}

IMPLEMENT_MODULE(FLevelQAModule, LevelQA)
