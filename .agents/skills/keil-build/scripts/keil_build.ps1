param(
    [Parameter(Mandatory = $true)]
    [string]$ProjectPath,

    [switch]$Rebuild,

    [string]$Uv4Path = ''
)

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = [System.Text.Encoding]::UTF8

function Resolve-Uv4Path {
    param([string]$ExplicitPath)

    if (-not [string]::IsNullOrWhiteSpace($ExplicitPath) -and (Test-Path $ExplicitPath -PathType Leaf)) {
        return (Resolve-Path $ExplicitPath).Path
    }

    if (-not [string]::IsNullOrWhiteSpace($env:KEIL_UV4_PATH) -and (Test-Path $env:KEIL_UV4_PATH -PathType Leaf)) {
        return (Resolve-Path $env:KEIL_UV4_PATH).Path
    }

    $cmd = Get-Command 'UV4.exe' -ErrorAction SilentlyContinue
    if ($cmd -and (Test-Path $cmd.Source -PathType Leaf)) {
        return $cmd.Source
    }

    $regKeys = @(
        'HKLM:\SOFTWARE\WOW6432Node\Keil\Products\MDK',
        'HKLM:\SOFTWARE\Keil\Products\MDK'
    )
    foreach ($key in $regKeys) {
        if (Test-Path $key) {
            $props = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
            foreach ($propName in @('Path', 'InstallDir')) {
                $val = $props.$propName
                if (-not [string]::IsNullOrWhiteSpace($val)) {
                    $candidates = @(
                        (Join-Path $val 'UV4\UV4.exe'),
                        (Join-Path (Split-Path $val -Parent) 'UV4\UV4.exe')
                    )
                    foreach ($c in $candidates) {
                        if (Test-Path $c -PathType Leaf) {
                            return $c
                        }
                    }
                }
            }
        }
    }

    $cursor = $PSScriptRoot
    while (-not [string]::IsNullOrWhiteSpace($cursor)) {
        foreach ($rel in @('UV4\UV4.exe', 'Keil_v5\UV4\UV4.exe', 'keil5\UV4\UV4.exe', 'Keil\UV4\UV4.exe')) {
            $candidate = Join-Path $cursor $rel
            if (Test-Path $candidate -PathType Leaf) {
                return $candidate
            }
        }
        $parent = Split-Path $cursor -Parent
        if ($parent -eq $cursor) { break }
        $cursor = $parent
    }

    $commonRelPaths = @(
        'Keil_v5\UV4\UV4.exe',
        'keil5\UV4\UV4.exe',
        'Keil\UV4\UV4.exe',
        'Program Files\Keil_v5\UV4\UV4.exe',
        'Program Files (x86)\Keil_v5\UV4\UV4.exe'
    )
    foreach ($drive in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($rel in $commonRelPaths) {
            $candidate = Join-Path $drive.Root $rel
            if (Test-Path $candidate -PathType Leaf) {
                return $candidate
            }
        }
    }

    return $null
}

$uv4 = Resolve-Uv4Path -ExplicitPath $Uv4Path
if (-not $uv4) {
    Write-Error '未找到 Keil5 UV4.exe，请检查 Keil5 安装目录，或通过 -Uv4Path 参数 / KEIL_UV4_PATH 环境变量指定。'
    exit 100
}

$resolved = Resolve-Path -Path $ProjectPath -ErrorAction SilentlyContinue
if (-not $resolved) {
    Write-Error "未找到指定路径: $ProjectPath"
    exit 101
}

$targetPath = $resolved.Path
if (Test-Path $targetPath -PathType Container) {
    $uvprojx = Get-ChildItem -Path $targetPath -Filter '*.uvprojx' | Select-Object -First 1
    if (-not $uvprojx) {
        Write-Error "目录中未找到 .uvprojx 工程文件: $targetPath"
        exit 102
    }
    $projFile = $uvprojx.Name
    $projDir = $uvprojx.DirectoryName
} else {
    $projFile = Split-Path -Leaf $targetPath
    $projDir = Split-Path -Parent $targetPath
}

$modeFlag = if ($Rebuild) { '-r' } else { '-b' }
$logFile = Join-Path $projDir 'keil_build.log'
if (Test-Path $logFile) {
    Remove-Item $logFile -Force
}

$argString = "$modeFlag `"$projFile`" -j0 -o `"keil_build.log`""
Write-Output "[Keil5] 正在编译: $projDir\$projFile (模式: $modeFlag)"

$proc = Start-Process -FilePath $uv4 -WorkingDirectory $projDir -ArgumentList $argString -Wait -PassThru
$exitCode = $proc.ExitCode

if (Test-Path $logFile) {
    Get-Content -Path $logFile
    Remove-Item $logFile -Force
} else {
    Write-Warning "未生成编译日志文件: $logFile"
}

switch ($exitCode) {
    0 { Write-Output "[Keil5] 编译成功：0 Error, 0 Warning (ExitCode=0)" }
    1 { Write-Output "[Keil5] 编译完成，但存在 Warning (ExitCode=1)" }
    default { Write-Output "[Keil5] 编译失败 (ExitCode=$exitCode)" }
}

exit $exitCode
