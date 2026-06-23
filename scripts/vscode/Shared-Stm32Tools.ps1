Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Convert-Stm32PathToWindows {
    param(
        [AllowNull()]
        [string]$PathText
    )

    if ([string]::IsNullOrWhiteSpace($PathText)) {
        return $null
    }

    if ($PathText -match '^[A-Za-z]:\\') {
        return $PathText
    }

    if ($PathText -match '^/mnt/([a-zA-Z])/(.+)$') {
        $drive = $Matches[1].ToUpper()
        $tail = $Matches[2] -replace '/', '\'
        return "${drive}:\$tail"
    }

    return $PathText
}

function Resolve-Stm32Path {
    param(
        [AllowNull()]
        [string]$PathText,
        [Parameter(Mandatory = $true)]
        [string]$Workspace
    )

    $converted = Convert-Stm32PathToWindows -PathText $PathText
    if ([string]::IsNullOrWhiteSpace($converted)) {
        return $null
    }

    if ([System.IO.Path]::IsPathRooted($converted)) {
        return [System.IO.Path]::GetFullPath($converted)
    }

    return [System.IO.Path]::GetFullPath((Join-Path $Workspace $converted))
}

function Add-DirectoryToPath {
    param(
        [AllowNull()]
        [string]$DirectoryPath
    )

    if ([string]::IsNullOrWhiteSpace($DirectoryPath)) {
        return
    }

    if (-not (Test-Path -LiteralPath $DirectoryPath)) {
        return
    }

    $entries = @($env:PATH -split ';' | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
    if ($entries -contains $DirectoryPath) {
        return
    }

    $env:PATH = "$DirectoryPath;$env:PATH"
}

function Get-Stm32WorkspaceConfig {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Workspace
    )

    $workspacePath = [System.IO.Path]::GetFullPath($Workspace)
    $envPath = Join-Path $workspacePath ".codex\skills\stm32-env-detect\stm32-env.json"
    if (-not (Test-Path -LiteralPath $envPath)) {
        throw "stm32-env.json not found: $envPath"
    }

    $envJson = Get-Content -LiteralPath $envPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $projectName = Split-Path -Leaf $workspacePath
    $binaryDir = Resolve-Stm32Path -PathText $envJson.build.preferred_binary_dir -Workspace $workspacePath
    if (-not $binaryDir) {
        $binaryDir = Join-Path $workspacePath "build\Debug"
    }

    $lastCompile = $envJson.last_success.compile
    $artifactPath = Resolve-Stm32Path -PathText $envJson.build.last_artifact -Workspace $workspacePath
    if (-not $artifactPath) {
        $artifactPath = Join-Path $binaryDir "$projectName.elf"
    }

    $hexPath = Resolve-Stm32Path -PathText $lastCompile.hex -Workspace $workspacePath
    if (-not $hexPath) {
        $hexPath = Join-Path $binaryDir "$projectName.hex"
    }

    $binPath = Join-Path $binaryDir "$projectName.bin"

    $config = [pscustomobject]@{
        Workspace       = $workspacePath
        EnvPath         = $envPath
        ProjectName     = $projectName
        ConfigurePreset = if ($envJson.build.preferred_configure_preset) { [string]$envJson.build.preferred_configure_preset } elseif ($envJson.project.configure_preset) { [string]$envJson.project.configure_preset } else { "Debug" }
        BuildPreset     = if ($envJson.build.preferred_build_preset) { [string]$envJson.build.preferred_build_preset } elseif ($envJson.project.build_preset) { [string]$envJson.project.build_preset } else { "Debug" }
        BinaryDir       = $binaryDir
        CMakeExe        = Resolve-Stm32Path -PathText $envJson.paths.cmake_exe -Workspace $workspacePath
        NinjaExe        = Resolve-Stm32Path -PathText $envJson.paths.ninja_exe -Workspace $workspacePath
        GccExe          = Resolve-Stm32Path -PathText $envJson.paths.gnu_arm_gcc -Workspace $workspacePath
        GppExe          = Resolve-Stm32Path -PathText $envJson.paths.gnu_arm_gpp -Workspace $workspacePath
        ObjcopyExe      = Resolve-Stm32Path -PathText $envJson.paths.gnu_arm_objcopy -Workspace $workspacePath
        SizeExe         = Resolve-Stm32Path -PathText $envJson.paths.gnu_arm_size -Workspace $workspacePath
        ProgrammerCli   = Resolve-Stm32Path -PathText $envJson.paths.programmer_cli -Workspace $workspacePath
        ProbeInterface  = if ($envJson.flash.interface) { [string]$envJson.flash.interface } else { "swd" }
        SerialPort      = if ($envJson.serial.port) { [string]$envJson.serial.port } else { "COM13" }
        SerialBaud      = if ($envJson.serial.baud) { [int]$envJson.serial.baud } else { 115200 }
        ElfFile         = $artifactPath
        HexFile         = $hexPath
        BinFile         = $binPath
    }

    return $config
}

function Assert-ToolPath {
    param(
        [AllowNull()]
        [string]$PathValue,
        [Parameter(Mandatory = $true)]
        [string]$ToolName
    )

    if ([string]::IsNullOrWhiteSpace($PathValue)) {
        throw "$ToolName path is empty."
    }

    if (-not (Test-Path -LiteralPath $PathValue)) {
        throw "$ToolName not found: $PathValue"
    }
}

function Initialize-Stm32ToolPath {
    param(
        [Parameter(Mandatory = $true)]
        $Config
    )

    Assert-ToolPath -PathValue $Config.CMakeExe -ToolName "cmake.exe"
    Assert-ToolPath -PathValue $Config.NinjaExe -ToolName "ninja.exe"
    Assert-ToolPath -PathValue $Config.GccExe -ToolName "arm-none-eabi-gcc.exe"
    Assert-ToolPath -PathValue $Config.GppExe -ToolName "arm-none-eabi-g++.exe"
    Assert-ToolPath -PathValue $Config.ObjcopyExe -ToolName "arm-none-eabi-objcopy.exe"
    Assert-ToolPath -PathValue $Config.SizeExe -ToolName "arm-none-eabi-size.exe"

    Add-DirectoryToPath -DirectoryPath (Split-Path -Parent $Config.CMakeExe)
    Add-DirectoryToPath -DirectoryPath (Split-Path -Parent $Config.NinjaExe)
    Add-DirectoryToPath -DirectoryPath (Split-Path -Parent $Config.GccExe)
}

function Show-Stm32ConfigSummary {
    param(
        [Parameter(Mandatory = $true)]
        $Config
    )

    Write-Host "Workspace      : $($Config.Workspace)"
    Write-Host "ConfigurePreset: $($Config.ConfigurePreset)"
    Write-Host "BuildPreset    : $($Config.BuildPreset)"
    Write-Host "BinaryDir      : $($Config.BinaryDir)"
    Write-Host "HEX            : $($Config.HexFile)"
    Write-Host "Serial         : $($Config.SerialPort) @ $($Config.SerialBaud) 8N1"
}
