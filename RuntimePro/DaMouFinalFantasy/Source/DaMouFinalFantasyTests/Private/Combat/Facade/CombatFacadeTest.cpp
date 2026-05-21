// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Feature/Facade/CombatFacade.h"

// CombatFacade（ADR-0012 §8 + ADR-0014 §8）集成测试。
// 验证上层不接触 ASC/GE 也能 ApplyDamage / 查询 IsAlive / GetHealthPct。
// audit B-1 修法后 Facade 走 Foundation 纯函数路径，不依赖 GE class。

namespace DaMouCombatFacadeTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouEnemyCharacter* Target = nullptr;
		UDaMouAttributeSet* TargetSet = nullptr;
		UCombatFacade* Facade = nullptr;

		bool Setup(float Hp = 100.f, float Def = 0.f)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Target = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			if (!Target) { return false; }
			Target->DispatchBeginPlay();

			TargetSet = Target->GetAttributeSet();
			if (!TargetSet) { return false; }
			TargetSet->InitMaxHealth(Hp);
			TargetSet->InitHealth(Hp);
			TargetSet->InitDefense(Def);

			Facade = NewObject<UCombatFacade>(World);
			Facade->Initialize();
			return true;
		}

		void Teardown()
		{
			if (Facade) { Facade->Shutdown(); Facade = nullptr; }
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: ApplyDamage Happy Path — Atk=50, Def=0, Hp=100 → 100→50
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCombatFacadeApplyDamageTest,
	"DaMou.Combat.Facade.ApplyDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCombatFacadeApplyDamageTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCombatFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FDaMouDamageRequest Req;
	Req.AttackPower = 50.f;
	const bool bOk = H.Facade->ApplyDamage(H.Target, Req);
	TestTrue(TEXT("AC-1 ApplyDamage 返回 true"), bOk);
	TestEqual(TEXT("AC-1 Health 100→50"), H.TargetSet->GetHealth(), 50.f, 0.01f);
	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Target=null 返回 false
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCombatFacadeNullTargetTest,
	"DaMou.Combat.Facade.NullTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCombatFacadeNullTargetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCombatFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FDaMouDamageRequest Req;
	Req.AttackPower = 50.f;
	const bool bOk = H.Facade->ApplyDamage(nullptr, Req);
	TestFalse(TEXT("AC-2 null target 返回 false"), bOk);
	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: AttackPower <= 0 返回 false（不修改 Health）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCombatFacadeNonPositiveAtkTest,
	"DaMou.Combat.Facade.NonPositiveAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCombatFacadeNonPositiveAtkTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCombatFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FDaMouDamageRequest Req;
	Req.AttackPower = 0.f;
	const bool bOk = H.Facade->ApplyDamage(H.Target, Req);
	TestFalse(TEXT("AC-3 AttackPower=0 返回 false"), bOk);
	TestEqual(TEXT("AC-3 Target Health 不变"), H.TargetSet->GetHealth(), 100.f, 0.01f);
	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: bIsParry + ParryMul=2.5 → 走弹反路径，伤害 × 2.5
//   HP=1000, Atk=50, ParryMul=2.5 → 125 伤害 → HP 1000→875
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCombatFacadeParryRequestTest,
	"DaMou.Combat.Facade.ParryRequest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCombatFacadeParryRequestTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCombatFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(1000.f, 0.f))) { return false; }

	FDaMouDamageRequest Req;
	Req.AttackPower     = 50.f;
	Req.bIsParry        = true;
	Req.ParryMultiplier = 2.5f;
	H.Facade->ApplyDamage(H.Target, Req);

	TestEqual(TEXT("AC-4 弹反伤害 = 50 × 2.5 = 125"),
		H.TargetSet->GetHealth(), 875.f, 0.5f);
	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: IsAlive + GetHealthPct 查询
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCombatFacadeQueriesTest,
	"DaMou.Combat.Facade.Queries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCombatFacadeQueriesTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCombatFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(100.f, 0.f))) { return false; }

	TestTrue(TEXT("AC-5 Setup 后 IsAlive=true"), H.Facade->IsAlive(H.Target));
	TestEqual(TEXT("AC-5 Setup 后 HealthPct=1.0"),
		H.Facade->GetHealthPct(H.Target), 1.f, 0.01f);

	FDaMouDamageRequest Req;
	Req.AttackPower = 50.f;
	H.Facade->ApplyDamage(H.Target, Req);
	TestEqual(TEXT("AC-5 半血后 HealthPct=0.5"),
		H.Facade->GetHealthPct(H.Target), 0.5f, 0.01f);
	TestTrue(TEXT("AC-5 半血仍 IsAlive=true"), H.Facade->IsAlive(H.Target));

	// 200 伤害 clamp 到 0
	FDaMouDamageRequest LethalReq;
	LethalReq.AttackPower = 200.f;
	H.Facade->ApplyDamage(H.Target, LethalReq);
	TestFalse(TEXT("AC-5 HP=0 后 IsAlive=false"), H.Facade->IsAlive(H.Target));
	TestEqual(TEXT("AC-5 HP=0 后 HealthPct=0"),
		H.Facade->GetHealthPct(H.Target), 0.f, 0.01f);

	// null target 查询防御
	TestFalse(TEXT("AC-5 null target IsAlive=false"), H.Facade->IsAlive(nullptr));
	TestEqual(TEXT("AC-5 null target HealthPct=0"), H.Facade->GetHealthPct(nullptr), 0.f, 0.01f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6（audit B-1 修法验证）：Target 设 CritRate=1, CritMul=5，但 Facade 路径
// 不读 Crit 属性 → 伤害 = Base × DefMul，不放大
//   HP=1000, Atk=50, Def=0, Target.CritRate=1, Target.CritMul=5
//   Facade 路径预期 50；如果错走 capture 会读到 Target.CritRate=1 → 250
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCombatFacadeCritIsolationTest,
	"DaMou.Combat.Facade.CritIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCombatFacadeCritIsolationTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCombatFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(1000.f, 0.f))) { return false; }

	// Target 自带必暴击属性（模拟意外配置）
	H.TargetSet->InitCritRate(1.f);
	H.TargetSet->InitCritMultiplier(5.f);

	FDaMouDamageRequest Req;
	Req.AttackPower = 50.f;
	H.Facade->ApplyDamage(H.Target, Req);

	// Facade 路径不应触发暴击：HP 1000-50=950（而非 1000-250=750）
	TestEqual(TEXT("AC-6 Facade 路径绕过暴击：HP 1000→950"),
		H.TargetSet->GetHealth(), 950.f, 0.5f);
	H.Teardown();
	return true;
}
