param(
    [Parameter(Mandatory = $true)]
    [string]$ProjectPath,

    [switch]$Rebuild
)

$uv4 = 'D:\keil5\UV4\UV4.exe'
if (-not (Test-Path $uv4)) {
    Write-Error "未找到 Keil5 UV4.exe: $uv4"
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
