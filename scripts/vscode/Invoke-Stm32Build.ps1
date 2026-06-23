param(
    [string]$Workspace = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path,
    [string]$ConfigurePreset,
    [string]$BuildPreset,
    [switch]$NoFresh,
    [switch]$SkipObjcopy
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "Shared-Stm32Tools.ps1")

$config = Get-Stm32WorkspaceConfig -Workspace $Workspace
if ($ConfigurePreset) {
    $config.ConfigurePreset = $ConfigurePreset
}
if ($BuildPreset) {
    $config.BuildPreset = $BuildPreset
}

Initialize-Stm32ToolPath -Config $config

Push-Location $config.Workspace
try {
    Write-Host "== STM32 Build =="
    Show-Stm32ConfigSummary -Config $config

    $configureArgs = @()
    if (-not $NoFresh) {
        $configureArgs += "--fresh"
    }
    $configureArgs += @(
        "--no-warn-unused-cli",
        "--preset", $config.ConfigurePreset,
        "-DCMAKE_MAKE_PROGRAM:FILEPATH=$($config.NinjaExe)",
        "-DCMAKE_C_COMPILER:FILEPATH=$($config.GccExe)",
        "-DCMAKE_ASM_COMPILER:FILEPATH=$($config.GccExe)",
        "-DCMAKE_CXX_COMPILER:FILEPATH=$($config.GppExe)",
        "-DCMAKE_LINKER:FILEPATH=$($config.GppExe)",
        "-DCMAKE_OBJCOPY:FILEPATH=$($config.ObjcopyExe)",
        "-DCMAKE_SIZE:FILEPATH=$($config.SizeExe)"
    )

    & $config.CMakeExe @configureArgs
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed with exit code $LASTEXITCODE."
    }

    & $config.CMakeExe --build --preset $config.BuildPreset
    if ($LASTEXITCODE -ne 0) {
        throw "CMake build failed with exit code $LASTEXITCODE."
    }

    if (-not (Test-Path -LiteralPath $config.ElfFile)) {
        throw "ELF artifact not found after build: $($config.ElfFile)"
    }

    if (-not $SkipObjcopy) {
        & $config.ObjcopyExe -O ihex $config.ElfFile $config.HexFile
        if ($LASTEXITCODE -ne 0) {
            throw "objcopy HEX generation failed with exit code $LASTEXITCODE."
        }

        & $config.ObjcopyExe -O binary $config.ElfFile $config.BinFile
        if ($LASTEXITCODE -ne 0) {
            throw "objcopy BIN generation failed with exit code $LASTEXITCODE."
        }
    }

    if (Test-Path -LiteralPath $config.SizeExe) {
        & $config.SizeExe $config.ElfFile
    }

    Write-Host ""
    Write-Host "Build completed."
    Write-Host "ELF: $($config.ElfFile)"
    Write-Host "HEX: $($config.HexFile)"
    Write-Host "BIN: $($config.BinFile)"
}
finally {
    Pop-Location
}
