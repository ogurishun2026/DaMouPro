// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "Character/DaMouPlayerCharacter.h"
#include "Core/GAS/Abilities/DaMouAbility_Attack.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Combat/GAS/AbilityAttackTest.h"  // 复用 UDaMouTestAttackAbility + UDaMouAbilityAttackTestGE

// 验证 ADaMouPlayerCharacter 的 Input → Ability 桥接路径：
//   - TryActivateAbilityFromInput(Class) → ASC->TryActivateAbilityByClass
//   - 找不到 spec 时返回 false（防御性）
//
// 不验证 EnhancedInputComponent 真按键路径 — 那需要构造 InputAction 资产 + 模拟
// key event，单测代价高。本测覆盖 C++ 入口函数；真按键由 PIE 手动验证。

namespace DaMouPlayerInputTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouPlayerCharacter* Player = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = World->SpawnActor<ADaMouPlayerCharacter>(ADaMouPlayerCharacter::StaticClass(), Params);
			if (!Player) { return false; }

			Player->DispatchBeginPlay();
			return true;
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 注册过的 Ability class → TryActivateAbilityFromInput 返回 true
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouPlayerInputActivatesGrantedAbilityTest,
	"DaMou.Input.PlayerCharacter.ActivatesGrantedAbility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouPlayerInputActivatesGrantedAbilityTest::RunTest(const FString& Parameters)
{
	using namespace DaMouPlayerInputTests;

	FHarness H;
	if (!TestTrue(TEXT("AC-1 harness setup"), H.Setup())) { return false; }

	// 手动 GiveAbility 模拟 BeginPlay DefaultAbilities 已发放
	UAbilitySystemComponent* ASC = H.Player->GetAbilitySystemComponent();
	if (!TestNotNull(TEXT("AC-1 ASC valid"), ASC)) { H.Teardown(); return false; }
	ASC->GiveAbility(FGameplayAbilitySpec(UDaMouTestAttackAbility::StaticClass(), 1, INDEX_NONE, H.Player));

	const bool bOk = H.Player->TryActivateAbilityFromInput(UDaMouTestAttackAbility::StaticClass());
	TestTrue(TEXT("AC-1 已发放的 Ability 可激活"), bOk);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 未发放的 Ability class → 返回 false（不 crash）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouPlayerInputRejectsUngrantedAbilityTest,
	"DaMou.Input.PlayerCharacter.RejectsUngrantedAbility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouPlayerInputRejectsUngrantedAbilityTest::RunTest(const FString& Parameters)
{
	using namespace DaMouPlayerInputTests;

	FHarness H;
	if (!TestTrue(TEXT("AC-2 harness setup"), H.Setup())) { return false; }

	// 不调 GiveAbility 直接 TryActivate
	const bool bOk = H.Player->TryActivateAbilityFromInput(UDaMouTestAttackAbility::StaticClass());
	TestFalse(TEXT("AC-2 未发放的 Ability 拒绝激活"), bOk);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: nullptr 输入 → 返回 false（防御性）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouPlayerInputNullClassReturnsFalseTest,
	"DaMou.Input.PlayerCharacter.NullClassReturnsFalse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouPlayerInputNullClassReturnsFalseTest::RunTest(const FString& Parameters)
{
	using namespace DaMouPlayerInputTests;

	FHarness H;
	if (!TestTrue(TEXT("AC-3 harness setup"), H.Setup())) { return false; }

	const bool bOk = H.Player->TryActivateAbilityFromInput(nullptr);
	TestFalse(TEXT("AC-3 nullptr class 返回 false"), bOk);

	H.Teardown();
	return true;
}
