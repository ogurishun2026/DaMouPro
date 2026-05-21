# ADR-0014: GAS (Gameplay Abilities) Backbone

> **Status**: Accepted
> **Date**: 2026-05-20
> **Author**: Claude Code (with ogurishun)
> **Domain**: Combat / Progression

---

## Context

`底层架构设计文档/2026-05-14-da-mou-arpg-architecture-draft.md` 已确认本项目
战斗/成长框架使用 **GAS（GameplayAbilities Plugin）**。但具体落点未定：

- AttributeSet 派生策略（一个总表 vs 多个细分）
- Ability 派生约定（蓝图派生 vs C++ 派生）
- GameplayEffect 用法（Instant vs Duration vs Infinite）
- GameplayTag 命名空间
- Prediction 边界（单机优先，但未来不堵轻联机）
- 与 ADR-0007 纯函数 DamageCalc 的协作

GAS 是 UE 内置 Plugin，主要 API 在训练数据内，UE 5.7 行为需原型验证（见
`architecture.md` §1 Engine Knowledge Gap）。

---

## Decision

### 1. GAS 作为战斗/成长的**唯一**主干

- 角色属性（Health/Stamina/Defense/Attack）→ `UDaMouAttributeSet` 派生
- 主动技能（普攻、弹反、招式、闪避）→ `UGameplayAbility` 派生
- 状态效果（中毒、霸体、受击硬直）→ `UGameplayEffect`（Duration / Periodic / Infinite）
- 受击/暴露/状态标签 → `FGameplayTag`（`State.*` / `Damage.*` / `Status.*`）

### 2. AttributeSet 派生策略

**一个总 AttributeSet（`UDaMouAttributeSet`）**，覆盖：

- 当前/最大：Health, Stamina, StanceGauge
- 战斗属性：AttackPower, Defense, CritRate, CritMultiplier
- Meta 属性：IncomingDamage（仅用于 PreAttributeChange 计算）

理由：

- 项目规模中等，6-10 个核心属性不需要拆多个 AttributeSet
- 多 AttributeSet 反而增加 ASC 注册成本和初始化复杂度
- 未来需要按角色/职业差异化时，再用 `bAddedToSelfInitially` + 选择性挂载

### 3. Ability 派生约定

- **基类 C++**：每类 Ability 出一个 C++ 基类（`UDaMouAbility_Attack` / `UDaMouAbility_Parry`）
- **具体派生蓝图**：单个招式的数值/动画/Cue 通过蓝图派生配置
- **绝不在蓝图里写帧判定逻辑**：所有时机判定（弹反窗口、buffer）走 C++ + AnimNotify

### 4. GameplayEffect 用法

| 用途 | Effect 类型 | 例子 |
|---|---|---|
| 即时伤害 | Instant | `GE_Damage_Physical` |
| 持续 DoT | Duration + Periodic | `GE_Status_Poison`（每秒 -5 HP，持续 10s） |
| 永久 buff | Infinite | `GE_Equipment_Sword`（+10 AttackPower 持续装备） |
| 状态标记 | Duration（仅 Tag，无数值） | `GE_State_Stunned`（持续 0.5s 挂 State.Stunned tag） |

### 5. GameplayTag 命名空间

```
State.InCombat           # 战斗中
State.Dialogue           # 对话中
State.Stunned            # 受击硬直
State.Invulnerable       # 无敌（i-frame）
State.Parrying           # 弹反窗口中

Damage.Type.Physical
Damage.Type.Parry
Damage.Type.Critical

Ability.Attack.Light
Ability.Attack.Heavy
Ability.Parry
Ability.Dodge

Status.Bleeding
Status.Poisoned
Status.Buff.AttackUp

Input.Action.Attack      # （可选）和 Enhanced Input 桥接
```

Tag 集中在 `DaMouCore/Public/Foundation/DaMouGameplayTags.h` 声明，避免散落。

> **2026-05-21 落地说明**：当前阶段所有使用方都在 Combat 模块，集中表暂存
> `DaMouCombat/Public/Foundation/DaMouCombatTags.h`，避免 Core 持有不存在的
> 下游引用。当首个非 Combat 模块（UI/Narrative/AI/World）需要引用 GameplayTag
> 时，整体平迁到 DaMouCore 的 `DaMouGameplayTags.h`。

### 6. Prediction 边界

**当前阶段（单机）**：所有 Ability `bIsLocallyExecutable = true`，不开 Prediction。

**未来轻联机时**：

- 移动/输入 Ability → `Predicted`（客户端预测）
- 伤害结算 Ability → `ServerInitiated`（服务器权威）
- 状态效果 → 服务器决定，客户端复制

不在本 ADR 解决 Prediction 细节，留待 ADR-0020+（联机相关）。

### 7. 与 ADR-0007 纯函数 DamageCalc 的协作

GAS 的 ExecutionCalculation / ModifierMagnitude 内部调 ADR-0007 的纯函数：

```cpp
// DaMouCombat/Private/GAS/Calculations/DamageExecution.cpp
void UDaMouDamageExecution::Execute_Implementation(
    const FGameplayEffectCustomExecutionParameters& Params,
    FGameplayEffectCustomExecutionOutput& Output) const
{
    // 1. 从 GAS 上下文取 AttackPower / Defense / CritRate
    float AttackPower = ...;
    float Defense = ...;

    // 2. 调纯函数（ADR-0007 公式）
    FDaMouDamageRequest Req{AttackPower, Defense, EDamageType::Physical};
    FDaMouDamageResult Res = DaMouDamageCalc::Calculate(Req);  // 来自 DaMouCombat/Foundation

    // 3. 把结果写回 IncomingDamage Meta Attribute
    Output.AddOutputModifier(FGameplayModifierEvaluatedData(
        UDaMouAttributeSet::GetIncomingDamageAttribute(),
        EGameplayModOp::Additive,
        Res.FinalDamage));
}
```

**关键**：纯函数（DamageCalc）放 `DaMouCombat/Foundation/`，无 GAS 依赖；
GAS Execution 放 `DaMouCombat/Core/GAS/Calculations/`，依赖 Foundation + GAS plugin。
ADR-0007 的可测试性不受影响。

### 8. 与 Facade 的协作（ADR-0012）

上层（UI / AI / Narrative）**不直接接触 GAS API**，统一走 `UCombatFacade`：

```cpp
// 上层
CombatFacade->ApplyDamage(Target, Request);   // 不接触 ASC / GE / Spec

// CombatFacade 内部
auto* ASC = Target->FindComponentByClass<UAbilitySystemComponent>();
auto Spec = ASC->MakeOutgoingSpec(GE_Damage_Physical, Level, Context);
// 把 Request.AttackPower 写到 Spec.DataMap...
ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
```

这是 Facade 隔离 UE/GAS 细节的标准模式。

---

## Module Placement

```
DaMouCombat/
  Public/
    Foundation/
      DaMouDamageCalc.h          ← 纯函数（ADR-0007）
      DaMouCombatTypes.h         ← FDaMouDamageRequest/Result
    Core/
      GAS/
        DaMouAttributeSet.h      ← 一个总 AttributeSet
        DaMouAbilitySystem.h     ← Helpers
        Abilities/
          DaMouAbility_Attack.h
          DaMouAbility_Parry.h
          DaMouAbility_Dodge.h
        Calculations/
          DaMouDamageExecution.h ← GE Execution，调 Foundation/DamageCalc
        Effects/                  ← GE 资产用蓝图配，C++ 提供基类
    Feature/
      CombatFacadeImpl.h          ← 实现 DaMouCore 暴露的 UCombatFacade 接口
```

---

## .uproject Plugin 启用

```json
"Plugins": [
  { "Name": "GameplayAbilities", "Enabled": true },
  ...
]
```

`DaMouCombat.Build.cs`：

```cs
PublicDependencyModuleNames.AddRange(new[] {
    "Core", "CoreUObject", "Engine",
    "GameplayAbilities", "GameplayTags", "GameplayTasks",
    "DaMouCore"
});
```

---

## Consequences

### 正面

- 战斗/成长统一在 GAS：Tag、Effect、Ability 三件套覆盖 80% 战斗系统需求
- 与 UE 生态对齐：Niagara、AnimGraph、AnimMontage 都有 GAS-friendly API
- Prediction 框架未来直接可用，不堵联机化
- Facade 隔离让上层不感知 GAS 细节

### 负面

- GAS 学习曲线陡，第一次使用需要原型阶段
- Editor 工作流稍重（GE 蓝图、Tag 表、AttributeSet 反射）
- AttributeSet 序列化进存档需要 SaveFacade 显式拷贝（不能直接序列化 ASC）

### 中性

- 不在本 ADR 决定具体 Ability 数量/形态，留待 ADR-002x（Combat 系统层）
- 不在本 ADR 决定 Niagara/Cue 协作，留待 ADR-002x（VFX/Audio）

---

## Alternatives Considered

### Alt 1：自研 AttributeComponent + 自研技能系统

**否决理由**：

- GAS 是 UE 提供的成熟方案，社区案例多
- Replication / Prediction / Cue 自己造代价高
- 项目目标包括"未来轻联机"，自研基本等于堵死这条路

### Alt 2：StateMachine + 自定义 Effect 系统（不用 GAS）

**否决理由**：

- ADR-0013 的 FSM 适合粗粒度业务流，不适合"每秒挂多个 GE"细粒度
- Tag-based 状态查询是 GAS 的杀手锏，自研要重做

### Alt 3：纯蓝图 GAS（不写 C++ Ability 基类）

**否决理由**：

- 帧精度判定必须 C++
- 蓝图 GAS 调试和单元测试都做不到

---

## Risks & Mitigations

| 风险 | Mitigation |
|---|---|
| AttributeSet replication 在 UE 5.7 有 break change | 实现前跑原型，验证 GetLifetimeReplicatedProps 行为 |
| GE Execution 在 PIE 与 Standalone 行为差异 | 双 build target 都跑测试 |
| Tag 命名漂移 | 集中在 `DaMouGameplayTags.h`，PR review 必看 |
| Combat Ability 在蓝图里被改坏数值 | 数值改通过 DataTable 注入到 C++ Ability，蓝图不直接编辑 |

---

## Open Items

- AttributeSet 是否要按角色拆（玩家 vs 敌人）：暂不拆，敌人复用同一套
- AbilitySystemComponent 挂在 Character 还是 PlayerState：暂挂 Character，未来联机时再评估
- GE Magnitude 用 ScalableFloat 还是 SetByCaller：默认 SetByCaller（更灵活）
- Cue 系统是否启用：是，但 Cue 资产放 Content/，C++ 只 trigger

---

## References

- ADR-0007 — Damage Calculation（纯函数公式，GAS Execution 内部调）
- ADR-0011 — Module Layout（GAS 主体在 DaMouCombat）
- ADR-0012 — Facade Layer（上层只接触 UCombatFacade）
- ADR-0013 — StateMachine Kernel（粗粒度业务流；GAS Tag 是细粒度状态）
- Epic GAS 官方文档 — `https://dev.epicgames.com/documentation/en-us/unreal-engine/gameplay-ability-system`
