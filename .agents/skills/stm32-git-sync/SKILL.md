---
name: stm32-git-sync
description: >-
  Safely stage, verify, commit, and push STM32 Keil5 projects in this workspace to GitHub.
  Use whenever the user asks to save, back up, commit, or push STM32 projects or code changes
  to GitHub or Git, automatically ignoring and blocking Keil temporary build files (Objects,
  Listings, *.uvguix.*, *.axf, *.log).
---

# STM32 Keil5 工程 GitHub 一键同步技能

本技能用于在本工作区中安全地将 STM32 Keil5 工程源码与配置文件提交并推送到 GitHub（默认推送到 `origin main`），并在提交前自动校验、拦截 Keil 编译产生的临时产物。

## 标准操作流程

1. **编译检查（如刚修改过源码）**：
   - 如果本次修改了 `.c` / `.h` 源文件且尚未编译验证，先按 `keil-build` 技能编译一次，确认 `0 Error`。
2. **只读预览待提交变更（沙盒内执行）**：
   - 先运行 `-DryRun` 预览变更列表，确认只包含目标工程源码和工程配置（`.uvprojx` / `.uvoptx`），不含意外改动或 Keil 编译临时文件：
     ```powershell
     powershell -ExecutionPolicy Bypass -File .agents\skills\stm32-git-sync\scripts\git_sync.ps1 -DryRun -Paths "工程目录名"
     ```
3. **一键暂存、安全校验、提交并推送（需 `BypassSandbox: true`）**：
   - 先用一句话简明告知用户将要提交的目录、分支和远程仓库，再使用 `BypassSandbox: true` 执行 [git_sync.ps1](./scripts/git_sync.ps1)：
     ```powershell
     powershell -ExecutionPolicy Bypass -File .agents\skills\stm32-git-sync\scripts\git_sync.ps1 -Paths "工程目录名" -Message "规范的提交说明"
     ```

## 常用命令示例

```powershell
# 1. 仅预览指定工程的待提交文件（只读，不修改 Git）
powershell -ExecutionPolicy Bypass -File .agents\skills\stm32-git-sync\scripts\git_sync.ps1 -DryRun -Paths "6-8 编码器接口测速"

# 2. 提交并推送指定工程到 GitHub main 分支
powershell -ExecutionPolicy Bypass -File .agents\skills\stm32-git-sync\scripts\git_sync.ps1 -Paths "6-8 编码器接口测速" -Message "Update 6-8 encoder speed measurement project"

# 3. 暂存工作区全部有效改动并推送到 GitHub
powershell -ExecutionPolicy Bypass -File .agents\skills\stm32-git-sync\scripts\git_sync.ps1 -Message "Update STM32 learning projects"

# 4. 仅本地提交，暂不推送到 GitHub
powershell -ExecutionPolicy Bypass -File .agents\skills\stm32-git-sync\scripts\git_sync.ps1 -Paths "6-8 编码器接口测速" -Message "Save local progress" -SkipPush
```

## 重要注意事项与退出码

1. **执行模式**：沙盒环境默认限制写入 `.git/` 目录以及访问外部网络，因此真正执行提交和推送（非 `-DryRun`）时必须设置 `BypassSandbox: true`；`-DryRun` 预览可在沙盒内直接运行。
2. **临时文件双重防护**：除依赖根目录 `.gitignore` 外，脚本还会二次检查暂存区是否包含 `Objects/`、`Listings/`、`DebugConfig/`、`*.uvguix.*`、`*.o`、`*.axf`、`*.hex`、`*.log` 等产物，一旦命中立即撤销暂存并中止提交。
3. **退出码含义**：
   - `0`：同步成功（或预览完成 / 工作区无待提交变更）。
   - `1`：参数或环境校验失败（如缺少 `-Message` 或不在 Git 仓库中）。
   - `10`：在暂存区拦截到未忽略的 Keil 编译临时文件，已自动执行 `git reset` 撤销暂存。
   - `11`：`git add` 暂存失败。
   - `12`：`git commit` 提交失败。
   - `13`：本地已提交成功，但 `git push` 推送到远程仓库失败（需排查网络、远端冲突或 GitHub 凭据）。
