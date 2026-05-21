# ADR-0012: Facade Layer (Application Layer)

> **Status**: Accepted
> **Date**: 2026-05-20
> **Author**: Claude Code (with ogurishun)
> **Domain**: Application Architecture

---

## Context

ADR-0011 把项目按 8 个 runtime 模块拆开，但模块之间的协作仍然需要某种统一入口。
直接让 UI 模块 include Combat 的 AttributeSet 头文件、或者让蓝图直接调
`UAbilitySystemComponent::ApplyGameplayEffectSpecToSelf()` 会带来两个问题：

1. **UE / GAS 实现细节穿透到上层**：今天用 GAS、明天换内置 AttributeComponent，
   所有调用方都要改
2. **蓝图/策划面对 UE C++ 巨大 API surface**：UI 蓝图不应该看到
   `FActiveGameplayEffectHandle` 这种细节

需要一层"项目应用层"做：
- 统一入口（一个动词，一个 facade）
- 隔离 UE/GAS 细节（上层只面对 `FDaMouDamageRequest` / `FDaMouDamageResult`，不面对 GAS 类型）
- 给蓝图和策划稳定接口（接口比内部实现稳定得多）

候选风格：
- **A**：纯 C++ 接口 `ICombatFacade` + 实现分离 — 蓝图不可见
- **B**：UObject 派生 + GameInstanceSubsystem 持有 — 蓝图可见、SaveGame 友好
- **C**：全部 Facade 直接是 GameInstanceSubsystem — 自动注册，但 6 个 facade 都 subsystem 有点重

---

## Decision

**采用方案 B：UObject 派生 + GameInstanceSubsystem 持有。**

Facade 是 `UObject` 派生类（不是 Subsystem），由 `UDaMouGameInstance` 在
`Init()` 阶段创建并持有 `UPROPERTY()` 引用。访问入口统一通过 GameInstance
获取。

### 实现模板

```cpp
// DaMouCore/Public/Feature/Facade/DaMouFacadeBase.h
UCLASS(Abstract)
class DAMOUCORE_API UDaMouFacadeBase : public UObject
{
    GENERATED_BODY()
public:
    virtual void Initialize() {}
    virtual void Shutdown() {}
    virtual FName GetFacadeName() const PURE_VIRTUAL(GetFacadeName, return NAME_None;);
};

// DaMouCore/Public/Feature/Facade/GameAppFacade.h
UCLASS(BlueprintType)
class DAMOUCORE_API UGameAppFacade : public UDaMouFacadeBase
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
    void QuitToMainMenu();

    UFUNCTION(BlueprintPure, Category = "DaMou|GameApp")
    bool IsInChapter() const;

    virtual FName GetFacadeName() const override { return TEXT("GameApp"); }
};
```

### GameInstance 持有

```cpp
// DaMouFinalFantasy/Public/GameInstance/DaMouGameInstance.h
UCLASS()
class DAMOUFINALFANTASY_API UDaMouGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;

    UFUNCTION(BlueprintCallable, Category = "DaMou|Facade")
    UGameAppFacade* GetGameAppFacade() const { return GameAppFacade; }

    // 其它 5 个 Facade 同上...

private:
    UPROPERTY()
    TObjectPtr<UGameAppFacade> GameAppFacade;
    // ...
};
```

---

## Facade 清单（6 个）

| Facade | 模块 | 职责 | 上游消费者 |
|---|---|---|---|
| **UGameAppFacade** | DaMouCore | 应用级控制：退到菜单、暂停、退出、切语言 | UI、Game 壳 |
| **UCombatFacade** | DaMouCore（接口）/ DaMouCombat（实现注入） | 伤害申请、状态效果挂载、属性查询；隔离 GAS 细节 | UI、AI、Narrative |
| **UUIFacade** | DaMouCore | 推/弹 UI 栈、HUD 显隐、Modal 提示 | 所有需要弹 UI 的模块 |
| **UChapterFacade** | DaMouCore（接口）/ DaMouWorld（实现注入） | 章节进入/退出、章节状态查询、章节关卡加载 | Narrative、Save、Game 壳 |
| **USaveFacade** | DaMouCore | QuickSave / ManualSave / Load / 槽位管理；隔离 USaveGame 细节 | UI、Game 壳、所有需要持久化的模块 |
| **UProgressionFacade** | DaMouCore（接口）/ DaMouCombat 或 DaMouWorld（实现注入） | 经验/等级/招式解锁/剧情 flag；策划稳定接口 | UI、Narrative、Combat |

### 接口/实现分离（用于跨模块场景）

DaMouCombat / DaMouWorld 不能反向被 DaMouCore include（见 ADR-0011），
所以 `UCombatFacade` / `UChapterFacade` / `UProgressionFacade` 采用：

- **接口类**放 `DaMouCore`（`UDaMouCombatFacade` 抽象 + 静态注册点）
- **具体实现**放下游模块（`UDaMouCombatFacadeImpl` 在 DaMouCombat，自己 register-self）
- GameInstance Init 阶段：DaMouCore 提供接口，下游模块 Startup 时把自己注册成实现

具体注册机制用 UE 反射 + ClassDefaultObject 查找，或显式 Module Startup 调
`UDaMouGameInstance::RegisterCombatFacade(NewObject<UDaMouCombatFacadeImpl>(this))`。

> **2026-05-21 落地说明**：当前阶段 UCombatFacade / UChapterFacade / UDaMouSaveFacade
> 都暂以"具体 UCLASS 直接放下游模块（DaMouCombat / DaMouWorld）"的形式落地，
> **未做接口/实现分离**。理由：
> - 当前没有任何跨模块消费者：UI/Narrative/AI 模块还未建，Game 壳是唯一持有方
> - GameInstance 直接 NewObject 具体类够用，无需注册机制
> - 强行把 SaveFacade 接口放 Core 但实现放 Combat 会让"AttributeSet 拷贝"逻辑
>   被一层抽象切开，YAGNI
>
> **迁移触发条件**：
> 1. 首个非持有模块需要调用 Facade（UI 想 ApplyDamage / Narrative 想 BeginChapter）→ 抽 Core 接口
> 2. 单测希望 mock Facade → 抽 Core 接口
>
> 关联实现：
> - `DaMouCombat/Feature/Facade/CombatFacade.h` 注释里有同样说明
> - `DaMouWorld/Feature/Facade/ChapterFacade.h` 暂直接派生 UDaMouFacadeBase
> - `DaMouCombat/Feature/Facade/DaMouSaveFacade.h` 暂放 Combat 而非 Core（注释解释）

---

## 生命周期

```
UDaMouGameInstance::Init()
  1. Super::Init()                 ← UE 引擎初始化 Subsystem
  2. 创建 GameAppFacade            ← NewObject<UGameAppFacade>(this)
  3. 创建 UIFacade
  4. 创建 SaveFacade
  5. 各 Facade Initialize()         ← 内部状态准备好
  6. 等下游模块 StartupModule 注入 ← Combat/World/Progression 实现

UDaMouGameInstance::Shutdown()
  逆序 Shutdown()
  释放引用 (UE GC 清理)
  Super::Shutdown()
```

---

## Facade vs Subsystem vs UObject 直接 NewObject

| 维度 | Facade (本方案) | GameInstanceSubsystem | 裸 UObject |
|---|---|---|---|
| 自动注册 | ❌（GameInstance 手动 new） | ✅（反射） | ❌ |
| 蓝图可见 | ✅ | ✅ | ✅ |
| 生命周期受控 | ✅（GameInstance 范围） | ✅（GameInstance 范围） | ⚠️ 自己管 |
| 接口实现可分离 | ✅（抽象 UCLASS + 具体派生） | ⚠️ Subsystem 不擅长抽象 | ✅ |
| 数量适配 | ✅ 6-10 个理想 | ⚠️ 超过 5 个嫌重 | — |
| Save 友好 | ✅ UPROPERTY + serializer | ⚠️ Subsystem 不直接序列化 | ✅ |

---

## Consequences

### 正面

- 上层只面对 `UCombatFacade::ApplyDamage(Target, FDaMouDamageRequest)`，不接触 GAS
- 蓝图能看见、能调用、能在策划手里安全使用
- 未来 GAS 换实现（比如换成自研 AttributeComponent）只改 Facade 实现层
- 单元测试可以 mock Facade（接口/实现分离的 3 个 facade 尤其方便）

### 负面

- 多一层间接：动作触发链多一跳 `BP → Facade → GAS`
- 跨模块 Facade 的实现注入需要谨慎管理启动顺序
- 6 个 Facade 加上 GameInstance 持有引用，启动序列稍复杂

### 中性

- Facade 接口稳定 ≠ Facade 是 god class：每个 Facade 仍要保持职责单一，
  禁止把 "Combat + UI + Save" 都塞进一个 Facade

---

## Alternatives Considered

### Alt A：纯 C++ 接口 `ICombatFacade`

**否决理由**：蓝图不可见。项目目标是策划/蓝图能用稳定接口，纯 C++ 接口达不到。

### Alt C：全部 Facade 直接是 GameInstanceSubsystem

**否决理由**：

- 6 个 Subsystem 启动顺序难控（Subsystem 之间没有显式 Initialize Order）
- Subsystem 不擅长"接口/实现分离"（抽象 Subsystem 仍会被引擎注册）
- 接口稳定性是 Facade 的核心价值，Subsystem 的 ShouldCreate / Initialize
  契约不为这个目的设计

---

## Open Items

- Facade 注册时机：用 `IModuleInterface::StartupModule()` 还是 `UDaMouGameInstance::OnStart()`？倾向前者
- Facade 与 Tag 的关系：是否每个 Facade 持有自己的 GameplayTagContainer？
- SaveFacade 与 USaveGame 的具体形状：见 ADR-0002

---

## References

- ADR-0011 — Module Layout
- ADR-0014 — GAS Backbone（Facade 是 GAS 唯一对外面）
- [[framework-skeleton-done]] — UE 风格 framework 封装心智模型
