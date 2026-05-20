# ADR-0013: StateMachine Kernel

> **Status**: Accepted
> **Date**: 2026-05-20
> **Author**: Claude Code (with ogurishun)
> **Domain**: Foundation / Core

---

## Context

项目里多个系统天然是状态机：

- **GameFlow**：Boot / MainMenu / InChapter / Paused / Quitting
- **Chapter**：Loading / Playing / Cutscene / Cleared / Failed
- **PlayerControl**：Exploration / Combat / Dialogue / Menu / Cutscene
- **UI Stack**：Idle / ModalShown / TransitionIn / TransitionOut
- **SaveLoad**：Idle / Saving / Loading / Error
- **Combat / Stance / AI** 内部也有更细的状态机

UE 自身提供：
- AnimGraph 的 StateMachine — 只能用于动画
- Behavior Tree — 决策树形态，不适合"清晰状态枚举 + 显式转换"的业务
- Gameplay State Tree — UE 5.7 已有，但偏 AI 场景，复杂

如果不抽象一层通用内核，每个系统会自己写一个 switch/case 状态机，代码风格、
错误处理、调试支持各不相同，维护成本高。

候选风格：
- **A**：纯 C++ 模板/接口 — 性能最佳、无 GC 开销、蓝图不可见
- **B**：UObject 派生 + 蓝图可扩展节点 — 灵活但 GC 和反射开销
- **C**：两层（C++ 内核 + UObject wrapper）— 代码量翻倍

---

## Decision

**采用方案 A：纯 C++ 通用状态机内核。**

业务侧用 C++ 实例化（如 `FChapterStateMachine`），蓝图通过 Facade 间接驱动状
态切换（如 `UChapterFacade::EnterChapter(ChapterID)` 内部调状态机）。

### 内核四要素

```cpp
// DaMouCore/Public/Core/StateMachine/StateContext.h
// 状态机上下文：业务侧自定义 payload（pointer/handle/value）
struct DAMOUCORE_API FDaMouStateContext
{
    // 业务自由附加：UObject 指针（弱引用）、自定义 struct 等
    TWeakObjectPtr<UObject> Owner;
    void* UserData = nullptr;  // 业务侧 cast 用
};

// DaMouCore/Public/Core/StateMachine/IStateNode.h
// 状态节点接口：纯虚契约
class DAMOUCORE_API IDaMouStateNode
{
public:
    virtual ~IDaMouStateNode() = default;
    virtual FName GetStateId() const = 0;
    virtual void OnEnter(FDaMouStateContext& Ctx) {}
    virtual void OnExit(FDaMouStateContext& Ctx) {}
    virtual void OnTick(FDaMouStateContext& Ctx, float DeltaTime) {}
};

// DaMouCore/Public/Core/StateMachine/StateTransitionRule.h
// 转换规则：源 → 目标，可附条件谓词
struct DAMOUCORE_API FDaMouStateTransitionRule
{
    FName FromState;
    FName ToState;
    // 可选条件：返回 true 时允许转换
    TFunction<bool(const FDaMouStateContext&)> Predicate;
};

// DaMouCore/Public/Core/StateMachine/StateMachine.h
// 状态机主体：注册节点 + 规则 + 驱动
class DAMOUCORE_API FDaMouStateMachine
{
public:
    void RegisterState(TSharedRef<IDaMouStateNode> Node);
    void RegisterTransition(const FDaMouStateTransitionRule& Rule);

    void Start(FName InitialState, FDaMouStateContext Ctx);
    void Tick(float DeltaTime);
    void Stop();

    // 主动请求转换；返回是否被接受（不存在的规则 / Predicate 拒绝 → false）
    bool RequestTransition(FName ToState);

    FName GetCurrentState() const { return CurrentState; }
    FName GetPreviousState() const { return PreviousState; }

    // 事件钩子：onTransition broadcast
    DECLARE_MULTICAST_DELEGATE_TwoParams(FOnStateChanged, FName /*From*/, FName /*To*/);
    FOnStateChanged OnStateChanged;

private:
    TMap<FName, TSharedRef<IDaMouStateNode>> States;
    TArray<FDaMouStateTransitionRule> Transitions;
    FDaMouStateContext Context;
    FName CurrentState = NAME_None;
    FName PreviousState = NAME_None;
    bool bRunning = false;
};
```

---

## 业务实例化策略

每个业务域有自己的状态机封装类（**不**派生 FDaMouStateMachine，而是**持有**）：

```cpp
// 例：DaMouWorld/Public/Chapter/ChapterStateMachine.h
class DAMOUWORLD_API FChapterStateMachine
{
public:
    void Init(UObject* Owner);  // 注册节点和规则
    void Tick(float Dt);
    void EnterChapter(FName ChapterId);
    void CompleteChapter();
    void FailChapter();

private:
    FDaMouStateMachine Core;
    // chapter 自己的 transient 数据
};
```

### 5 个业务状态机优先级

| 业务状态机 | 模块 | 状态枚举（草案） | 优先级 |
|---|---|---|---|
| **GameFlowStateMachine** | DaMouFinalFantasy (Game 壳) | Boot / Loading / MainMenu / InChapter / Paused / Quitting | P0 |
| **ChapterStateMachine** | DaMouWorld | Idle / Loading / Playing / Cutscene / Cleared / Failed | P0 |
| **PlayerControlStateMachine** | DaMouCore (Input + Combat 协作) | Exploration / Combat / Dialogue / Menu / Cutscene | P1 |
| **UIStateMachine** | DaMouUI | Idle / Modal / TransitionIn / TransitionOut | P1 |
| **SaveLoadStateMachine** | DaMouCore (Save) | Idle / Saving / Loading / Error | P2 |

> **不**为每个 Subsystem 强行加状态机；只在状态/转换确实需要被显式建模时才用。
> Combat 内部的"普通攻击 → 弹反 → 反击"序列更适合做 GAS Tag-based，不一定要 FSM。

---

## 与现有系统的协作

### 与 Input Context（Story-002）

`UDaMouInputSubsystem::CurrentContext` 和 PlayerControlStateMachine 是同一份信
息的两个视角。决议：

- PlayerControlStateMachine **是事实源**（authoritative）
- `UDaMouInputSubsystem::SwitchContext()` 由 PlayerControlStateMachine 的
  `OnEnter()` 调用，**不**反向（不允许 InputSubsystem 直接驱动 PlayerControl 状态）
- 战斗触发器/对话触发器调 `PlayerControlStateMachine::Request(Combat)`，由它再驱动 InputSubsystem

### 与 GAS（ADR-0014）

GAS 用 GameplayTag 表达状态（`State.InCombat`、`State.Stunned`），与本状态机
是两层不同粒度：

- **本状态机**：粗粒度业务流（章节、UI、保存）— 显式枚举，转换规则
- **GAS Tag**：细粒度战斗内状态（受击、暴露、霸体）— 不必显式枚举

战斗状态机存在感最低（GAS 已经能表达），不在 P0/P1 列表。

---

## Consequences

### 正面

- 零 UObject 开销，Tick 路径无反射查找
- 业务侧能写普通 C++ 单元测试（不需要 GEngine / Outer）
- 5 个业务状态机共享同一套契约和调试支持（OnStateChanged delegate 可统一接 logger）
- 状态/转换可视化以后做（DOT/Mermaid 输出）很容易

### 负面

- 蓝图不可直接 add custom state node — 业务侧需要补 Facade 接口（这是有意的，
  防止策划在蓝图里加状态导致测试覆盖不足）
- 没有可视化状态图编辑器（按需后做工具）
- TFunction Predicate 不是 UPROPERTY，状态机不能直接序列化进存档；
  序列化只存当前状态名，反序列化时业务侧重新构建 transitions

### 中性

- 状态机实例非线程安全：默认 game thread 内使用，业务侧不要从 worker thread 调

---

## Debug Support（实现时一并做）

- `OnStateChanged` 默认连一个 `UE_LOG(LogDaMou, Log, ...)` 钩子
- 提供 `FDaMouStateMachine::ToDebugString()` 输出当前状态 + 历史
- 控制台命令 `DaMou.SM.Dump <name>` 列出指定状态机的当前状态（实现时绑定到 console command）

---

## Alternatives Considered

### Alt B：UObject 派生 + 蓝图可扩展节点

**否决理由**：策划在蓝图加状态难做穷尽测试；GC 开销在 Tick 路径不必要；
本来就有 Facade 隔离层，蓝图可见性放在 Facade 一级足够。

### Alt C：两层（C++ 内核 + UObject wrapper）

**否决理由**：代码量翻倍但收益有限；蓝图驱动状态机的场景太少，不值得双层。

### Alt D：直接用 UE 5.7 StateTree

**否决理由**：

- StateTree 偏 AI 决策场景，业务流形态不匹配
- 学习曲线陡，文档稀缺
- 锁定 UE 版本（5.5+ 才稳定）
- 我们要的"显式状态枚举 + 转换规则"用 FSM 表达更直接

---

## Open Items

- 状态机的层次（HSM, Hierarchical）：暂不支持父子状态。如果未来 ChapterStateMachine 需要 substate（Loading/Loaded），用嵌套 FDaMouStateMachine 实例而不是 HSM
- 串行/并行状态机协调：暂不内置，业务侧自己 own 多个实例

---

## References

- ADR-0001 — Enhanced Input（InputContext 与 PlayerControlStateMachine 协作）
- ADR-0012 — Facade Layer（蓝图通过 Facade 访问业务状态机）
- ADR-0014 — GAS Backbone（细粒度 Tag-based 状态由 GAS 承载）
- [[story-002-done-mode-switching]] — InputContext 切换语义
