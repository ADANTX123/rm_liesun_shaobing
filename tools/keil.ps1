param(
    [ValidateSet("open", "build", "rebuild")]
    [string]$Action = "open",

    [string]$Project = (Join-Path $PSScriptRoot "..\\MDK-ARM\\Sentry_plus.uvprojx"),

    [string]$Log = (Join-Path $PSScriptRoot "..\\MDK-ARM\\keil-build.log")
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-Uv4Path {
    if ($env:KEIL_UV4 -and (Test-Path $env:KEIL_UV4)) {
        return (Resolve-Path $env:KEIL_UV4).Path
    }

    $registryKeys = @(
        "HKLM:\\SOFTWARE\\WOW6432Node\\Keil\\Products\\MDK",
        "HKLM:\\SOFTWARE\\Keil\\Products\\MDK"
    )

    foreach ($registryKey in $registryKeys) {
        $item = Get-ItemProperty $registryKey -ErrorAction SilentlyContinue
        if (-not $item) {
            continue
        }

        $candidates = @()
        $hasPath = $item.PSObject.Properties.Name -contains "Path"
        $hasProductPath = $item.PSObject.Properties.Name -contains "ProductPath"

        if ($hasPath -and $item.Path) {
            $candidates += (Join-Path $item.Path "..\\UV4\\UV4.exe")
        }

        if ($hasProductPath -and $item.ProductPath) {
            $candidates += (Join-Path $item.ProductPath "UV4.exe")
            $candidates += (Join-Path $item.ProductPath "UV4\\UV4.exe")
        }

        foreach ($candidate in $candidates) {
            if (Test-Path $candidate) {
                return (Resolve-Path $candidate).Path
            }
        }
    }

    $fallbacks = @(
        "C:\\Keil_v5\\UV4\\UV4.exe",
        (Join-Path $env:LOCALAPPDATA "Keil_v5\\UV4\\UV4.exe")
    )

    foreach ($candidate in $fallbacks) {
        if (Test-Path $candidate) {
            return (Resolve-Path $candidate).Path
        }
    }

    throw "Unable to locate UV4.exe. Set the KEIL_UV4 environment variable if Keil is installed in a custom path."
}

function Resolve-AbsolutePath([string]$PathValue) {
    if (Test-Path $PathValue) {
        return (Resolve-Path $PathValue).Path
    }

    return [System.IO.Path]::GetFullPath($PathValue)
}

$uv4 = Resolve-Uv4Path
$projectPath = Resolve-AbsolutePath $Project
$logPath = Resolve-AbsolutePath $Log

switch ($Action) {
    "open" {
        Start-Process -FilePath $uv4 -ArgumentList @($projectPath) | Out-Null
        Write-Host "Opened $projectPath with $uv4"
        exit 0
    }

    "build" {
        $arguments = @("-b", $projectPath, "-j0", "-o", $logPath)
    }

    "rebuild" {
        $arguments = @("-r", $projectPath, "-j0", "-o", $logPath)
    }
}

$logDir = Split-Path $logPath -Parent
if ($logDir -and -not (Test-Path $logDir)) {
    New-Item -ItemType Directory -Path $logDir | Out-Null
}

$process = Start-Process -FilePath $uv4 -ArgumentList $arguments -Wait -PassThru -NoNewWindow

if (Test-Path $logPath) {
    Write-Host ""
    Write-Host "Keil build log: $logPath"
}

exit $process.ExitCode
