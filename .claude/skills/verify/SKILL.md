---
name: verify
description: 验证 C++ 代码语法和编译准备的技能。使用 clang-tidy 做静态分析，UBT 完整编译耗时长作为备用。
---

# 验证代码

对 C++ 代码进行快速语法检查，适用于提交前或频繁迭代时。

## 工具

- **clang-tidy**: `C:/Program Files/LLVM/bin/clang-tidy.exe`
- **UE5 标准**: C++20 (`-std=c++20`)

## 步骤

### 1. 基础语法检查
- 确认 `GENERATED_BODY()` 在类定义的正确位置
- 确认 `UCLASS()/USTRUCT()/UFUNCTION()` 等宏正确闭合
- 确认头文件 `#pragma once` 或 include guard 存在
- 确认没有明显的悬空指针或未初始化的成员

### 2. clang-tidy 静态分析
对修改的 `.cpp` 或 `.h` 文件运行：
```
clang-tidy.exe -checks='clang-diagnostic-*,performance-*,readability-*,modernize-*' source.cpp -- -std=c++20 -I"path/to/Engine/Source" -isystem "path/to/Engine/Source/Runtime/Core/Public"
```

常用检查项：
- `clang-diagnostic-*`: 编译器警告
- `performance-*`: 性能相关（不推荐的范围-for 循环等）
- `readability-*`: 代码可读性（const 引用、命名等）
- `modernize-*`: 现代 C++ 特性（unique_ptr、nullptr 等）

### 3. UE5 规范检查
- 类名是否以 `F` 开头（接口以 `I` 开头）
- 布尔成员是否以 `b` 开头
- public/private/protected 访问权限是否合理
- UPROPERTY 是否标注了合适的 meta（如 `EditAnywhere`, `BlueprintReadWrite`）

### 4. 依赖检查
- #include 语句是否完整
- 模块依赖是否在 *.Build.cs 中声明
- forward declaration 是否正确使用

### 5. 输出报告
- 发现的问题列表（按严重程度）
- 修复建议
- 是否需要进入 UE Editor 做进一步验证

## 限制

- clang-tidy 不理解 UE 宏的完整语义，只检查通用 C++ 模式
- UBT 完整编译仍是最可靠的验证方式（但耗时）
- 主要覆盖静态可发现的问题

## 使用场景

- 写完一段代码后想要快速检查
- 提交代码前的自查
- 每次小的改动后的基础验证
