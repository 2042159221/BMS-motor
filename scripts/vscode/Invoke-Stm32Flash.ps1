param(
    [string]$Workspace = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path,
    [switch]$ConnectOnly
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "Shared-Stm32Tools.ps1")

$config = Get-Stm32WorkspaceConfig -Workspace $Workspace
Assert-ToolPath -PathValue $config.ProgrammerCli -ToolName "STM32_Programmer_CLI.exe"

$interface = $config.ProbeInterface.ToUpper()
$connectArgs = @(
    "-c",
    "port=$interface",
    "freq=100",
    "mode=UR",
    "reset=HWrst"
)

if (-not $ConnectOnly -and -not (Test-Path -LiteralPath $config.HexFile)) {
    throw "HEX artifact not found: $($config.HexFile). Run the build task first."
}

Write-Host "== STM32 Flash =="
Show-Stm32ConfigSummary -Config $config

if ($ConnectOnly) {
    & $config.ProgrammerCli @connectArgs
    if ($LASTEXITCODE -ne 0) {
        throw "ST-LINK connect-only failed with exit code $LASTEXITCODE."
    }
    Write-Host ""
    Write-Host "ST-LINK connection verified."
    exit 0
}

& $config.ProgrammerCli @connectArgs -w $config.HexFile -v -rst
if ($LASTEXITCODE -ne 0) {
    throw "Flash failed with exit code $LASTEXITCODE."
}

Write-Host ""
Write-Host "Flash completed: $($config.HexFile)"
