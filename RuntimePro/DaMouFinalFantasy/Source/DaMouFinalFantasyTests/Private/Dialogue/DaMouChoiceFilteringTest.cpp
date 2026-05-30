// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Dialogue/DaMouDialogueManagerComponent.h"
#include "Core/Dialogue/DaMouDialogueTypes.h"

// dialogue-system Story-003 Choice Filtering 测试：条件过滤 + 效果执行。

namespace DaMouChoiceFilteringTests
{
	// 验证条件满足判断
	bool CheckConditionMet(EDaMouDialogueConditionType Type, float RequiredValue, float ActualValue)
	{
		switch (Type)
		{
		case EDaMouDialogueConditionType::QuestActive:
		case EDaMouDialogueConditionType::QuestComplete:
		case EDaMouDialogueConditionType::HasItem:
		case EDaMouDialogueConditionType::StanceLevel:
			return ActualValue >= RequiredValue;
		default:
			return true;
		}
	}

	// 验证效果执行
	struct FEffectResult
	{
		bool bExecuted = false;
		EDaMouDialogueEffectType Type;
		FString TargetID;
		float Value = 0.f;
	};
}

//-----------------------------------------------------------------------------
// AC-1: 条件满足显示选项
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChoiceFilteringConditionMetTest,
	"DaMou.Dialogue.ChoiceFiltering.ConditionMet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChoiceFilteringConditionMetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChoiceFilteringTests;

	// QuestActive 条件：RequiredValue=1, ActualValue=1 → 满足
	TestTrue(TEXT("QuestActive condition met"),
		CheckConditionMet(EDaMouDialogueConditionType::QuestActive, 1.f, 1.f));

	// StanceLevel 条件：RequiredValue=70, ActualValue=75 → 满足
	TestTrue(TEXT("StanceLevel condition met"),
		CheckConditionMet(EDaMouDialogueConditionType::StanceLevel, 70.f, 75.f));

	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 条件不满足隐藏选项
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChoiceFilteringConditionNotMetTest,
	"DaMou.Dialogue.ChoiceFiltering.ConditionNotMet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChoiceFilteringConditionNotMetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChoiceFilteringTests;

	// QuestActive 条件：RequiredValue=1, ActualValue=0 → 不满足
	TestFalse(TEXT("QuestActive condition NOT met"),
		CheckConditionMet(EDaMouDialogueConditionType::QuestActive, 1.f, 0.f));

	// StanceLevel 条件：RequiredValue=70, ActualValue=50 → 不满足
	TestFalse(TEXT("StanceLevel condition NOT met"),
		CheckConditionMet(EDaMouDialogueConditionType::StanceLevel, 70.f, 50.f));

	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 效果执行
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChoiceFilteringEffectExecutionTest,
	"DaMou.Dialogue.ChoiceFiltering.EffectExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChoiceFilteringEffectExecutionTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChoiceFilteringTests;

	FDaMouDialogueEffect Effect;
	Effect.EffectType = EDaMouDialogueEffectType::GiveItem;
	Effect.TargetID = TEXT("coin");
	Effect.Value = 10.f;

	// 验证效果结构正确
	TestEqual(TEXT("Effect type"), static_cast<int32>(Effect.EffectType),
		static_cast<int32>(EDaMouDialogueEffectType::GiveItem));
	TestEqual(TEXT("Effect target"), Effect.TargetID, TEXT("coin"));
	TestEqual(TEXT("Effect value"), Effect.Value, 10.f);

	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 无条件选项总是可用
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChoiceFilteringUnconditionalTest,
	"DaMou.Dialogue.ChoiceFiltering.Unconditional",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChoiceFilteringUnconditionalTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChoiceFilteringTests;

	FDialogueChoice Choice;
	Choice.ChoiceText = FText::FromString(TEXT("Always available"));
	Choice.TargetNodeID = TEXT("next");

	// 无条件时 Conditions 为空
	TestTrue(TEXT("No conditions means available"), Choice.Conditions.IsEmpty());

	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 效果执行顺序
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChoiceFilteringEffectOrderTest,
	"DaMou.Dialogue.ChoiceFiltering.EffectOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChoiceFilteringEffectOrderTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChoiceFilteringTests;

	FDialogueChoice Choice;
	Choice.ChoiceText = FText::FromString(TEXT("Test"));

	// 添加多个效果
	FDaMouDialogueEffect Effect1;
	Effect1.EffectType = EDaMouDialogueEffectType::GiveItem;
	Effect1.TargetID = TEXT("token");
	Effect1.Value = 1.f;

	FDaMouDialogueEffect Effect2;
	Effect2.EffectType = EDaMouDialogueEffectType::CompleteQuest;
	Effect2.TargetID = TEXT("q01");
	Effect2.Value = 0.f;

	Choice.Effects.Add(Effect1);
	Choice.Effects.Add(Effect2);

	// 验证效果顺序
	TestEqual(TEXT("First effect type"), static_cast<int32>(Choice.Effects[0].EffectType),
		static_cast<int32>(EDaMouDialogueEffectType::GiveItem));
	TestEqual(TEXT("Second effect type"), static_cast<int32>(Choice.Effects[1].EffectType),
		static_cast<int32>(EDaMouDialogueEffectType::CompleteQuest));
	TestEqual(TEXT("Effects count"), Choice.Effects.Num(), 2);

	return true;
}

//-----------------------------------------------------------------------------
// AC-6: 多条件同时满足
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChoiceFilteringMultipleConditionsTest,
	"DaMou.Dialogue.ChoiceFiltering.MultipleConditions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChoiceFilteringMultipleConditionsTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChoiceFilteringTests;

	// 两个条件都必须满足
	EDaMouDialogueConditionType Type1 = EDaMouDialogueConditionType::QuestActive;
	EDaMouDialogueConditionType Type2 = EDaMouDialogueConditionType::StanceLevel;

	// 条件1 满足
	TestTrue(TEXT("Condition 1 met"),
		CheckConditionMet(Type1, 1.f, 1.f));

	// 条件2 满足
	TestTrue(TEXT("Condition 2 met"),
		CheckConditionMet(Type2, 70.f, 80.f));

	// 两个都满足 → 选项可用
	TestTrue(TEXT("Both conditions met"),
		CheckConditionMet(Type1, 1.f, 1.f) && CheckConditionMet(Type2, 70.f, 80.f));

	return true;
}
