# 踏沙行 ARPG 底层架构设计草案

> 状态：会话中草案，未完成正式分段评审
> 日期：2026-05-14
> 当前引擎前提：Unreal Engine 5.7

## 本次会话已确认前提

- 项目类型：中大型 ARPG
- 联机方向：单机优先，但未来不堵轻联机
- 成长方向：中成长
- 关卡结构：章节式关卡
- 战斗/成长框架：使用 GAS
- 实现方式：C++ 主导，Blueprint 只做配置和表现
- 当前目标：先设计项目级底层架构，再细化为实现计划

## 已阅读的设计文档范围

来源目录：
- `D:\uedemo\DaMouPro\施工设计文档`

本次已读取的关键文档：
- `BUILD-PLAN.md`
- `文档目录说明.md`
- `gdd/game-concept.md`
- `gdd/systems-index.md`
- `架构文档/architecture.md`
- `架构文档/control-manifest.md`
- `架构文档/adr-0001-enhanced-input.md`
- `架构文档/adr-0002-save-format.md`
- `架构文档/adr-0003-parry-detection.md`
- `架构文档/adr-0005-enemy-ai-architecture.md`
- `架构文档/adr-0008-movement-system.md`
- `架构文档/adr-0009-stance-system.md`

## 从现有文档提炼出的核心判断

现有文档已经把以下内容定义得比较细：
- 核心系统列表
- Foundation / Core / Feature 分层思路
- 多个系统级 ADR
- 章节式 Demo / Vertical Slice 范围

但当前仍缺一层真正落到 UE 工程骨架上的“项目级底层架构”，主要缺口包括：
- UE 生命周期分工
- 运行时模块边界
- GAS 在项目中的主干位置
- 章节关卡、世界状态、存档恢复的主流程
- UI / Input / Camera / LockOn 的落点
- 面向未来轻联机的权限边界

## 已给出的架构路线

### 方案 1：轻量单体架构

- 一个主 `Game` 模块承载大部分运行时逻辑
- 通过少量 `Subsystem` 协调系统
- 优点：起步快
- 缺点：中后期容易膨胀成大模块，维护成本高

### 方案 2：分层模块化主工程

- 一个很薄的 `Game` 壳模块
- 拆分稳定运行时模块，例如：
  - `Core`
  - `Combat` / `GAS`
  - `World`
  - `Narrative`
  - `UI`
  - `AI`
  - `Editor`
- 优点：最符合当前项目规模和演进方向
- 缺点：前期需要先把边界定清

### 方案 3：插件化 + GameFeatures-first

- 主要系统和章节都插件化或 Game Feature 化
- 优点：解耦最强
- 缺点：对当前阶段偏重，收益不匹配成本

## 当前推荐路线

推荐采用：**方案 2，分层模块化主工程**

推荐理由：
- 适合中大型 ARPG
- 适合 GAS 主干
- 适合章节式关卡
- 适合 C++ 主导开发
- 未来做轻联机时不用推翻核心结构
- 比全面插件化更克制，前期成本可控

## 已明确的设计原则

- 不堆全局 Manager
- 不把所有逻辑都塞进 Subsystem
- 不一开始全面 GameFeatures 化
- 用 GAS 承担属性、技能、状态效果、伤害结算、标签状态
- 用 UE 原生生命周期承接项目骨架
- 保留现有文档的 Foundation / Core / Feature 思路，但必须落成 UE 模块和对象职责

## 本次会话新增确认

- 已明确需要再封一层项目应用层（Facade 层）
- 已选择 Facade 方案 B：
  - 统一入口
  - 隔离 UE / GAS 细节
  - 给蓝图和策划稳定接口
- 已明确需要状态机模板，但不是一个统管全项目的超级状态机
- 状态机应该是“通用内核 + 各业务域实例化”
- 计划先做轻量状态机内核，再挂到不同 Facade / 模块上

## 已确认的 Facade 方向

优先级最高的 Facade：
- `UGameAppFacade`
- `UCombatFacade`
- `UUIFacade`
- `UChapterFacade`
- `USaveFacade`
- `UProgressionFacade`

## 已确认的状态机方向

通用内核：
- `FStateMachine`
- `IStateNode`
- `FStateContext`
- `FStateTransitionRule`

优先实例化的业务状态机：
- `GameFlowStateMachine`
- `ChapterStateMachine`
- `PlayerControlStateMachine`
- `UIStateMachine`
- `SaveLoadStateMachine`

## 明天继续的下一步

1. 先写 Facade 层的职责表
2. 再写状态机模板的文件拆分和调用关系
3. 然后把它们和 UE 生命周期、GAS、章节结构接起来

## 下一步分段设计顺序

1. 项目模块划分
2. UE 生命周期职责分配
3. GAS 战斗主干
4. 章节关卡与世界状态
5. UI + Input + Camera + LockOn
6. 存档、资源加载、数据驱动

## 备注

- 当前草案仅保存会话进度，不代表正式定稿
- 正式设计文档应在后续分段确认后再收敛成完整版本
