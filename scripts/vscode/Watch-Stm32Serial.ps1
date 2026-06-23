param(
    [string]$Workspace = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path,
    [string]$Port,
    [int]$Baud = 0,
    [int]$DurationSeconds = 0
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "Shared-Stm32Tools.ps1")

$config = Get-Stm32WorkspaceConfig -Workspace $Workspace
if (-not $Port) {
    $Port = $config.SerialPort
}
if ($Baud -le 0) {
    $Baud = $config.SerialBaud
}

$availablePorts = [System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object
if ($availablePorts -notcontains $Port) {
    $portList = if ($availablePorts.Count -gt 0) { $availablePorts -join ", " } else { "<none>" }
    throw "Serial port $Port not found. Available ports: $portList"
}

$serial = New-Object System.IO.Ports.SerialPort $Port, $Baud, ([System.IO.Ports.Parity]::None), 8, ([System.IO.Ports.StopBits]::One)
$serial.Encoding = [System.Text.Encoding]::UTF8
$serial.ReadTimeout = 200
$serial.WriteTimeout = 200
$serial.DtrEnable = $false
$serial.RtsEnable = $false

try {
    $serial.Open()
    Write-Host "== STM32 Serial Monitor =="
    Write-Host "Port : $Port"
    Write-Host "Baud : $Baud"
    if ($DurationSeconds -gt 0) {
        Write-Host "Mode : timed ($DurationSeconds s)"
    } else {
        Write-Host "Mode : continuous (Ctrl+C to stop)"
    }
    Write-Host ""

    $deadline = if ($DurationSeconds -gt 0) { (Get-Date).AddSeconds($DurationSeconds) } else { $null }
    while ($true) {
        if ($deadline -and (Get-Date) -ge $deadline) {
            break
        }

        $chunk = $serial.ReadExisting()
        if (-not [string]::IsNullOrEmpty($chunk)) {
            Write-Host -NoNewline $chunk
        } else {
            Start-Sleep -Milliseconds 100
        }
    }
}
finally {
    if ($serial.IsOpen) {
        $serial.Close()
    }
    $serial.Dispose()
}
