param(
    [string[]]$Paths,

    [string]$Message = '',

    [string]$Branch = 'main',

    [switch]$SkipPush,

    [switch]$DryRun
)

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = [System.Text.Encoding]::UTF8

$blockedPattern = '(^|/)Objects/|(^|/)Listings/|(^|/)DebugConfig/|\.uvguix\.|\.(o|d|crf|axf|hex|bin|elf|lnp|map|lst|dep|iex|log)$'

$repoRoot = (& git rev-parse --show-toplevel 2>$null)
if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($repoRoot)) {
    Write-Error '[GitSync] 当前目录不是有效的 Git 仓库。'
    exit 1
}

Push-Location $repoRoot.Trim()
try {
    if ($DryRun) {
        Write-Output '[GitSync] 预览模式（DryRun）：仅检查变更，不修改 Git 仓库。'
        if ($Paths -and $Paths.Count -gt 0) {
            $statusLines = @(& git -c core.quotepath=false status --short -- @Paths 2>&1)
        } else {
            $statusLines = @(& git -c core.quotepath=false status --short 2>&1)
        }
        if ($LASTEXITCODE -ne 0) {
            $statusLines | ForEach-Object { Write-Output $_ }
            Write-Error '[GitSync] 获取 git status 失败。'
            exit 1
        }

        if ($statusLines.Count -eq 0 -or ($statusLines.Count -eq 1 -and [string]::IsNullOrWhiteSpace($statusLines[0]))) {
            Write-Output '[GitSync] 工作区干净，没有待提交的变更。'
            exit 0
        }

        $statusLines | ForEach-Object { Write-Output $_ }
        $blockedPreview = @($statusLines | Where-Object { $_ -match $blockedPattern })
        if ($blockedPreview.Count -gt 0) {
            Write-Warning '[GitSync] 检测到未忽略的 Keil 编译临时文件：'
            $blockedPreview | ForEach-Object { Write-Output "  ! $_" }
            exit 10
        }

        Write-Output '[GitSync] 预览通过：未发现 Keil 编译临时文件。'
        exit 0
    }

    if ([string]::IsNullOrWhiteSpace($Message)) {
        Write-Error '[GitSync] 提交说明 -Message 不能为空。'
        exit 1
    }

    if ($Paths -and $Paths.Count -gt 0) {
        Write-Output "[GitSync] 正在暂存指定路径: $($Paths -join ', ')"
        & git -c core.quotepath=false add -- @Paths
    } else {
        Write-Output '[GitSync] 正在暂存工作区全部变更...'
        & git -c core.quotepath=false add -A
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Error '[GitSync] git add 暂存失败。'
        exit 11
    }

    $stagedFiles = @(& git -c core.quotepath=false diff --cached --name-only)
    if ($LASTEXITCODE -ne 0) {
        Write-Error '[GitSync] 检查暂存区文件列表失败。'
        exit 11
    }

    $blockedFiles = @($stagedFiles | Where-Object { $_ -match $blockedPattern })
    if ($blockedFiles.Count -gt 0) {
        Write-Warning '[GitSync] 安全拦截：检测到暂存区包含 Keil 编译临时文件，已自动撤销暂存：'
        $blockedFiles | ForEach-Object { Write-Output "  ! $_" }
        & git reset HEAD --quiet
        exit 10
    }

    & git diff --cached --quiet
    $hasStagedChanges = ($LASTEXITCODE -ne 0)

    if ($hasStagedChanges) {
        & git commit -m $Message
        if ($LASTEXITCODE -ne 0) {
            Write-Error '[GitSync] git commit 提交失败。'
            exit 12
        }
        $commitSha = (& git rev-parse --short HEAD).Trim()
        Write-Output "[GitSync] 本地提交成功: $commitSha (共 $($stagedFiles.Count) 个文件)"
    } else {
        Write-Output '[GitSync] 暂存区无新改动，跳过 git commit。'
        $aheadRaw = (& git rev-list --count "origin/$Branch..HEAD" 2>$null)
        if ($LASTEXITCODE -eq 0 -and [int]$aheadRaw -eq 0) {
            Write-Output "[GitSync] 本地分支与 origin/$Branch 已同步，无需推送。"
            exit 0
        }
    }

    if ($SkipPush) {
        Write-Output '[GitSync] 已指定 -SkipPush，跳过推送到远程仓库。'
        exit 0
    }

    Write-Output "[GitSync] 正在推送到 origin/$Branch ..."
    & git push origin $Branch
    if ($LASTEXITCODE -ne 0) {
        Write-Error "[GitSync] 本地已提交，但推送到 origin/$Branch 失败。"
        exit 13
    }

    $remoteUrl = (& git remote get-url origin 2>$null)
    Write-Output "[GitSync] 推送成功：$Branch -> origin ($remoteUrl)"
    exit 0
}
finally {
    Pop-Location
}
