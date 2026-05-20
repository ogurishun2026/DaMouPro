# Control Manifest

> **Engine**: Unreal Engine 5.7.4
> **Last Updated**: 2026-05-20
> **Manifest Version**: 2026-05-20
> **ADRs Covered**: ADR-0001 through ADR-0014
> **Status**: Active — regenerate with `/create-control-manifest update` when ADRs change

`Manifest Version` is the date this manifest was generated. Story files embed
this date when created. `/story-readiness` compares a story's embedded version
to this field to detect stories written against stale rules. Always matches
`Last Updated` — they are the same date, serving different consumers.

This manifest is a programmer's quick-reference extracted from all Accepted ADRs,
technical preferences, and engine reference docs. For the reasoning behind each
rule, see the referenced ADR.

---

## Foundation Layer Rules

*Applies to: scene management, event architecture, save/load, engine initialisation*

### Required Patterns

- **Enhanced Input System + IMC Priority Architecture** — source: ADR-0001
  所有输入通过 `UEnhancedInputComponent` 和 `UInputAction` 管理，IMC优先级：MenuContext > DialogueContext > CombatContext > ExplorationContext

- **JSON + Zstd Save Format** — source: ADR-0002
  存档使用JSON明文格式，≥1MB时Zstd压缩，CRC64校验存档完整性

- **Animation Notify State + Frame-Rate Independent Timestamps** — source: ADR-0003
  弹反窗口通过AnimNotifyState在动画中放置，基于`World->GetTimeSeconds()`而非帧数做判定

### Forbidden Approaches

- **Never use Legacy Input System** — Legacy Input不支持动态切换和输入修饰符，无法满足动作游戏需求 — source: ADR-0001

- **Never use Binary save format without compression** — 二进制格式调试困难，跨版本兼容性差，Demo阶段不需要Binary性能优势 — source: ADR-0002

### Performance Guardrails

- **Save System**: max 2s for QuickSave, max 5s for ManualSave — source: ADR-0002

---

## Core Layer Rules

*Applies to: core gameplay loop, main player systems, physics, collision*

### Required Patterns

- **Pure Function Damage Calculation (Stateless)** — source: ADR-0007
  所有伤害计算公式为纯函数，无内部状态，便于测试和平衡调优。公式：`BaseDamage = AttackPower * (1.0f - DefenseStat / (DefenseStat + 100.0f))`

- **CharacterMovementComponent + Custom Movement Modes** — source: ADR-0008
  使用UE5标准组件，三速度配置：Walk 300, Run 500, Combat 240 (units/s)。通过`SetMovementMode(MOVE_Custom)`切换

- **Stance Gauge + Enum State Machine** — source: ADR-0009
  架势条0-100，状态枚举High(≥70)/Mid(30-70)/Low(<30)。恢复速度2.0/sec，受状态影响：High×0.5, Mid×1.0, Low×1.5

- **Frame-Rate Independent Timing** — source: ADR-0003
  所有判定基于`World->GetTimeSeconds()`，60fps/120fps行为一致，精度取决于帧率而非帧数

- **Input Buffer with Configurable Windows** — source: ADR-0001
  Attack buffer: 50ms (3帧)，Parry/Dodge buffer: 83ms (5帧)。Buffer Manager每帧检查elapsed时间

### Forbidden Approaches

- **Never implement stateful damage calculation** — 伤害计算不得持有内部状态（如累计暴击率），所有上下文由调用方传入 — source: ADR-0007

### Performance Guardrails

- **Input System**: max 16ms input latency — source: ADR-0001
- **Combat System**: parry window 6-12 frames @60fps, detection precision ≤1 frame — source: ADR-0003

---

## Feature Layer Rules

*Applies to: secondary mechanics, AI systems, secondary features*

### Required Patterns

- **Behavior Tree + Blackboard Architecture** — source: ADR-0005
  敌人AI使用UE5 Behavior Tree + Blackboard。Blackboard Keys: EnemyState, TargetActor, DistanceToTarget, bCanSeePlayer, PlayerStance, EnemyStance

- **Data Table + C++ Struct Dialogue Storage** — source: ADR-0006
  对话树存储在UE5 DataTable，节点结构`FDialogueNode`，选项过滤基于`FDialogueCondition`条件系统

- **Game Time = Float Minutes (1 game-min = 1 real-sec)** — source: ADR-0010
  GameTimeMinutes单一浮点数(0-1440)，时段计算`Dawn(6-9)/Day(9-18)/Dusk(18-21)/Night`

- **Time Pause in Combat/Dialogue** — source: ADR-0010
  战斗和对话系统通过`TimeSystem->Pause()/Resume()`控制游戏时间流逝

### Forbidden Approaches

- **No complex branching logic in Data Table** — DataTable不擅长「A AND (B OR C)」复杂条件，Demo阶段使用简单条件分支即可 — source: ADR-0006

### Performance Guardrails

- **Enemy AI**: perception update every 100ms (not per-frame) — source: ADR-0005

---

## Presentation Layer Rules

*Applies to: rendering, audio, UI, VFX, shaders, animations*

### Required Patterns

- **Unreal Built-in Audio (MetaSounds)** — source: ADR-0004
  Demo阶段使用UE5内置音频，4总线架构：Master/Music/SFX/Ambient，通过`UGameplayStatics::PlaySoundAtLocation`触发

- **4-Bus Mixing Architecture** — source: ADR-0004
  动态混音：Exploration(Music 0.7), Combat(Music 0.8), BossEncounter(Music 1.0), Dialogue(Music 0.5)

### Forbidden Approaches

- **Never use Wwise in Demo phase** — Wwise集成有额外学习曲线，Demo阶段不需要Wwise高级功能，Vertical Slice阶段再评估 — source: ADR-0004

### Performance Guardrails

- **Audio**: parry SFX sync ≤16ms — source: ADR-0004

---

## Global Rules (All Layers)

### Naming Conventions

| Element | Convention | Example |
|---------|-----------|---------|
| Classes | `U` for UObject, `A` for Actor, `F` for struct | `UCombatComponent`, `APlayerCharacter`, `FStanceGauge` |
| Variables | PascalCase | `MoveSpeed`, `ParryWindowStartTime` |
| Booleans | `b` prefix | `bIsAlive`, `bIsDodging` |
| Functions | PascalCase | `TakeDamage()`, `OnParrySuccess()` |
| Files | Match class without prefix | `CombatComponent.h` |
| Blueprints | `BP_` prefix | `BP_PlayerCharacter` |
| Constants | PascalCase | `MAX_HISTORY_ENTRIES`, `PARrying_WINDOW_FRAMES` |

### Performance Budgets

| Target | Value |
|--------|-------|
| Framerate | 60 FPS |
| Frame budget | 16.6ms |
| Draw calls | [TO BE CONFIGURED — profiling后确定] |
| Memory ceiling | [TO BE CONFIGURED] |

### Approved Libraries / Addons

- **Flopperam MCP** — UE Editor AI Agent (自然语言控制、Blueprint生成、Asset操作、Level构建) — source: technical-preferences.md

### Forbidden APIs (UE 5.6.1)

⚠️ **Warning**: `breaking-changes.md` 和 `deprecated-apis.md` 尚未填充。UE 5.6.1 HIGH RISK — 版本超出LLM训练数据，建议在原型验证中确认所有API行为。

- `[API to be listed]` — deprecated since [version] / unverified post-cutoff
- Source: `docs/engine-reference/unreal/deprecated-apis.md` (待填充)

### Cross-Cutting Constraints

- 所有系统必须通过事件/信号通信，禁止直接调用其他系统的内部状态
- 存档数据必须可序列化/反序列化，支持CRC64校验
- 所有配置值（Tuning Knobs）必须可通过DataTable或Config文件调整，不得硬编码

---

## Project Architecture Rules（ADR-0011 → ADR-0014）

*Applies to: 工程结构、模块边界、应用层、状态机内核、GAS 主干*

### Module Layout（ADR-0011）

**硬约束**：

- ❌ 反向依赖禁止：Core 不 include Combat；Combat 不 include World/UI/Narrative/AI
- ❌ 平级依赖禁止：UI / Narrative / World / AI 之间不互相 include，必须经 Facade 协调（Facade 位于 Core）
- ✅ Combat 可依赖 Core；AI 可依赖 Core 和 Combat
- ✅ DaMouFinalFantasy（Game 壳）是唯一可以 include 全部 runtime 模块的位置
- ✅ Editor 模块挂 `WhitelistPlatforms = [Win64]`、`LoadingPhase = PostEngineInit`

**目录约定**：每个 runtime 模块按 `Public/Private` × `Foundation/Core/Feature` 三层子目录组织。

### Facade Layer（ADR-0012）

**Required Patterns**：

- 所有跨模块协作必须通过 Facade，**不允许**业务模块直接 include 下游模块头文件（Game 壳除外）
- Facade = `UObject` 派生，`UDaMouGameInstance` 持有 `UPROPERTY()` 引用
- 跨模块 Facade（Combat/Chapter/Progression）采用接口/实现分离：接口在 Core，实现在下游模块通过 `IModuleInterface::StartupModule` 注入

**Forbidden Approaches**：

- ❌ 上层（UI / Narrative）直接接触 GAS 类型（`UAbilitySystemComponent` / `FActiveGameplayEffectHandle` 等）— 必须经 `UCombatFacade`
- ❌ Facade 内部缓存战斗状态 — Facade 是无状态的转发器

### StateMachine Kernel（ADR-0013）

**Required Patterns**：

- 状态机内核纯 C++（`FDaMouStateMachine` / `IDaMouStateNode` / `FDaMouStateContext` / `FDaMouStateTransitionRule`），位于 `DaMouCore/Core/StateMachine/`
- 业务侧通过**持有**`FDaMouStateMachine`（不是派生）实现自己的状态机
- 蓝图驱动状态切换通过 Facade 间接进行，**不**暴露状态机 API 给蓝图

**Forbidden Approaches**：

- ❌ 用 BehaviorTree 表达粗粒度业务流（BT 是决策树形态，不适合）
- ❌ HSM（层次状态机）：当前不支持，需要 substate 时用嵌套 FSM 实例

### GAS Backbone（ADR-0014）

**Required Patterns**：

- 战斗/成长系统统一在 GAS：角色属性 → AttributeSet，技能 → GameplayAbility，状态效果 → GameplayEffect
- 一个总 `UDaMouAttributeSet`，不按角色拆
- Ability 基类 C++，具体派生蓝图可配置；**绝不**在蓝图里写帧判定逻辑
- GameplayTag 集中在 `DaMouCore/Public/Foundation/DaMouGameplayTags.h` 声明
- GE Execution 调 ADR-0007 纯函数 DamageCalc（Foundation 层无 GAS 依赖）

**Forbidden Approaches**：

- ❌ 自研 AttributeComponent / Effect 系统
- ❌ 上层直接调 `UAbilitySystemComponent::ApplyGameplayEffectSpecToSelf()`（必须经 Facade）
- ❌ 帧判定写在蓝图 Ability 里
- ❌ Tag 命名分散在多文件

**Prediction**：当前阶段（单机）所有 Ability `bIsLocallyExecutable = true`，不开 Prediction；联机化由 ADR-0020+ 决定。

---

## UE Lifecycle Responsibility（architecture.md §12）

**生命周期归属**：

| UE 对象 | 持有 | 不持有 |
|---|---|---|
| `UDaMouGameInstance` | 6 个 Facade、GameFlowStateMachine | 关卡数据、玩家位置 |
| GameInstanceSubsystem | Save/Time/Audio 子系统 | 业务 Facade 实现 |
| `ADaMouGameMode` | 章节规则、Spawn 策略、`ChapterStateMachine` | 跨章节状态 |
| `ADaMouGameState` | 章节内全局共享状态（time/climate） | 玩家私有状态 |
| `ADaMouPlayerController` | EnhancedInputComponent 绑定、`PlayerControlStateMachine` | 玩家 stat |
| `ADaMouCharacter` | MovementComponent、ASC、AttributeSet | 全局状态 |

**反模式**（禁止）：

- ❌ GameInstance 直接持有 PlayerCharacter 引用
- ❌ GameMode 跨章节持久
- ❌ Subsystem 之间直接 dependency injection
- ❌ PlayerController 持有战斗属性