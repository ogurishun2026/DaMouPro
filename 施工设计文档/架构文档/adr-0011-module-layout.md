# ADR-0011: Project Module Layout

> **Status**: Accepted
> **Date**: 2026-05-20
> **Author**: Claude Code (with ogurishun)
> **Domain**: Project Architecture / Engineering

---

## Context

项目当前所有 runtime 代码集中在单一模块 `DaMouFinalFantasy/`，测试在
`DaMouFinalFantasyTests/`。随着系统逐步落地（Input → GameInstance →
StateMachine → Facade → GAS → Combat → Save → AI → UI），单模块会迅速膨胀，
表现为：

- 编译时间线性增长，单文件改动触发全模块 PCH/Build Graph 重算
- 系统间循环依赖难以静态约束（编译器无法阻止 UI/Narrative 互 include）
- 中后期改造代价（拆模块要动 include path、Build.cs、GENERATED 文件）

候选路线（沿用底层架构草案 2026-05-14）：

1. **轻量单体**：一个 Game 模块 + 少量 Subsystem 协调
2. **分层模块化主工程**：薄 Game 壳 + 稳定 runtime 模块拆分
3. **插件化 + GameFeatures-first**：主要系统/章节都插件化

---

## Decision

**采用方案 2：分层模块化主工程。**

### 模块清单（8 个 Runtime + 1 个 Editor + 1 个 Tests）

| 模块 | 类型 | 职责 | 承载 |
|---|---|---|---|
| **DaMouFinalFantasy** | Runtime / Primary | 启动壳：GameInstance / GameMode / PlayerController；不放业务逻辑 | — |
| **DaMouCore** | Runtime | Input、Save、Audio、Log、StateMachine 内核、Facade 基类、纯工具 | Input/Audio/Save 系统 |
| **DaMouCombat** | Runtime | GAS（AttributeSet/Ability/GameplayEffect）、Stance、Parry、DamageCalc | DamageCalc/StanceSystem/CombatParry |
| **DaMouWorld** | Runtime | Chapter、Time、Climate、World Partition 集成 | TimeSystem |
| **DaMouNarrative** | Runtime | Dialogue、（未来）Quest | DialogueSystem |
| **DaMouAI** | Runtime | BehaviorTree 节点、Perception、Enemy AI 逻辑 | EnemyAI |
| **DaMouUI** | Runtime | UMG widget、HUD、Menu、CommonUI 输入路由 | — |
| **DaMouEditor** | Editor | 自定义资产编辑器、Details Customization、工具 | — |
| **DaMouFinalFantasyTests** | DevelopmentEditor | Automation 测试 | — |

> MovementSystem 跨 Combat（战斗机动）和 Core（基础移动）：基础移动放
> **DaMouCore**，战斗专属（Combat Lock-on、Dodge i-frame）放 DaMouCombat。

### 依赖图（无环 / 单向）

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

### 依赖规则（硬约束，写入 control-manifest）

- ❌ **禁止反向依赖**：Core 不 include Combat；Combat 不 include World/UI/Narrative/AI
- ❌ **禁止平级依赖**：UI / Narrative / World / AI 之间不互相 include，必须通过 Facade（位于 Core）协调
- ✅ Combat 可依赖 Core；AI 可依赖 Core 和 Combat
- ✅ Game 壳是唯一可以 include 全部 runtime 模块的位置
- ✅ Editor 模块挂 `WhitelistPlatforms = [Win64]`、`LoadingPhase = PostEngineInit`，仅 Editor target 编译

### 三层逻辑分层（保留为模块内子目录约定）

v1 的 Foundation / Core / Feature 不消失，作为**模块内 `Public/`、`Private/` 的子目录约定**：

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

DaMouCombat 同样可按需分层（Foundation=纯函数 DamageCalc；Core=AttributeSet/Ability 基类；Feature=Parry/Stance 业务）。

**用途**：初始化顺序、心智模型、文档检索 — 三层依然有意义。**不再作为模块物理边界。**

### 命名前缀

- 模块名 `DaMou` 前缀
- C++ 类型保留 UE 标准前缀（`U`/`A`/`F`/`E`/`I`），项目命名空间紧随其后：`UDaMouCoreSubsystem`、`ADaMouGameMode`、`FDaMouDamageRequest`

---

## Migration Plan（一次性执行）

> 当前状态：所有代码在 `Source/DaMouFinalFantasy/`，测试在 `Source/DaMouFinalFantasyTests/`。

**Step 1 — 建 DaMouCore 模块骨架**：
- 新建 `Source/DaMouCore/{Public,Private}/{Foundation,Core,Feature}/`
- 新建 `Source/DaMouCore/DaMouCore.Build.cs`，PCH 用 Explicit
- `.uproject` Modules 加 DaMouCore（与 DaMouFinalFantasy 同级）
- `DaMouFinalFantasy.Build.cs` PublicDependencyModuleNames 加 DaMouCore

**Step 2 — 迁文件**（按依赖反向迁，先迁底层）：
- `DaMouLog.h/.cpp` → `DaMouCore/Public(Private)/Foundation/`
- `Input/UDaMouInputConfig.*` → `DaMouCore/.../Core/Input/`
- `Input/UDaMouInputSubsystem.*` → `DaMouCore/.../Core/Input/`
- `GameInstance/UDaMouGameInstance.*` 暂留 DaMouFinalFantasy（Game 壳职责）
- `GameInstance/UDaMouCoreSubsystem.*` → `DaMouCore/.../Core/`

**Step 3 — 修 `#include` 路径**：所有引用 `DaMouLog.h` 等的地方改路径

**Step 4 — 跑测试**：13 个 Automation 测试必须全 PASS

**Step 5 — git commit**：迁移作为单独 commit（不混入新功能）

**先不建** DaMouCombat / DaMouWorld / DaMouNarrative / DaMouAI / DaMouUI —
等首个功能落到该模块时再建，避免空模块。

---

## Consequences

### 正面

- 物理边界由 UBT 强制：UI/Narrative 想互 include 编译就失败
- 编译颗粒度变细：改 Input 不重编 Combat/World
- 中后期演进低成本：加新 Runtime 模块只需写 Build.cs + 进 .uproject
- 与 v1 文档（Foundation/Core/Feature 三层）兼容，**心智模型不变**，只是物理化

### 负面

- 单次迁移成本：~30 min（含编译验证 + 测试回归）
- 跨模块加 UFUNCTION 必须关 Editor 全编（Live Coding 不支持），见 [[story-002-done-mode-switching]]
- 8 个模块比 1 个模块需要更多 Build.cs 维护

### 中性

- Editor 模块未来必要时再建（当前没有自定义编辑器需求）

---

## Alternatives Considered

### Alt 1：轻量单体架构（方案 1）

**否决理由**：

- 中后期会膨胀为 50+ 文件的单一巨石模块
- 系统间循环依赖只能靠纪律约束，无编译期保障
- 拆出去的代价比一开始就拆要高（需要改大量 include 路径）

### Alt 2：GameFeatures-first 插件化（方案 3）

**否决理由**：

- GameFeatures 适合"内容包/章节解耦"，不适合"系统层耦合解耦"
- 当前阶段没有"按需动态加载"的需求
- 学习曲线陡，对独立开发者不匹配
- **延后到 vertical slice**：未来章节内容（Chapter01/Chapter02）可考虑用 GameFeatures 打包

---

## Open Items（不阻塞 Accepted）

- DaMouCombat 何时建：等第一个 GAS Attribute 或 DamageCalc 公式落地时
- DaMouEditor 何时建：等第一个 Asset Customization 或 Editor Tool 需求出现
- 跨模块 PCH 共享策略：暂用 Explicit PCH，未来如有需要再评估 SharedPCH

---

## References

- `底层架构设计文档/2026-05-14-da-mou-arpg-architecture-draft.md` — 原始草案
- `施工设计文档/架构文档/architecture.md` §2 — v2 已落地模块清单
- [[ue-tests-module-not-autoloaded]] — 测试模块 Target.cs + .uproject 双声明陷阱
- [[story-002-done-mode-switching]] — 跨模块 UFUNCTION Live Coding 限制
