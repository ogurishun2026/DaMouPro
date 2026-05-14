# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

- **项目类型**: Unreal Engine 5.7 C++ 游戏项目
- **项目名称**: DaMouFinalFantasy
- **项目路径**: `RuntimePro/DaMouFinalFantasy/`
- **团队规模**: 独立开发（一个人）
- **学习阶段**: 边做边学 UE5，设计文档由另一个 agent 负责

## 构建命令

Unreal Engine 项目使用 UnrealBuildTool (UBT) 构建，主要方式：

- **开发构建**: 通过 Unreal Editor 或 `Build.bat` 脚本
- **UBT 路径**: `Engine/Build/BatchFiles/Build.bat`
- **命令行示例**: `RunUBT.bat Development Build -Project=DaMouFinalFantasy.uproject`

注意：UBT 完整编译耗时长（几分钟到几十分钟），不适合作为频繁的 hook。

## UE5 编码习惯

遵循 Unreal Engine 标准的 C++ 编码规范：

### 命名约定
- **类/结构体**: `F` 前缀（例: `FMyClass`）
- **接口类**: `I` 前缀（例: `IMyInterface`）
- **枚举**: `E` 前缀（例: `ECharacterState`）
- **布尔**: `b` 前缀（例: `bIsActive`）
- **成员变量**: `F`/`E` 等对应类型前缀，或不加前缀但用 `m_` / `_` 区分
- **接口方法**: 以 `I` 开头的命名风格

### 常用宏
- `UCLASS()` — UPROPERTY 会暴露到蓝图
- `USTRUCT()` — 结构体
- `UFUNCTION()` — 函数暴露到蓝图
- `GENERATED_BODY()` — 替代旧的 `GENERATED_UCLASS_BODY()` 等
- `UPROPERTY()` — 蓝图可编辑属性
- `UFUNCTION(BlueprintCallable)` — 蓝图可调用函数
- `UPROPERTY(EditAnywhere, BlueprintReadWrite)` — 常见属性标记

### 模块组织
-  gameplay 逻辑放在 `Source/DaMouFinalFantasy/` 目录
-  配置文件在 `Config/` 目录
-  游戏内容在 `Content/` 目录

## 工作流程

1. **需求来源**: 设计文档在别的 agent 那边，实现前先查阅理解需求
2. **开发过程**: 边做边学，虚幻引擎不熟悉的地方可以搜索文档或实验
3. **代码实现**: 按照 UE5 编码习惯写 C++，使用 `*.Build.cs` 管理模块依赖

## Git 和 GitHub

- **远程仓库**: https://github.com/ogurishun2026/DaMouPro.git
- **克隆后首次构建**: 需要先获取引擎依赖，可能需要从 Epic Games Launcher 链接引擎

### 上传规则（必读）
- **美术资源**: 不上传（Content/ 目录已忽略）
- **文档**: 上传前必须跟我确认
- **代码/数据/配置文件**: 可以上传

### 提交流程
1. 确认要提交的文件（`git status`）
2. 确认没有误提交美术资源
3. 提交信息简洁，说明本次做了什么

## Mem0 记忆层

项目已集成 **mem0** 记忆层（`mem0/` 子目录），用于 AI 持久化记忆存储和检索。

- **插件位置**: `mem0/mem0-plugin/`
- **MCP 服务**: `https://mcp.mem0.ai/mcp/`
- **需要**: `MEM0_API_KEY` 环境变量（见下方配置）

### 配置 MEM0_API_KEY

1. 到 [app.mem0.ai/dashboard/api-keys](https://app.mem0.ai/dashboard/api-keys) 创建 API Key
2. 添加到系统环境变量：
   - Windows: `setx MEM0_API_KEY "m0-your-api-key"` (新命令行窗口生效)
3. 验证：`echo %MEM0_API_KEY%`

### mem0 用途
- 保存和检索跨会话的项目记忆
- 搜索之前的学习内容
- 为 AI 提供持久化上下文

详细用法见 `mem0/mem0-plugin/skills/mem0/SKILL.md`

## C++ 代码检查

项目已安装 **clang-tidy** (LLVM 22.1.5)，用于静态分析 C++ 代码。

- **路径**: `C:/Program Files/LLVM/bin/clang-tidy.exe`
- **常用命令**: `clang-tidy.exe -checks='*' source.cpp`
- UE5 代码需要添加 `-- -std=c++20` 等编译参数

注意：UBT 完整编译耗时长，clang-tidy 作为轻量级检查工具。

## 参考资料

- Unreal Engine 文档: https://docs.unrealengine.com/
- UE5 C++ 编程指南: https://docs.unrealengine.com/5.0/en-US/programming-with-cplusplus-in-unreal-engine/
