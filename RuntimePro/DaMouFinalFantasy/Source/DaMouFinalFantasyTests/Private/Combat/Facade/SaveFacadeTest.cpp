// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Feature/Facade/DaMouSaveFacade.h"

// UDaMouSaveFacade Capture/Restore 集成测试。
// 验证 AttributeSet 数据与 FDaMouCharacterSaveSnapshot 双向往返一致。

namespace DaMouSaveFacadeTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouEnemyCharacter* Char = nullptr;
		UDaMouAttributeSet* Set = nullptr;
		UDaMouSaveFacade* Facade = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Char = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			if (!Char) { return false; }
			Char->DispatchBeginPlay();
			Set = Char->GetAttributeSet();
			if (!Set) { return false; }

			Facade = NewObject<UDaMouSaveFacade>(World);
			Facade->Initialize();
			return true;
		}

		void Teardown()
		{
			if (Facade && Facade->IsValidLowLevel()) { Facade->Shutdown(); }
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: Capture 抓到当前 AttributeSet 的所有 6 个字段
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouSaveFacadeCaptureTest,
	"DaMou.Combat.SaveFacade.Capture",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouSaveFacadeCaptureTest::RunTest(const FString& Parameters)
{
	using namespace DaMouSaveFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 改一些值让快照可识别
	H.Set->InitMaxHealth(200.f);
	H.Set->InitHealth(150.f);
	H.Set->InitAttackPower(42.f);
	H.Set->InitDefense(33.f);
	H.Set->InitCritRate(0.7f);
	H.Set->InitCritMultiplier(2.5f);

	FDaMouCharacterSaveSnapshot Snap;
	const bool bOk = H.Facade->CaptureCharacterSnapshot(H.Char, Snap);
	TestTrue(TEXT("AC-1 Capture 返回 true"), bOk);

	TestEqual(TEXT("AC-1 Health 同步"), Snap.Health, 150.f);
	TestEqual(TEXT("AC-1 MaxHealth 同步"), Snap.MaxHealth, 200.f);
	TestEqual(TEXT("AC-1 AttackPower 同步"), Snap.AttackPower, 42.f);
	TestEqual(TEXT("AC-1 Defense 同步"), Snap.Defense, 33.f);
	TestEqual(TEXT("AC-1 CritRate 同步"), Snap.CritRate, 0.7f);
	TestEqual(TEXT("AC-1 CritMultiplier 同步"), Snap.CritMultiplier, 2.5f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Restore 写回 AttributeSet — 双向往返一致
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouSaveFacadeRestoreTest,
	"DaMou.Combat.SaveFacade.Restore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouSaveFacadeRestoreTest::RunTest(const FString& Parameters)
{
	using namespace DaMouSaveFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 现状：默认值
	FDaMouCharacterSaveSnapshot Saved;
	Saved.Health         = 88.f;
	Saved.MaxHealth      = 200.f;
	Saved.AttackPower    = 30.f;
	Saved.Defense        = 50.f;
	Saved.CritRate       = 0.4f;
	Saved.CritMultiplier = 3.f;

	const bool bOk = H.Facade->RestoreCharacterSnapshot(H.Char, Saved);
	TestTrue(TEXT("AC-2 Restore 返回 true"), bOk);

	TestEqual(TEXT("AC-2 Health 写回"),      H.Set->GetHealth(),         88.f);
	TestEqual(TEXT("AC-2 MaxHealth 写回"),   H.Set->GetMaxHealth(),      200.f);
	TestEqual(TEXT("AC-2 AttackPower 写回"), H.Set->GetAttackPower(),    30.f);
	TestEqual(TEXT("AC-2 Defense 写回"),     H.Set->GetDefense(),        50.f);
	TestEqual(TEXT("AC-2 CritRate 写回"),    H.Set->GetCritRate(),       0.4f);
	TestEqual(TEXT("AC-2 CritMultiplier"),   H.Set->GetCritMultiplier(), 3.f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: Capture → Restore 双向往返保 AttributeSet 完整一致（roundtrip）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouSaveFacadeRoundtripTest,
	"DaMou.Combat.SaveFacade.Roundtrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouSaveFacadeRoundtripTest::RunTest(const FString& Parameters)
{
	using namespace DaMouSaveFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Set->InitMaxHealth(500.f);
	H.Set->InitHealth(123.f);
	H.Set->InitAttackPower(77.f);
	H.Set->InitDefense(11.f);
	H.Set->InitCritRate(0.25f);
	H.Set->InitCritMultiplier(4.f);

	FDaMouCharacterSaveSnapshot Snap;
	H.Facade->CaptureCharacterSnapshot(H.Char, Snap);

	// 改坏当前值
	H.Set->InitHealth(1.f);
	H.Set->InitAttackPower(0.f);
	H.Set->InitCritRate(0.f);

	// Restore 后应回到 Capture 时刻
	H.Facade->RestoreCharacterSnapshot(H.Char, Snap);
	TestEqual(TEXT("AC-3 Health"),         H.Set->GetHealth(),         123.f);
	TestEqual(TEXT("AC-3 AttackPower"),    H.Set->GetAttackPower(),    77.f);
	TestEqual(TEXT("AC-3 CritRate"),       H.Set->GetCritRate(),       0.25f);
	TestEqual(TEXT("AC-3 CritMultiplier"), H.Set->GetCritMultiplier(), 4.f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Restore 通过 PreAttributeChange clamp 防止越界
//   写入 Health=999 但 MaxHealth=100 → Health 应 clamp 到 100
//   写入 CritRate=2.5 → clamp 到 1.0
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouSaveFacadeClampTest,
	"DaMou.Combat.SaveFacade.RestoreRespectsClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouSaveFacadeClampTest::RunTest(const FString& Parameters)
{
	using namespace DaMouSaveFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FDaMouCharacterSaveSnapshot Snap;
	Snap.MaxHealth      = 100.f;
	Snap.Health         = 999.f;   // 应 clamp 到 MaxHealth=100
	Snap.AttackPower    = -5.f;    // 应 clamp 到 0
	Snap.Defense        = -10.f;   // 应 clamp 到 0
	Snap.CritRate       = 2.5f;    // 应 clamp 到 1.0
	Snap.CritMultiplier = 99.f;    // 应 clamp 到 5.0

	H.Facade->RestoreCharacterSnapshot(H.Char, Snap);
	TestEqual(TEXT("AC-4 Health clamp 到 MaxHealth=100"), H.Set->GetHealth(),         100.f);
	TestEqual(TEXT("AC-4 AttackPower clamp 0"),           H.Set->GetAttackPower(),    0.f);
	TestEqual(TEXT("AC-4 Defense clamp 0"),               H.Set->GetDefense(),        0.f);
	TestEqual(TEXT("AC-4 CritRate clamp 1.0"),            H.Set->GetCritRate(),       1.f);
	TestEqual(TEXT("AC-4 CritMultiplier clamp 5.0"),      H.Set->GetCritMultiplier(), 5.f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: null target 防御 — Capture 返回 false + 默认 snapshot
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouSaveFacadeNullTargetTest,
	"DaMou.Combat.SaveFacade.NullTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouSaveFacadeNullTargetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouSaveFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FDaMouCharacterSaveSnapshot Snap;
	Snap.Health = 999.f;  // 故意填非默认值，验证失败时被重置
	const bool bOk = H.Facade->CaptureCharacterSnapshot(nullptr, Snap);
	TestFalse(TEXT("AC-5 null target Capture=false"), bOk);
	TestEqual(TEXT("AC-5 失败时 OutSnapshot 被重置为默认（Health=100）"),
		Snap.Health, 100.f);

	const bool bRestoreOk = H.Facade->RestoreCharacterSnapshot(nullptr, FDaMouCharacterSaveSnapshot{});
	TestFalse(TEXT("AC-5 null target Restore=false"), bRestoreOk);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6（audit I-4）: Restore 顺序敏感 — MaxHealth 必须在 Health 之前 Restore
//   构造：当前 MaxHealth=100, Health=50；Snap.MaxHealth=200, Snap.Health=180
//   正确顺序（先 Max 后 Health）：Max→200 → Health 写 180 时 clamp 上限是 200 ✓
//   错误顺序（先 Health 后 Max）：Health=180 写入时 Max 仍为 100，被 clamp 到 100
//
//   本 AC 验证实现走的是正确顺序：Snap.Health=180 应完整保留，不被 clamp。
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouSaveFacadeRestoreOrderTest,
	"DaMou.Combat.SaveFacade.RestoreOrderSensitive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouSaveFacadeRestoreOrderTest::RunTest(const FString& Parameters)
{
	using namespace DaMouSaveFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 当前 MaxHealth=100（Setup 走默认）
	H.Set->InitMaxHealth(100.f);
	H.Set->InitHealth(50.f);

	// Snap 要求把 MaxHealth 提到 200、Health 提到 180
	FDaMouCharacterSaveSnapshot Snap;
	Snap.MaxHealth = 200.f;
	Snap.Health    = 180.f;
	H.Facade->RestoreCharacterSnapshot(H.Char, Snap);

	// 如果顺序正确：Health=180（< MaxHealth=200，clamp 不触发）
	// 如果顺序错误：Health 写入时 Max 仍为 100 → 被 clamp 到 100
	TestEqual(TEXT("AC-6 Health=180 完整保留（证明先 Restore MaxHealth）"),
		H.Set->GetHealth(), 180.f);
	TestEqual(TEXT("AC-6 MaxHealth=200"), H.Set->GetMaxHealth(), 200.f);

	H.Teardown();
	return true;
}
