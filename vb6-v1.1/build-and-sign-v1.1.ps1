<#
================================================================================
FILE: desktop-apps/storetrainer/vb6-v1.1/build-and-sign-v1.1.ps1
PROJECT: RaggieSoft StoreTrainer v1.1 (Classic Visual Basic 6.0 + ANSI NSIS)
LICENSE: MIT License (Copyright (c) 1998, 2018-2026 Michael P. Ragsdale)

PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
  What does this script do?
    Builds, Authenticode-signs, verifies, and stages StoreTrainer v1.1 from end
    to end while keeping genuine Windows 95 (`PE Subsystem 4.0` + ANSI NSIS)
    compatibility intact!

  Step-by-Step Pipeline:
    1. Records SHA-256 hashes of the sacred pre-AI StoreTrainer v1.0 artifacts
       (`tssetup100.exe` & `TStore.exe`) to guarantee zero accidental edits.
    2. Stages a clean build workspace onto local `C:\` SSD so 1998 32-bit
       `VB6.EXE` & `LINK.EXE` never trip over network/VM shared-folder paths,
       then compiles `TStore.vbp` -> `TStore.exe` via `VB6.EXE /make`.
    3. Inspects the PE header of `TStore.exe` to confirm `Subsystem == 4.0`
       (Windows 95 `4.0.950`), stamps `TStore.exe` with Michael's Microsoft
       Azure Artifact Signing certificate (`signtool.exe` + `Azure.CodeSigning.Dlib.dll`),
       and confirms `Subsystem == 4.0` is preserved after signing!
    4. Compiles `TSSetup.nsi` (`tssetup110.exe`) and `TSSetup-Patch.nsi`
       (`tspatch110.exe`) in ANSI mode (`Unicode false`) with `InstallSpiderUI`,
       using NSIS 3's `!uninstfinalize` + `!finalize` hooks so BOTH the inner
       `uninstall.exe` AND outer setup `.exe` files are Azure-signed!
    5. Verifies all three `.exe` files via `signtool.exe verify /pa`, stages
       them + `SHA256SUMS.txt` into `ai-staging/raggiesoft-apps/consumer/storetrainer/v1.1.0/`
       and `raggiesoft-assets/storetrainer/releases/v1.1.0/`, and cleans up `%TEMP%`.
================================================================================
#>

[CmdletBinding()]
param(
    [string]$Vb6Exe       = "C:\Program Files (x86)\Microsoft Visual Studio\VB98\VB6.EXE",
    [string]$MakeNsisExe  = "C:\Program Files (x86)\NSIS\Bin\makensis.exe",
    [string]$DlibPath     = "Y:\ai-staging\signing\packages\microsoft.trusted.signing.client\1.0.95\bin\x64\Azure.CodeSigning.Dlib.dll",
    [string]$MetadataPath = "Y:\ai-staging\signing\session-signing-metadata.json",
    [string]$FallbackMeta = "Y:\ai-staging\signing\raggiesoft-signing-metadata.json",
    [string]$TimestampUrl = "http://timestamp.acs.microsoft.com"
)

$ErrorActionPreference = "Stop"
$V11Root       = Split-Path -Parent $MyInvocation.MyCommand.Definition
$DeveloperRoot = (Resolve-Path (Join-Path $V11Root "..\..\..")).Path

# 1. Safety Gate: Record pre-AI StoreTrainer v1.0 hashes before building
$SacredSetup100 = Join-Path $DeveloperRoot "raggiesoft-servers\raggiesoft-assets\storetrainer\tssetup100.exe"
$SacredExe100   = Join-Path $DeveloperRoot "raggiesoft-servers\raggiesoft-assets\storetrainer\TStore.exe"
$HashSetupBefore = (Get-FileHash -Algorithm SHA256 $SacredSetup100).Hash
$HashExeBefore   = (Get-FileHash -Algorithm SHA256 $SacredExe100).Hash

if (-not (Test-Path $Vb6Exe))      { throw "VB6.EXE not found at '$Vb6Exe'" }
if (-not (Test-Path $MakeNsisExe)) { throw "makensis.exe not found at '$MakeNsisExe'" }

$activeMeta = if (Test-Path $MetadataPath) { $MetadataPath } else { $FallbackMeta }
if (-not (Test-Path $DlibPath))   { throw "Missing Azure.CodeSigning.Dlib.dll at $DlibPath" }
if (-not (Test-Path $activeMeta)) { throw "Missing signing metadata JSON at $activeMeta" }

# Locate Windows SDK `x64\signtool.exe`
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

function Get-PeSubsystemVersion {
    param([Parameter(Mandatory = $true)][string]$ExePath)
    $bytes = [System.IO.File]::ReadAllBytes($ExePath)
    $pe    = [BitConverter]::ToInt32($bytes, 0x3C)
    $maj   = [BitConverter]::ToUInt16($bytes, $pe + 0x48)
    $min   = [BitConverter]::ToUInt16($bytes, $pe + 0x4A)
    return "$maj.$min"
}

# 2. Stage clean local workspace on `C:\` for 1998 VB6.EXE & NSIS 3.13
$workDir = Join-Path $env:TEMP "raggiesoft-storetrainer-v11-build"
Remove-Item -Recurse -Force $workDir -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $workDir | Out-Null
Copy-Item -Path (Join-Path $V11Root "*") -Destination $workDir -Recurse -Force
Remove-Item -Force "$workDir\Build\*.exe", "$workDir\Build\*.OBJ", "$workDir\Installer\*.exe" -ErrorAction SilentlyContinue

Write-Host "[1/4] Compiling StoreTrainer v1.1 (TStore.vbp) with Visual Basic 6.0 SP6..." -ForegroundColor Cyan
$vbLog = Join-Path $workDir "vb6-build.log"
$pVb = Start-Process -FilePath $Vb6Exe -WorkingDirectory $workDir -Wait -PassThru `
    -ArgumentList "/make `"$workDir\TStore.vbp`" /outdir `"$workDir\Build`" /out `"$vbLog`""
if (Test-Path $vbLog) { Get-Content $vbLog | ForEach-Object { Write-Host "  $_" } }
$builtTStore = Join-Path $workDir "Build\TStore.exe"
if ($pVb.ExitCode -ne 0 -or -not (Test-Path $builtTStore)) {
    throw "VB6.EXE /make failed (ExitCode $($pVb.ExitCode))"
}

$subBefore = Get-PeSubsystemVersion -ExePath $builtTStore
if ($subBefore -ne "4.0") {
    throw "Expected Windows 95 PE Subsystem 4.0 on TStore.exe, got $subBefore!"
}

Write-Host "[2/4] Signing 1998-PE Visual Basic 6.0 TStore.exe with Azure Artifact Signing..." -ForegroundColor Cyan
Invoke-RaggieSoftSign -FilePath $builtTStore
$subAfter = Get-PeSubsystemVersion -ExePath $builtTStore
if ($subAfter -ne "4.0") {
    throw "Signing altered PE Subsystem from 4.0 to $subAfter!"
}
Write-Host "  [OK] Signed VB6 TStore.exe verified at PE Subsystem $subAfter (Windows 95 4.0.950 compatible)!" -ForegroundColor Green

# Copy signed `TStore.exe` back to gitignored `vb6-v1.1\Build\TStore.exe` for local inspection
Copy-Item $builtTStore (Join-Path $V11Root "Build\TStore.exe") -Force

# 3. Create helper `.cmd` for NSIS `!uninstfinalize` and `!finalize` hooks
$signCmd = Join-Path $workDir "sign-nsis-target.cmd"
$cmdLines = @(
    "@echo off",
    "`"$signToolX64`" sign /fd SHA256 /td SHA256 /tr `"$TimestampUrl`" /dlib `"$DlibPath`" /dmdf `"$activeMeta`" `"%~1`"",
    "if errorlevel 1 (",
    "  ping -n 4 127.0.0.1 >nul",
    "  `"$signToolX64`" sign /fd SHA256 /td SHA256 /tr `"$TimestampUrl`" /dlib `"$DlibPath`" /dmdf `"$activeMeta`" `"%~1`"",
    ")",
    "exit /b %ERRORLEVEL%"
)
[System.IO.File]::WriteAllLines($signCmd, $cmdLines, [System.Text.Encoding]::ASCII)

Write-Host "[3/4] Compiling & Dual-Signing ANSI NSIS InstallSpiderUI Installers (tssetup110.exe + tspatch110.exe)..." -ForegroundColor Cyan
$instDir = Join-Path $workDir "Installer"

& $MakeNsisExe "/V2" "/DSIGN_HELPER=$signCmd" (Join-Path $instDir "TSSetup.nsi")
if ($LASTEXITCODE -ne 0) { throw "makensis.exe failed on TSSetup.nsi (Exit $LASTEXITCODE)" }

& $MakeNsisExe "/V2" "/DSIGN_HELPER=$signCmd" (Join-Path $instDir "TSSetup-Patch.nsi")
if ($LASTEXITCODE -ne 0) { throw "makensis.exe failed on TSSetup-Patch.nsi (Exit $LASTEXITCODE)" }

$builtFull  = Join-Path $instDir "tssetup110.exe"
$builtPatch = Join-Path $instDir "tspatch110.exe"

Write-Host "[4/4] Verifying WinVerifyTrust Authenticode Signatures & Staging v1.1.0..." -ForegroundColor Cyan
foreach ($f in @($builtTStore, $builtFull, $builtPatch)) {
    $sub = Get-PeSubsystemVersion -ExePath $f
    $vOut = & $signToolX64 verify /pa /q $f 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "Authenticode verification failed on $f : $($vOut -join "`n")"
    }
    Write-Host "  [VERIFIED] $(Split-Path -Leaf $f) ($([math]::Round((Get-Item $f).Length / 1KB, 1)) KB | PE Subsystem $sub)" -ForegroundColor Green
}

$privateStage = Join-Path $DeveloperRoot "ai-staging\raggiesoft-apps\consumer\storetrainer\v1.1.0"
$cdnRoot      = Join-Path $DeveloperRoot "raggiesoft-servers\raggiesoft-assets\storetrainer"
$cdnRel110    = Join-Path $cdnRoot "releases\v1.1.0"

Remove-Item -Recurse -Force $privateStage, $cdnRel110 -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $privateStage, $cdnRel110 | Out-Null

Copy-Item $builtFull   (Join-Path $privateStage "tssetup110.exe") -Force
Copy-Item $builtPatch  (Join-Path $privateStage "tspatch110.exe") -Force
Copy-Item $builtTStore (Join-Path $privateStage "TStore.exe")     -Force

Copy-Item $builtFull   (Join-Path $cdnRel110 "tssetup110.exe") -Force
Copy-Item $builtPatch  (Join-Path $cdnRel110 "tspatch110.exe") -Force
Copy-Item $builtFull   (Join-Path $cdnRoot   "tssetup110.exe") -Force
Copy-Item $builtPatch  (Join-Path $cdnRoot   "tspatch110.exe") -Force

foreach ($sumDir in @($privateStage, $cdnRel110)) {
    $lines = @()
    Get-ChildItem -File -Path $sumDir | Sort-Object Name | ForEach-Object {
        $h  = (Get-FileHash -Algorithm SHA256 $_.FullName).Hash
        $kb = [math]::Round($_.Length / 1KB, 1)
        $lines += "$h  $($_.Name)  ($kb KB)"
    }
    [System.IO.File]::WriteAllLines((Join-Path $sumDir "SHA256SUMS.txt"), $lines, [System.Text.UTF8Encoding]::new($false))
}

Remove-Item -Recurse -Force $workDir -ErrorAction SilentlyContinue

# Final Safety Gate: Confirm pre-AI StoreTrainer v1.0 files are 100% untouched!
if ((Get-FileHash -Algorithm SHA256 $SacredSetup100).Hash -ne $HashSetupBefore -or
    (Get-FileHash -Algorithm SHA256 $SacredExe100).Hash   -ne $HashExeBefore) {
    throw "SAFETY ABORT: Pre-AI StoreTrainer v1.0 files changed!"
}

Write-Host ""
Write-Host "STORETRAINER v1.1.0 (VB6 SP6 + ANSI NSIS + INSTALLSPIDERUI) BUILT, SIGNED & STAGED!" -ForegroundColor Green
