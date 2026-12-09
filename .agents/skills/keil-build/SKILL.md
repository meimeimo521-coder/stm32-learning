---
name: keil-build
description: >-
  Compile Keil5 MDK STM32 projects (*.uvprojx) in this workspace from the command line
  and inspect compiler errors and warnings. Use this skill whenever C/H source files in
  a Keil5 project are created or modified, or when the user asks to build, compile,
  rebuild, or verify a STM32 project.
---

# Keil5 命令行自动编译检查

本技能用于调用本机安装的 Keil5（自动探测 `UV4.exe` 位置）静默编译工作区中的 STM32 工程，自动输出编译日志并在完成后清理临时日志文件。

## 使用方法

运行配套脚本 [keil_build.ps1](./scripts/keil_build.ps1)，传入工程目录名或 `.uvprojx` 路径：

```powershell
# 增量编译（默认，速度快）
powershell -ExecutionPolicy Bypass -File .agents\skills\keil-build\scripts\keil_build.ps1 -ProjectPath "4-2 旋转编码器"

# 全量重编（修改了头文件宏定义或怀疑缓存问题时使用）
powershell -ExecutionPolicy Bypass -File .agents\skills\keil-build\scripts\keil_build.ps1 -ProjectPath "4-2 旋转编码器" -Rebuild

# 手动指定 UV4.exe 路径（当自动探测未命中非常规安装目录时）
powershell -ExecutionPolicy Bypass -File .agents\skills\keil-build\scripts\keil_build.ps1 -ProjectPath "4-2 旋转编码器" -Uv4Path "<Keil5安装目录>\UV4\UV4.exe"
```

## 重要注意事项

1. **执行模式**：Keil5 工具链通常安装在工作区外部，在沙盒内可能被拦截子进程调用（`CreateProcess failed`）。调用此脚本时应使用 `BypassSandbox: true`。脚本会按 `-Uv4Path` 参数、`KEIL_UV4_PATH` 环境变量、系统 `PATH`、Windows 注册表及常见安装目录顺序自动定位 `UV4.exe`。
2. **退出码判定**：
   - `0`：编译通过，0 Error、0 Warning。
   - `1`：编译通过，但有 Warning，应检查并尽量消除警告。
   - `2` 及以上：编译失败，根据日志定位报错行号修复代码后重新编译，直到通过为止。
3. **验证原则**：每次修改完 STM32 工程代码后，主动运行一次增量编译确认无报错，再交付给用户下载烧录。
