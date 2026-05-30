// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Dialogue/DaMouDialogueTreeTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Core/Dialogue/DaMouDialogueManagerComponent.h"
#include "Core/Dialogue/DaMouDialogueTypes.h"

#if WITH_EDITOR
#include "DataTableUtils.h"
#endif

// dialogue-system Story-001 对话树测试：节点查找和导航逻辑。

namespace DaMouDialogueTreeTests
{
	// 创建一个内存中的测试 Data Table（使用 CSV 字符串）
	UDataTable* CreateTestDialogueTable(UWorld* World)
	{
#if WITH_EDITOR
		// CSV 格式的对话数据
		constexpr TCHAR CSVData[] = TEXT(
			"NodeID,SpeakerID,DisplayText,Choices,NextNodeID\n"
			"start,Player,\"Hello NPC\",,\"node1\"\n"
			"node1,NPC,\"How are you?\",,\"node2\"\n"
			"node2,Player,\"I'm fine!\",,\"end\"\n"
			"end,NPC,\"Goodbye!\",,\n"
		);

		UDataTable* Table = NewObject<UDataTable>(World);
		if (Table)
		{
			DataTableUtils::CreateTableFromCSVString(Table, CSVData);
		}
		return Table;
#else
		return nullptr;
#endif
	}

	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouDialogueManagerComponent* Comp = nullptr;
		UDaMouDialogueTreeTestListener* Listener = nullptr;
		UDataTable* TestTable = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Owner) { return false; }

			Comp = NewObject<UDaMouDialogueManagerComponent>(Owner);
			Comp->RegisterComponent();

			// 创建测试 Data Table
			TestTable = CreateTestDialogueTable(World);
			Comp->SetDialogueTable(TestTable);

			Listener = NewObject<UDaMouDialogueTreeTestListener>(Owner);
			Comp->OnDialogueNodeChanged.AddDynamic(Listener, &UDaMouDialogueTreeTestListener::HandleNodeChanged);
			Comp->OnDialogueEnded.AddDynamic(Listener, &UDaMouDialogueTreeTestListener::HandleDialogueEnded);
			return true;
		}

		int32 NodeChangedCount() const { return Listener ? Listener->NodeChangedCount : 0; }
		int32 DialogueEndedCount() const { return Listener ? Listener->DialogueEndedCount : 0; }
		FString LastNodeID() const { return Listener ? Listener->LastNodeID : TEXT(""); }

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 对话管理器初始化
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueTreeInitTest,
	"DaMou.Dialogue.Tree.Init",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueTreeInitTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueTreeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestTrue(TEXT("Not in dialogue initially"), !H.Comp->IsInDialogue());
	TestTrue(TEXT("CurrentNodeID is empty initially"), H.Comp->GetCurrentNodeID().IsEmpty());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 开始对话
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueTreeStartTest,
	"DaMou.Dialogue.Tree.Start",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueTreeStartTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueTreeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Comp->StartDialogue(TEXT("start"));

	TestTrue(TEXT("Is in dialogue after StartDialogue"), H.Comp->IsInDialogue());
	TestEqual(TEXT("CurrentNodeID is 'start'"), H.Comp->GetCurrentNodeID(), TEXT("start"));
	TestEqual(TEXT("NodeChanged broadcast once"), H.NodeChangedCount(), 1);
	TestEqual(TEXT("LastNodeID is 'start'"), H.LastNodeID(), TEXT("start"));

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 自动前进（无选项）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueTreeAdvanceTest,
	"DaMou.Dialogue.Tree.Advance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueTreeAdvanceTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueTreeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Comp->StartDialogue(TEXT("start"));
	H.Comp->AdvanceToNext();

	TestEqual(TEXT("CurrentNodeID is 'node1' after advance"), H.Comp->GetCurrentNodeID(), TEXT("node1"));
	TestEqual(TEXT("NodeChanged broadcast twice"), H.NodeChangedCount(), 2);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 结束对话（无下一节点）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueTreeEndTest,
	"DaMou.Dialogue.Tree.End",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueTreeEndTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueTreeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// start -> node1 -> node2 -> end (无 NextNodeID)
	H.Comp->StartDialogue(TEXT("start"));
	H.Comp->AdvanceToNext();  // node1
	H.Comp->AdvanceToNext();  // node2
	H.Comp->AdvanceToNext();  // end

	TestEqual(TEXT("DialogueEnded broadcast"), H.DialogueEndedCount(), 1);
	TestFalse(TEXT("Not in dialogue after end"), H.Comp->IsInDialogue());
	TestTrue(TEXT("CurrentNodeID is empty after end"), H.Comp->GetCurrentNodeID().IsEmpty());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 查找不存在的节点返回 nullptr
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueTreeFindMissingTest,
	"DaMou.Dialogue.Tree.FindMissing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueTreeFindMissingTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueTreeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestTrue(TEXT("FindNode returns nullptr for nonexistent node"), H.Comp->FindNode(TEXT("nonexistent")) == nullptr);
	TestTrue(TEXT("FindNode returns nullptr for empty string"), H.Comp->FindNode(TEXT("")) == nullptr);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6: 多次 Advance 不越界（对话结束后不再触发）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueTreeMultipleAdvanceTest,
	"DaMou.Dialogue.Tree.MultipleAdvance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueTreeMultipleAdvanceTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueTreeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Comp->StartDialogue(TEXT("start"));
	H.Comp->AdvanceToNext();  // start -> node1
	H.Comp->AdvanceToNext();  // node1 -> node2
	H.Comp->AdvanceToNext();  // node2 -> end
	H.Comp->AdvanceToNext();  // end -> dialogue already ended, no change
	H.Comp->AdvanceToNext();  // still ended

	TestEqual(TEXT("DialogueEnded broadcast only once"), H.DialogueEndedCount(), 1);
	TestEqual(TEXT("NodeChanged broadcast 4 times total"), H.NodeChangedCount(), 4);

	H.Teardown();
	return true;
}
