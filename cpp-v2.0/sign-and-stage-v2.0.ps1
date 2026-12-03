<#
================================================================================
FILE: desktop-apps/storetrainer/cpp-v2.0/sign-and-stage-v2.0.ps1
PROJECT: RaggieSoft StoreTrainer v2.0.0 (Zero-Dependency Static /MT Win32 C++20)
LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)

PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
  Stamps every compiled StoreTrainer v2.0.0 C++20 executable (`arm64` + `x64`
  `StoreTrainer.exe`, `storetrainertests.exe`, `StoreTrainerHelp.exe`, and
  staged `HelpViewer\RaggieSoftHelp.exe`) with Michael's Microsoft Azure Artifact
  Signing certificate (`signtool.exe` + `Azure.CodeSigning.Dlib.dll`), copies
  the signed binaries into `build\INSTALLDIR\Release\{arm64,x64}\` ready for
  RaggieSoft Installer Studio v1.0.0, stages standalone signed binaries +
  `SHA256SUMS.txt` into `ai-staging\raggiesoft-apps\consumer\storetrainer\v2.0.0\`,
  and verifies every `.exe` with `signtool.exe verify /pa`!
================================================================================
#>

[CmdletBinding()]
param(
    [string]$DlibPath     = "Y:\ai-staging\signing\packages\microsoft.trusted.signing.client\1.0.95\bin\x64\Azure.CodeSigning.Dlib.dll",
    [string]$MetadataPath = "Y:\ai-staging\signing\session-signing-metadata.json",
    [string]$FallbackMeta = "Y:\ai-staging\signing\raggiesoft-signing-metadata.json",
    [string]$TimestampUrl = "http://timestamp.acs.microsoft.com"
)

$ErrorActionPreference = "Stop"
$CppRoot       = Split-Path -Parent $MyInvocation.MyCommand.Definition
$DeveloperRoot = (Resolve-Path (Join-Path $CppRoot "..\..\..")).Path

$activeMeta = if (Test-Path $MetadataPath) { $MetadataPath } else { $FallbackMeta }
if (-not (Test-Path $DlibPath))   { throw "Missing Azure.CodeSigning.Dlib.dll at $DlibPath" }
if (-not (Test-Path $activeMeta)) { throw "Missing signing metadata JSON at $activeMeta" }

$kitsBin = "C:\Program Files (x86)\Windows Kits\10\bin"
$signToolX64 = $null
foreach ($d in (Get-ChildItem -Path $kitsBin -Directory -Filter "10.*" | Sort-Object Name -Descending)) {
    $cand = Join-Path $d.FullName "x64\signtool.exe"
    if (Test-Path $cand) { $signToolX64 = $cand; break }
}
if (-not $signToolX64) { throw "Could not locate x64\signtool.exe under $kitsBin" }

function Invoke-RaggieSoftSign {
    param([Parameter(Mandatory = $true)][string]$FilePath)
    if (-not (Test-Path $FilePath)) { throw "File to sign not found: $FilePath" }
    $null = & $signToolX64 verify /pa /q $FilePath 2>&1
    if ($LASTEXITCODE -eq 0) {
        Write-Host "  [ALREADY SIGNED] $FilePath" -ForegroundColor DarkGreen
        return
    }
    $leaf = Split-Path -Leaf $FilePath
    for ($attempt = 1; $attempt -le 4; $attempt++) {
        $out = & $signToolX64 sign /fd SHA256 /td SHA256 /tr $TimestampUrl /dlib $DlibPath /dmdf $activeMeta $FilePath 2>&1
        if ($LASTEXITCODE -eq 0) {
            Write-Host "  [SIGNED] $leaf" -ForegroundColor Green
            return
        }
        if ($attempt -lt 4) {
            Write-Host "  [RETRY $attempt/3] Waiting on timestamp server ($leaf)..." -ForegroundColor Yellow
            Start-Sleep -Seconds 3
        } else {
            throw "Failed signing $FilePath (Exit $LASTEXITCODE): $($out -join "`n")"
        }
    }
}

Write-Host "[1/3] Signing StoreTrainer v2.0.0 C++20 arm64 + x64 binaries & Help Viewer..." -ForegroundColor Cyan
$targets = @(
    "$CppRoot\bin\arm64\StoreTrainer.exe",
    "$CppRoot\bin\x64\StoreTrainer.exe",
    "$CppRoot\bin\arm64\storetrainertests.exe",
    "$CppRoot\bin\x64\storetrainertests.exe",
    "$CppRoot\help\out\StoreTrainerHelp.exe"
)
foreach ($t in $targets) {
    if (Test-Path $t) { Invoke-RaggieSoftSign -FilePath $t }
}

foreach ($arch in @("arm64", "x64")) {
    $stageDir = Join-Path $CppRoot "build\INSTALLDIR\Release\$arch"
    Copy-Item "$CppRoot\bin\$arch\StoreTrainer.exe" "$stageDir\StoreTrainer.exe" -Force
    Get-ChildItem -File -Recurse $stageDir -Include *.exe, *.dll | ForEach-Object {
        Invoke-RaggieSoftSign -FilePath $_.FullName
    }
}

Write-Host "[2/3] Staging signed StoreTrainer v2.0.0 binaries into ai-staging..." -ForegroundColor Cyan
$privateV20 = Join-Path $DeveloperRoot "ai-staging\raggiesoft-apps\consumer\storetrainer\v2.0.0"
Remove-Item -Recurse -Force $privateV20 -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $privateV20 | Out-Null

Copy-Item "$CppRoot\bin\arm64\StoreTrainer.exe"    (Join-Path $privateV20 "StoreTrainer-arm64.exe") -Force
Copy-Item "$CppRoot\bin\x64\StoreTrainer.exe"      (Join-Path $privateV20 "StoreTrainer-x64.exe")   -Force
Copy-Item "$CppRoot\help\out\StoreTrainerHelp.exe" (Join-Path $privateV20 "StoreTrainerHelp.exe")   -Force

$sumLines = @()
Get-ChildItem -File -Path $privateV20 | Sort-Object Name | ForEach-Object {
    $h  = (Get-FileHash -Algorithm SHA256 $_.FullName).Hash
    $kb = [math]::Round($_.Length / 1KB, 1)
    $sumLines += "$h  $($_.Name)  ($kb KB)"
}
[System.IO.File]::WriteAllLines((Join-Path $privateV20 "SHA256SUMS.txt"), $sumLines, [System.Text.UTF8Encoding]::new($false))

Write-Host "[3/3] Auditing WinVerifyTrust Authenticode signatures..." -ForegroundColor Cyan
$count = 0
foreach ($root in @("$CppRoot\build\INSTALLDIR\Release", $privateV20)) {
    Get-ChildItem -File -Recurse $root -Include *.exe, *.dll | ForEach-Object {
        $vOut = & $signToolX64 verify /pa /q $_.FullName 2>&1
        if ($LASTEXITCODE -ne 0) {
            throw "Signature verification failed on $($_.FullName): $($vOut -join "`n")"
        }
        $count++
    }
}

Write-Host ""
Write-Host "ALL $count STORETRAINER v2.0.0 BINARIES SIGNED, STAGED & VERIFIED!" -ForegroundColor Green
