# 踏沙行 — Master Architecture

> **Document Status**: Active (v2 complete)
> **Version**: 2
> **Last Updated**: 2026-05-20
> **Engine**: Unreal Engine 5.7.4
> **GDDs Covered**: input, damage-calculation, stance, combat-parry, audio, save, movement, enemy-ai, time, dialogue
> **ADRs Referenced**: 0001–0014（0011 Module Layout / 0012 Facade Layer / 0013 StateMachine Kernel / 0014 GAS Backbone 已 Accepted 2026-05-20）
> **v1 → v2 变更**: 保留 v1 全部逻辑分层与 TR 需求表；新增 (A) 项目模块划分、(B) UE 生命周期职责、(C) Facade + StateMachine、(D) GAS 主干、(E) 章节关卡、(F) UI/Input/Camera/LockOn、(G) 存档/资源/数据驱动 七大工程落地章节。

---

## 1. Engine Knowledge Gap Summary

| Domain | Risk | Gap |
|--------|------|-----|
| Enhanced Input System | RESOLVED | UE 5.7 已通过 input-system Foundation 落地，13 个 Automation 测试 PASS |
| AnimNotify (Parry Window) | HIGH | 帧精度标记机制需验证 |
| SaveSystem API | HIGH | 存档序列化 API 需验证 |
| Chaos Physics | HIGH | 碰撞检测需验证 |
| UMG/CommonUI | MEDIUM | 对话框渲染路径需确认 |
| Audio Bus Mixing | MEDIUM | Wwise vs 内置音频需决策（adr-0004 待定） |
| **GAS (GameplayAbilities)** | **MEDIUM** | UE 5.7 GAS 主要 API 训练数据内已有；项目级 AttributeSet/Ability 派生 + Prediction 行为需原型验证 |
| **Module 划分迁移** | **LOW** | 现有代码量小，迁移 Input/Log/GameInstance 到 DaMouCore 成本可控 |
| World Partition (章节级) | MEDIUM | 是否启用，配合章节流的存档恢复策略待定 |

**Architecture 原则**: 所有 HIGH RISK 模块在实现前必须创建 UE 5.7 原型验证。架构不等待验证，但实现必须等原型确认。

---

## 2. Project Module Layout

### 2.1 模块清单（8 个）

| 模块 | 类型 | 职责 | 承载的 v1 系统 |
|---|---|---|---|
| **DaMouFinalFantasy** | Runtime / Primary | 启动壳；`UDaMouGameInstance` / `ADaMouGameMode` / `ADaMouPlayerController`；**不放业务逻辑** | — |
| **DaMouCore** | Runtime | Input、Save、Audio、Log、StateMachine 内核、Facade 基类、纯工具 | InputSystem、AudioSystem、SaveSystem |
| **DaMouCombat** | Runtime | GAS（AttributeSet、Ability、GameplayEffect）、Stance、Parry、DamageCalc | DamageCalc、StanceSystem、CombatParry |
| **DaMouWorld** | Runtime | Chapter、Time、Climate、World Partition 集成 | TimeSystem |
| **DaMouNarrative** | Runtime | Dialogue、（未来）Quest | DialogueSystem |
| **DaMouAI** | Runtime | BehaviorTree 自定义节点、Perception、敌人 AI 逻辑 | EnemyAI |
| **DaMouUI** | Runtime | UMG widget、HUD、Menu、CommonUI 输入路由 | — |
| **DaMouEditor** | Editor | 自定义资产编辑器、Details Customization、工具 | — |
| **DaMouFinalFantasyTests** | Runtime (DevelopmentEditor only) | Automation 测试，已存在 | — |

> MovementSystem 跨 Combat（战斗机动）和 Core（基础移动）。先放 **DaMouCore**，战斗专属逻辑（Combat Lock-on、Dodge i-frame）放 DaMouCombat。

### 2.2 依赖图（无环 / 单向）

```
                DaMouFinalFantasy  (Game 壳)
                       │
       ┌──────┬────────┼─────────┬────────────┐
       ↓      ↓        ↓         ↓            ↓
   DaMouUI  DaMouWorld DaMouNarrative   DaMouAI
       │      │        │                 │
       └──────┴────────┼─────────────────┘
                       ↓
                  DaMouCombat
                       ↓
                   DaMouCore
                       ↓
              (Engine + GAS Plugins)

DaMouEditor               → 所有 runtime 模块
DaMouFinalFantasyTests    → 所有 runtime 模块
```

### 2.3 依赖规则（写入 control-manifest.md）

- ❌ **禁止反向依赖**：Core 不能 `#include` Combat；Combat 不能 `#include` World/UI/Narrative/AI
- ❌ **禁止平级依赖**：UI / Narrative / World / AI 之间不能互相 `#include`，必须通过 Facade（在 Core）协调
- ✅ Combat 可依赖 Core；AI 可依赖 Core 和 Combat（伤害/属性查询）
- ✅ Game 壳是唯一可以 `#include` 全部 runtime 模块的位置
- ✅ Editor 模块挂 `WhitelistPlatforms = [Win64]`、`LoadingPhase = PostEngineInit`，仅 Editor target 编译

### 2.4 三层逻辑分层（保留为模块内子目录约定）

v1 的 Foundation / Core / Feature 三层不消失，作为**模块内 `Public/`、`Private/` 下的子目录约定**：

```
Source/DaMouCore/
  Public/
    Foundation/   ← Log、Math、StringUtil（无引擎依赖也能写）
    Core/         ← Input、Save、Audio、StateMachine 内核
    Feature/      ← Facade 实现（GameAppFacade、SaveFacade 等）
  Private/
    Foundation/
    Core/
    Feature/
```

DaMouCombat 也可按需分（Foundation = 纯函数 DamageCalc；Core = AttributeSet/Ability 基类；Feature = Parry/Stance 业务）。

**用途**：初始化顺序、心智模型、文档检索 — 三层依然有意义。但**不再作为模块边界**。

### 2.5 命名前缀

- 模块名 `DaMou` 前缀（与现有 `DaMouLog` / `UDaMouGameInstance` / `ADaMouPlayerController` 一致）
- C++ 类型保留 UE 标准前缀（`U`/`A`/`F`/`E`/`I`），项目命名空间紧随其后：`UDaMouCoreSubsystem`、`ADaMouGameMode`、`FDaMouDamageRequest`

### 2.6 迁移计划（一次性执行，2026-05-15 之后）

> 当前现状：所有代码在 `Source/DaMouFinalFantasy/`，测试在 `Source/DaMouFinalFantasyTests/`。

**Step 1 — 建 DaMouCore 模块骨架**（最优先）：
- 新建 `Source/DaMouCore/{Public,Private}/{Foundation,Core,Feature}/`
- 新建 `Source/DaMouCore/DaMouCore.Build.cs`
- `.uproject` Modules 数组加 DaMouCore（与 DaMouFinalFantasy 同级）
- DaMouFinalFantasy.Build.cs PublicDependencyModuleNames 加 DaMouCore

**Step 2 — 迁文件**（按依赖反向迁，先迁底层）：
- `DaMouLog.h/.cpp` → `DaMouCore/Public(Private)/Foundation/`
- `Input/UDaMouInputConfig.*` → `DaMouCore/.../Core/Input/`
- `Input/UDaMouInputSubsystem.*` → `DaMouCore/.../Core/Input/`
- `GameInstance/UDaMouGameInstance.*` 暂留 DaMouFinalFantasy（Game 壳职责）
- `GameInstance/UDaMouCoreSubsystem.*` → `DaMouCore/.../Core/`（作为基类模板）

**Step 3 — 修 `#include` 路径**：所有引用 `DaMouLog.h` 等的地方改路径，编译验证

**Step 4 — 跑测试**：13 个 Automation 测试必须全 PASS

**Step 5 — git commit**：迁移作为单独 commit（不混入新功能）

**先不建** DaMouCombat / DaMouWorld / DaMouNarrative / DaMouAI / DaMouUI — 等首个功能落到该模块时再建（避免空模块）。

---

## 3. System Layer Map (Mental Model)

> 三层逻辑分层 — 用于初始化顺序与系统依赖思考。物理边界见 §2 模块划分。


```
┌─────────────────────────────────────────────────────────────────┐
│  PRESENTATION LAYER                                               │
│  ├── Combat HUD (血条/架势条)  ← combat-parry, stance 输出       │
│  ├── Dialogue Box UI  ← dialogue-system 输出                    │
│  └── Audio Feedback  ← audio-system 驱动                        │
├─────────────────────────────────────────────────────────────────┤
│  FEATURE LAYER                                                    │
│  ├── Combat Parry System  ← 输入/架势/伤害计算编排               │
│  ├── Enemy AI System  ← 行为树/感知/攻击选择                   │
│  ├── Dialogue System  ← 对话树/条件分支/历史记录                │
│  └── Time System  ← 日夜循环/气候/事件触发                      │
├─────────────────────────────────────────────────────────────────┤
│  CORE LAYER                                                       │
│  ├── Movement System  ← 物理移动/闪避/碰撞                     │
│  ├── Stance System  ← 架势条/状态机/恢复                       │
│  └── Combat State Machine  ← 战斗进入/退出/锁定                 │
├─────────────────────────────────────────────────────────────────┤
│  FOUNDATION LAYER                                                 │
│  ├── Input System  ← Enhanced Input/Buffer/Mapping Context       │
│  ├── Damage Calculation  ← 纯函数/无状态                        │
│  ├── Audio System  ← Bus混音/动态过渡/资源加载                 │
│  └── Save System  ← JSON序列化/CRC64/Zstd压缩                  │
├─────────────────────────────────────────────────────────────────┤
│  PLATFORM LAYER                                                   │
│  └── UE 5.6.1 + Flopperam MCP (Editor AI Agent)                 │
└─────────────────────────────────────────────────────────────────┘
```

---

## 4. System Ownership Detail (10 Systems)

> v1 系统职责表，标注每个系统将归属哪个新模块。


### Foundation Layer

| Module | Owns | Exposes | Consumes | Engine APIs |
|--------|------|---------|----------|-------------|
| **InputSystem** | Input Mapping Contexts, Buffer State, Device State | MoveAction, ParryAction, AttackAction, DodgeAction, SelectAction | — | UEnhancedInputComponent ⚠️ HIGH |
| **DamageCalc** | 所有伤害公式 | CalculateDamage() → DamageResult | — | Pure C++ functions |
| **AudioSystem** | Audio Buses, Playing SFX/BGM, Crossfade State | OnParrySuccess, OnAttack, OnTimePeriodChange | — | UAudioComponent ⚠️ MEDIUM |
| **SaveSystem** | Save Slots, Serialized State, CRC Cache | QuickSave(), ManualSave(), AutoSave(), Load() | — | USaveSystem ⚠️ HIGH |

### Core Layer

| Module | Owns | Exposes | Consumes | Engine APIs |
|--------|------|---------|----------|-------------|
| **MovementSystem** | Player Position, Velocity, Facing | PlayerPosition, MovementSpeed | InputSystem (MoveAction) | UCharacterMovementComponent ⚠️ HIGH |
| **StanceSystem** | Stance Gauge (0-100), Stance State (High/Mid/Low) | GetStanceValue(), IsCounterPossible(), OnCounterSuccess() | DamageCalc | — |

### Feature Layer

| Module | Owns | Exposes | Consumes | Engine APIs |
|--------|------|---------|----------|-------------|
| **CombatParry** | Combat State, Parry Window, Consecutive Parry Count | OnEnemyAttack, OnParrySuccess, CombatStateUpdate | InputSystem, StanceSystem, DamageCalc, AudioSystem | AnimNotify ⚠️ HIGH |
| **EnemyAI** | Enemy Behavior Tree, Perception, Attack Cooldown | OnEnemyDeath, EnemyState, PlayerPosition | DamageCalc, MovementSystem | UBehaviorTree ⚠️ HIGH |
| **DialogueSystem** | Dialogue Tree, Current Node, History | OnDialogueChoice, ShowDialogueBox | InputSystem, SaveSystem | UMG Widget ⚠️ MEDIUM |
| **TimeSystem** | Game Time, Current Period, Climate State | OnTimePeriodChange, OnClimateChange | SaveSystem | — |

---

## 5. Data Flow

### 4.1 Frame Update Path

```
每帧:
  InputSystem 
    → Raw Input (hardware)
    → Stick Deadzone + EMA Filter
    → MoveAction / ParryAction / AttackAction

  MovementSystem
    ← MoveAction
    → PlayerPosition (写入)

  CombatParry
    ← ParryAction
    → [AnimNotify ParryWindowStart] → 弹反窗口开启
    → 成功/失败 → DamageCalc → 伤害结算
    → StanceSystem → 架势更新
    → AudioSystem → 音效触发

  EnemyAI
    ← DamageCalc result
    → 行为树更新
    → OnEnemyAttack → CombatParry
```

### 4.2 Event/Signal Path

```
ParrySuccess Event (delegate multicast):
  → AudioSystem.PlayParrySFX()
  → StanceSystem.OnParrySuccess()
  → UISystem.ShowParryFeedback()

EnemyAttack Event:
  → CombatParry.StartParryWindow()
  → InputSystem.EnableParryBuffer()

TimePeriodChanged Event:
  → AudioSystem.CrossfadeBGM()
  → EnemyAI.SetAggressionMult()
  → EnvironmentSystem.SetLighting()
```

### 4.3 Save/Load Path

```
Save Trigger → SaveSystem
  → InputSystem.GetCurrentContext()
  → MovementSystem.GetPosition()
  → StanceSystem.GetStanceData()
  → CombatParry.GetCombatState()
  → DialogueSystem.GetHistory()
  → TimeSystem.GetGameTime()
  → Serialize to JSON
  → CRC64 checksum
  → Compress (if >1MB)
  → Write to slot

Load → SaveSystem
  → Read from slot
  → Decompress
  → CRC verify
  → Deserialize JSON
  → Dispatch to each system (各系统自己恢复状态)
```

### 4.4 Initialization Order

```
1. InputSystem (最先，其他都依赖它)
2. SaveSystem (早期初始化，存档可能在其他地方用到)
3. DamageCalc (纯函数，无依赖)
4. AudioSystem (资产加载)
5. MovementSystem (依赖 InputSystem)
6. StanceSystem (依赖 DamageCalc)
7. CombatParry (依赖 1+2+3+5+6)
8. EnemyAI (依赖 3+5)
9. TimeSystem (依赖 2)
10. DialogueSystem (依赖 1+2)
```

---

## 6. API Boundaries

### InputSystem → MovementSystem

```cpp
// 输入系统分发
struct MoveAction {
    Vector2D Direction;    // 归一化方向
    float Magnitude;       // 0.0-1.0 (摇杆幅度)
};

// 动作分发 (UE Enhanced Input)
void UInputComponent::BindAction(
    UInputAction* MoveAction,
    ETriggerEvent Started,
    USomeComponent* Target,
    void(USomeComponent::* Handler)(MoveAction)
);
```

### CombatParry ↔ StanceSystem

```cpp
// 架势系统接口
class UStanceSystem {
public:
    int GetStanceValue() const;
    bool IsCounterPossible(int PlayerStance, int EnemyStance) const;
    void OnParrySuccess(int StanceGain);
    void OnParryFailed(int StanceLoss);
    void OnCounterSuccess();  // 架势+25, 敌人-15
};

// 弹反成功回调 (CombatParry 调用 StanceSystem)
void UCombatParry::OnParrySuccess() {
    int StanceGain = StanceSystem.IsCounterPossible(Stance, EnemyStance) ? 25 : 15;
    StanceSystem.OnParrySuccess(StanceGain);
}
```

### CombatParry → DamageCalc

```cpp
// 伤害请求
struct FDamageRequest {
    float AttackPower;
    float DefenseStat;
    EDamageType Type;  // Physical, Parry, Critical
};

// 伤害结果
struct FDamageResult {
    float FinalDamage;
    EDamageType Type;
    bool bIsCritical;
    bool bIsParry;
    float BaseDamage;
    float Mitigated;
};

// 纯函数接口
FDamageResult UDamageCalc::Calculate(const FDamageRequest& Request);
```

### EnemyAI → DamageCalc

```cpp
// 敌人攻击时调用
FDamageResult Result = UDamageCalc::Calculate({
    AttackPower: EnemyStats.AttackPower,
    DefenseStat: PlayerStats.Defense,
    Type: EDamageType::Physical
});
```

### TimeSystem → SaveSystem

```cpp
// 时间存档接口
struct FTimeSaveData {
    float GameTime;           // 0.0-24.0
    ETimePeriod Period;       // Dawn/Day/Dusk/Night
    EClimateState Climate;    // Clear/Sandstorm/Mirage
    TSet<FName> TriggeredEvents;
};

void USaveSystem::SaveGameTime(const FTimeSaveData& Data);
FTimeSaveData USaveSystem::LoadGameTime();
```

### DialogueSystem → InputSystem

```cpp
// 对话输入信号 (InputSystem → DialogueSystem)
struct FSelectAction {
    int ChoiceIndex;   // 选项索引 (0-based)
    bool bConfirmed;  // 是否确认
};

// 对话上下文切换
void UInputSystem::PushContext(UConditionallInputContext* Context);
void UInputSystem::PopContext();
```

---

## 7. ADR Audit

| ADR | Domain | Status | GDD Linkage |
|---|---|---|---|
| ADR-0001 | Enhanced Input | Accepted | input-system |
| ADR-0002 | Save Format (JSON + Zstd) | Accepted | save-system |
| ADR-0003 | Parry Detection (AnimNotify + frame-independent time) | Accepted | combat-parry |
| ADR-0004 | Audio Middleware (UE Built-in) | Accepted | audio-system |
| ADR-0005 | Enemy AI Architecture (BT + Blackboard) | Accepted | enemy-ai |
| ADR-0006 | Dialogue Storage (DataTable + struct) | Accepted | dialogue-system |
| ADR-0007 | Damage Calculation (pure function) | Accepted | damage-calculation |
| ADR-0008 | Movement System (CharacterMovementComponent) | Accepted | movement-system |
| ADR-0009 | Stance System (gauge + enum FSM) | Accepted | stance-system |
| ADR-0010 | Time System (float minutes, pause-aware) | Accepted | time-system |
| ADR-0011 | Project Module Layout (8 modules) | Accepted 2026-05-20 | — |
| ADR-0012 | Facade Layer (UObject + GameInstance持有) | Accepted 2026-05-20 | — |
| ADR-0013 | StateMachine Kernel (纯 C++ FSM 内核) | Accepted 2026-05-20 | — |
| ADR-0014 | GAS Backbone (战斗/成长主干) | Accepted 2026-05-20 | combat-parry, damage-calculation, stance |

---

## 8. Required ADRs

### Must Have Before Coding (Foundation & Core)

1. **`/architecture-decision` — Enhanced Input vs Legacy Input**
   - Covers: TR-input-001, TR-input-002, TR-input-003
   - Risk: HIGH — UE 5.6 API 变化未确认

2. **`/architecture-decision` — Save Format (JSON vs Binary)**
   - Covers: TR-save-001, TR-save-002, TR-save-003
   - Decision: JSON for debuggability, zstd compression

3. **`/architecture-decision` — Animation Notify vs Frame-Based Parry Detection**
   - Covers: TR-combat-001, TR-combat-002
   - Risk: HIGH — AnimNotify 精度需验证

4. **`/architecture-decision` — Audio Middleware (Wwise vs Built-in)**
   - Covers: TR-audio-001, TR-audio-002, TR-audio-003
   - Risk: MEDIUM — 待 AudioDirector 决策

### Should Have Before Feature Layer

5. **`/architecture-decision` — Enemy AI Architecture (Behavior Tree vs State Machine)**
   - Covers: TR-enemy-001, TR-enemy-002, TR-enemy-003

6. **`/architecture-decision` — Dialogue Tree Storage (Data Table vs Script)**
   - Covers: TR-dialogue-001, TR-dialogue-002

### Can Defer to Implementation

7. **`/architecture-decision` — Physics (Chaos vs Apex)**
   - Covers: TR-move-004 (collision)

8. **`/architecture-decision` — Multiplayer Replication (if needed)**
   - Not required for Demo

---

## 9. Architecture Principles

1. **帧精度优先**: 所有战斗判定基于时间（Δt），不基于帧数。输入延迟 ≤16ms。
2. **纯函数伤害计算**: DamageCalc 无状态，每次调用独立。便于测试和平衡调优。
3. **事件驱动解耦**: 系统间通过 delegate/event 通信，不直接调用。避免循环依赖。
4. **存档自包含**: 每个系统负责自己的状态序列化。SaveSystem 协调，不感知内部。
5. **HIGH RISK 原型验证**: Enhanced Input、AnimNotify、SaveSystem API 在实现前必须创建 UE5.6 原型。

---

## 10. Open Questions

| # | Question | Blocks | Owner |
|---|----------|--------|-------|
| 1 | Enhanced Input API 在 UE 5.6 是否有变化？ | InputSystem 实现 | unreal-specialist |
| 2 | 弹反窗口用 AnimNotify 还是帧检测？ | CombatParry 实现 | gameplay-programmer |
| 3 | Wwise vs 内置音频？ | AudioSystem 实现 | audio-director |
| 4 | 存档用 JSON 还是 Binary？ | SaveSystem 实现 | — |
| 5 | 行为树节点是否支持架势感知？ | EnemyAI 实现 | ai-programmer |
| 6 | PreviousState 追踪谁拥有？ | InputSystem 完善 | — |

---

## 11. Technical Requirements Baseline

| Req ID | GDD | System | Requirement | Domain |
|--------|-----|--------|-------------|---------|
| TR-input-001 | input-system | Input | Enhanced Input Framework | Platform |
| TR-input-002 | input-system | Input | <16ms input latency | Performance |
| TR-input-003 | input-system | Input | Attack buffer 50ms, Parry buffer 83ms | Core |
| TR-input-004 | input-system | Input | Stick deadzone 0.15 + EMA smoothing | Core |
| TR-damage-001 | damage-calculation | Combat | Defense diminishing returns formula | Core |
| TR-damage-002 | damage-calculation | Combat | Critical hit system (rate + multiplier) | Core |
| TR-damage-003 | damage-calculation | Combat | Parry damage 2.5x, cap 8.0x combined | Core |
| TR-stance-001 | stance-system | Combat | Stance gauge 0-100, 3 states | Core |
| TR-stance-002 | stance-system | Combat | Stance recovery 2.0/sec, multiplier by state | Core |
| TR-stance-003 | stance-system | Combat | Counter trigger: stance≥70 AND enemy≤30 | Core |
| TR-combat-001 | combat-parry | Combat | Parry window via AnimNotify | HIGH Risk |
| TR-combat-002 | combat-parry | Combat | Combat state machine (Idle/Combat/Parrying) | Core |
| TR-combat-003 | combat-parry | Combat | Consecutive parry tracking + decay | Core |
| TR-combat-004 | combat-parry | Combat | Engagement distance 400 units | Core |
| TR-audio-001 | audio-system | Audio | 4-bus mixing (Master/Music/SFX/Ambient) | Presentation |
| TR-audio-002 | audio-system | Audio | <16ms audio sync on parry | Presentation |
| TR-audio-003 | audio-system | Audio | Dynamic mix by game state | Presentation |
| TR-audio-004 | audio-system | Audio | Crossfade transitions 500ms | Presentation |
| TR-save-001 | save-system | Persistence | JSON serialization | Persistence |
| TR-save-002 | save-system | Persistence | CRC64 checksum | Persistence |
| TR-save-003 | save-system | Persistence | 3 auto-save + 10 manual slots | Persistence |
| TR-save-004 | save-system | Persistence | Quicksave ≤2s, manual ≤5s | Performance |
| TR-move-001 | movement-system | Core | Walk 300, Run 500, Combat 240 (units/s) | Core |
| TR-move-002 | movement-system | Core | Dodge 150 units / 300ms | Core |
| TR-move-003 | movement-system | Core | Wall collision + slide | HIGH Risk |
| TR-move-004 | movement-system | Core | Combat lock-on facing (15 rad/s) | Core |
| TR-enemy-001 | enemy-ai | Feature | Behavior tree architecture | Feature |
| TR-enemy-002 | enemy-ai | Feature | Visual 400 units / 120°, Audio 200 units | Feature |
| TR-enemy-003 | enemy-ai | Feature | Attack selection algorithm | Feature |
| TR-enemy-004 | enemy-ai | Feature | Enemy stance mirror system | Feature |
| TR-time-001 | time-system | Feature | Game time: 1 game-min = 1 real-sec | Feature |
| TR-time-002 | time-system | Feature | Pause in combat/dialogue | Feature |
| TR-time-003 | time-system | Feature | 24h cycle: Dawn/Day/Dusk/Night | Feature |
| TR-time-004 | time-system | Feature | Climate: Clear/Sandstorm/Mirage | Feature |
| TR-dialogue-001 | dialogue-system | Feature | Dialogue tree with conditions/effects | Feature |
| TR-dialogue-002 | dialogue-system | Feature | Text display delay formula | Feature |
| TR-dialogue-003 | dialogue-system | Feature | Choice filtering by game state | Feature |
| TR-dialogue-004 | dialogue-system | Feature | History recording for save | Feature |

**Total**: 39 technical requirements across 10 systems

---

## 12. UE Lifecycle Responsibility (Section B)

> 把项目级关键状态分配到 UE 标准生命周期对象上。避免出现"GameInstance 里塞了全部状态"或"全部都是 Subsystem"的反模式。

### 12.1 UE 生命周期对象 vs 项目对象映射

| UE 对象 | 范围 | 持有什么 | 不持有什么 |
|---|---|---|---|
| `UEngine` | 进程 | — | — |
| `UDaMouGameInstance` | 进程内、跨 World 持久 | 6 个 Facade、GameFlowStateMachine、全局 EventBus（如有） | 关卡数据、玩家位置 |
| GameInstanceSubsystem (e.g. `UDaMouCoreSubsystem`) | 同 GameInstance | Save/Time/Audio 子系统、自动注册的服务 | 业务 Facade 实现（这归 Facade） |
| `ADaMouGameMode` | 单个 World | 章节规则、玩家/敌人 spawn 策略、`ChapterStateMachine` | 跨章节状态 |
| `ADaMouGameState` | 单个 World、replication | 章节内全局共享状态（时间、climate） | 玩家私有状态 |
| `ADaMouPlayerController` | 单个玩家、单个 World | EnhancedInputComponent 绑定、`PlayerControlStateMachine` | 玩家 stat |
| `ADaMouPlayerState` | 单个玩家、跨 World replication-safe | 玩家身份/会话级数据（不是存档级） | 战斗属性（这归 AttributeSet） |
| `ADaMouCharacter` | 单个玩家或敌人实例 | MovementComponent、AbilitySystemComponent、AttributeSet | 全局状态 |

### 12.2 启动顺序

```
1. Engine Init
2. UDaMouGameInstance::Init()
     - Super::Init()                       ← UE 实例化所有 Subsystem
     - 创建 6 个 Facade（UObject NewObject）
     - 启动 GameFlowStateMachine: Boot → Loading
     - 触发 LoadingPhase: PreDefault（DaMouCore 加载）
3. Module StartupModule:
     - DaMouCore: 注册 Facade 接口槽位
     - DaMouCombat: 把 UDaMouCombatFacadeImpl 注入 GameInstance
     - DaMouWorld: 把 UDaMouChapterFacadeImpl 注入
4. GameFlowStateMachine: Loading → MainMenu
5. 玩家点开始 → MainMenu → InChapter
6. World 切换 → GameMode / PlayerController / GameState 实例化
7. PlayerControlStateMachine: Exploration（默认 IMC 已激活）
```

### 12.3 反模式（禁止）

- ❌ GameInstance 直接持有 PlayerCharacter 引用（应通过 World/PlayerController）
- ❌ GameMode 跨章节持久（每个 World 一份，章节切换会重建）
- ❌ Subsystem 之间直接 dependency injection（用 Facade 协调，或 Subsystem ↔ Subsystem 通过 delegate）
- ❌ PlayerController 持有战斗属性（属性在 AttributeSet）

---

## 13. Chapter & World State (Section E)

### 13.1 章节结构

每个章节对应一个 `UWorld`（独立 .umap），通过 `ADaMouGameMode` 子类配置。

```
Content/Maps/
  Chapter00_Prologue/       ← 序章
    MainLevel.umap
    Sublevel_Indoor.umap    ← 通过 Level Streaming 按需加载
  Chapter01_Desert/
    MainLevel.umap
    ...
```

### 13.2 章节状态机（ChapterStateMachine, ADR-0013）

```
Idle → Loading → Playing
                  ├→ Cutscene → Playing
                  ├→ Cleared (broadcast event, save)
                  └→ Failed (rewind to last checkpoint)
```

- **Loading**: 资源 prestream + level streaming，时间 ≤2s
- **Playing**: 玩家可控（PlayerControlStateMachine 接管）
- **Cutscene**: PlayerControl → Cutscene，Input 切到 Cutscene IMC
- **Cleared / Failed**: 触发 `OnChapterEnd` delegate → SaveFacade 自动存档

### 13.3 World Partition 决策

**Demo 阶段**：不启用 World Partition。每章 ≤200m × 200m，单 .umap 足够。

**Vertical Slice 阶段**：评估启用 World Partition + DataLayers，按时段/章节进度加载子区域。

### 13.4 章节切换 → 存档恢复主流程

```
ChapterFacade::EnterChapter(Chapter01)
  → ChapterStateMachine.Request(Loading)
  → 异步 LoadStreamLevel(Chapter01/MainLevel)
  → OnLevelLoaded:
      → 取 GameInstance 持有的 PendingSaveData（如果是 Load 流程）
      → SaveFacade::ApplyPlayerState(PendingSaveData)
      → SaveFacade::ApplyWorldState(PendingSaveData)  ← 时间、敌人状态
      → ChapterStateMachine.Request(Playing)
  → PlayerControlStateMachine.Request(Exploration)
```

---

## 14. UI / Input / Camera / LockOn Placement (Section F)

### 14.1 UI

- **模块**：DaMouUI
- **架构**：CommonUI（不是裸 UMG）— 用于输入路由、Activatable widget stack、Style 集中
- **UI 状态机**：UIStateMachine（ADR-0013），管 Modal / TransitionIn / TransitionOut
- **入口**：所有 UI 操作走 `UUIFacade`，不让业务模块直接 `CreateWidget`
- **不持有业务状态**：UI 是 view layer，状态在 Facade / Subsystem

### 14.2 Input

- **模块**：DaMouCore（基础）+ DaMouUI（UI 输入路由）
- **基础**：Enhanced Input（ADR-0001 已落地，Story-001/002 完成）
- **CommonUI 路由**：CommonUI 在 Modal UI 时自动截获 input，不需要手动 push IMC
- **PlayerControlStateMachine**：是事实源（ADR-0013），通过 `UDaMouInputSubsystem::SwitchContext` 切 IMC

### 14.3 Camera

- **模块**：DaMouCore（基础 SpringArm/Camera 组件配置）+ DaMouCombat（战斗锁定）
- **基础相机**：`USpringArmComponent + UCameraComponent` 挂 `ADaMouCharacter`
- **HD-2D 视角**：Demo 阶段固定 fixed-angle，正交或者透视 + 锁 yaw
- **战斗锁定（Lock-on）**：`UCombatLockOnComponent` 在 DaMouCombat；调 Facade 控制相机 lerp 到敌人

### 14.4 LockOn

- **模块**：DaMouCombat
- **触发**：PlayerControlStateMachine 进 Combat 状态时启用
- **目标选择**：感知扫描（GAS Target Data + 自定义 Trace）
- **相机驱动**：通过 `UCameraFacade`（如有）或者直接调 PlayerController 的 ViewTarget

---

## 15. Save / Asset Loading / Data-Driven (Section G)

### 15.1 存档（USaveFacade）

- **模块**：DaMouCore
- **格式**：JSON + Zstd（ADR-0002）
- **触发**：QuickSave / ManualSave / AutoSave (on Chapter Cleared)
- **保存什么**：
  - PlayerState 序列化（位置、属性快照 from AttributeSet）
  - WorldState（章节进度、敌人击杀、对话历史）
  - 时间系统（GameTimeMinutes、Period、Climate）
  - 不保存 UI 状态（重启回 MainMenu）

### 15.2 资源加载策略

| 资源类型 | 加载策略 | 时机 |
|---|---|---|
| 角色 Mesh + Anim | 同步加载 | 章节 Loading 期 |
| 敌人 Mesh + Anim | 异步加载 | 章节进入后 streaming |
| BGM / SFX | 异步加载 | AudioSystem 启动时（cue manifest） |
| GE / Ability 蓝图 | 同步加载 | DaMouCombat StartupModule |
| Dialogue DataTable | 同步加载 | 章节 Loading 期 |
| HD-2D 背景层 | streaming（按 LevelStream） | 进区域时 |

**禁止**：直接 `LoadSynchronous(SoftPath)` 在 Tick 路径。

### 15.3 数据驱动

- **DataTable**：数值（敌人属性、招式数值、对话）
- **CurveTable**：成长曲线（等级 → AttackPower）
- **Primary Data Asset**：复杂资产（角色配置、章节配置）
- **配置文件 Config/**：调优参数（Stamina 恢复率、相机距离）

---

*Document v2 — 2026-05-13 created, 2026-05-20 §12-15 added (Sections B/E/F/G)*
