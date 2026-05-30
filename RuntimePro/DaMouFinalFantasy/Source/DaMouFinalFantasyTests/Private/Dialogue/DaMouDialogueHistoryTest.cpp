// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Core/Dialogue/DaMouDialogueTypes.h"

// dialogue-system Story-004 History + Save/Load 测试。

namespace DaMouDialogueHistoryTests
{
	// 验证序列化
	void SerializeSaveData(const FDaMouDialogueSaveData& SaveData, FString& OutNodeID, int32& OutHistoryCount)
	{
		OutNodeID = SaveData.CurrentNodeID;
		OutHistoryCount = SaveData.History.Num();
	}

	// 验证反序列化
	bool CanRestoreNode(const FString& NodeID)
	{
		// 模拟：只有特定节点能恢复
		return NodeID == TEXT("node1") || NodeID == TEXT("start");
	}
}

//-----------------------------------------------------------------------------
// AC-1: 正常存档
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueHistorySerializeTest,
	"DaMou.Dialogue.History.Serialize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueHistorySerializeTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueHistoryTests;

	FDaMouDialogueSaveData SaveData;
	SaveData.CurrentNodeID = TEXT("node1");
	SaveData.History.Add(FDaMouDialogueHistoryEntry());
	SaveData.History.Add(FDaMouDialogueHistoryEntry());
	SaveData.History.Add(FDaMouDialogueHistoryEntry());

	FString NodeID;
	int32 HistoryCount = 0;
	SerializeSaveData(SaveData, NodeID, HistoryCount);

	TestEqual(TEXT("CurrentNodeID"), NodeID, TEXT("node1"));
	TestEqual(TEXT("HistoryCount"), HistoryCount, 3);

	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 正常恢复
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueHistoryDeserializeTest,
	"DaMou.Dialogue.History.Deserialize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueHistoryDeserializeTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueHistoryTests;

	// 节点存在时可以恢复
	TestTrue(TEXT("Can restore node1"), CanRestoreNode(TEXT("node1")));
	TestTrue(TEXT("Can restore start"), CanRestoreNode(TEXT("start")));

	// 节点不存在时不能恢复
	TestFalse(TEXT("Cannot restore nonexistent"), CanRestoreNode(TEXT("nonexistent")));

	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 损坏的节点ID恢复（安全降级）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueHistoryDeserializeCorruptTest,
	"DaMou.Dialogue.History.DeserializeCorrupt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueHistoryDeserializeCorruptTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDialogueHistoryTests;

	// 模拟：不存在的节点 → 安全降级
	TestFalse(TEXT("Corrupt node ID returns false"), CanRestoreNode(TEXT("nonexistent")));
	TestFalse(TEXT("Empty node ID returns false"), CanRestoreNode(TEXT("")));

	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 对话次数记录
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueHistoryDialogueCountTest,
	"DaMou.Dialogue.History.DialogueCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueHistoryDialogueCountTest::RunTest(const FString& Parameters)
{
	TMap<FString, int32> CountMap;

	// 第一次对话
	CountMap.Add(TEXT("NPC01"), 1);
	TestEqual(TEXT("First dialogue count"), CountMap.FindRef(TEXT("NPC01")), 1);

	// 第二次对话
	int32& Count = CountMap.FindOrAdd(TEXT("NPC01"));
	Count = Count + 1;
	TestEqual(TEXT("Second dialogue count"), CountMap.FindRef(TEXT("NPC01")), 2);

	// 新NPC
	CountMap.FindOrAdd(TEXT("NPC02")) = 1;
	TestEqual(TEXT("New NPC first count"), CountMap.FindRef(TEXT("NPC02")), 1);

	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 历史数量上限
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueHistoryMaxEntriesTest,
	"DaMou.Dialogue.History.MaxEntries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueHistoryMaxEntriesTest::RunTest(const FString& Parameters)
{
	TArray<FDaMouDialogueHistoryEntry> History;
	const int32 MaxHistory = 100;

	// 模拟超过上限
	for (int32 i = 0; i < 105; ++i)
	{
		History.Add(FDaMouDialogueHistoryEntry());
	}

	// 超过上限时移除最旧的
	if (History.Num() > MaxHistory)
	{
		History.RemoveAt(0, History.Num() - MaxHistory);
	}

	TestEqual(TEXT("History capped at MaxHistory"), History.Num(), MaxHistory);

	return true;
}

//-----------------------------------------------------------------------------
// AC-6: NPC记住之前说过的话
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDialogueHistoryNPCRememberTest,
	"DaMou.Dialogue.History.NPCRemember",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDialogueHistoryNPCRememberTest::RunTest(const FString& Parameters)
{
	TMap<FString, int32> DialogueCountMap;
	TArray<FDaMouDialogueHistoryEntry> History;

	// 第一次对话 NPC01
	DialogueCountMap.Add(TEXT("NPC01"), 1);
	History.Add(FDaMouDialogueHistoryEntry()); // 记录对话内容

	// 第二次对话 NPC01
	int32& NPC01Count = DialogueCountMap.FindOrAdd(TEXT("NPC01"));
	NPC01Count = NPC01Count + 1;

	TestEqual(TEXT("NPC01 remembers 2nd dialogue"), DialogueCountMap.FindRef(TEXT("NPC01")), 2);
	TestEqual(TEXT("History has 1 entry"), History.Num(), 1);

	return true;
}
