<#
================================================================================
FILE: desktop-apps/storetrainer/cpp-v2.0/build-and-verify.ps1
PROJECT: RaggieSoft StoreTrainer v2.0.0 (Zero-Dependency Static /MT Win32 C++20)
WEBSITE: https://storetrainer.raggiesoft.com
LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)

PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
  Compiles and verifies **RaggieSoft StoreTrainer v2.0.0** (`StoreTrainer.exe`)
  across BOTH `arm64` and `x64` targets using static `/MT` C++20 (`cl.exe`):
    1. Locates Microsoft Visual C++ (`vcvarsall.bat`).
    2. Compiles `StoreTrainer.exe` and `storetrainertests.exe` for BOTH `arm64`
       and `x64` with `/MT /std:c++20 /O2 /W4` and `/MANIFEST:NO` (so our single
       Per-Monitor V2 `StoreTrainer.manifest` resource is embedded cleanly).
    3. Stages `build\INSTALLDIR\Release\<arch>\StoreTrainer.exe` + sample
       `Samples\StoreScripts\*.rssc` files ready for RaggieSoft Installer Studio.
    4. Runs `StoreTrainer.exe --headless-smoke` and `storetrainertests.exe`!
================================================================================
#>

$ErrorActionPreference = "Stop"
$CppRoot        = Split-Path -Parent $MyInvocation.MyCommand.Definition
$DeveloperRoot  = (Resolve-Path (Join-Path $CppRoot "..\..\..")).Path
$RsscIncDir     = Join-Path $DeveloperRoot "desktop-apps\raggiescript\include"
$HelpStudioRoot = Join-Path $DeveloperRoot "desktop-apps\help-studio"
Set-Location $CppRoot

Write-Host "======================================================================" -ForegroundColor Cyan
Write-Host "  RaggieSoft StoreTrainer v2.0.0 - x64 + ARM64 Static /MT C++20 Build"  -ForegroundColor Cyan
Write-Host "======================================================================" -ForegroundColor Cyan

$hostIsArm64 = ($env:PROCESSOR_ARCHITECTURE -eq "ARM64") -or ($env:PROCESSOR_ARCHITEW6432 -eq "ARM64")
$nativeArch  = if ($hostIsArm64) { "arm64" } else { "x64" }

# Compile offline F1 Help pack (`raggiesoft.storetrainer`) via RaggieSoft Help Studio (`rshbuild.exe`)
$rshBuild = Join-Path $HelpStudioRoot "bin\$nativeArch\rshbuild.exe"
if (Test-Path $rshBuild) {
    & $rshBuild (Join-Path $CppRoot "help\storetrainer-help.rshp")
    if ($LASTEXITCODE -ne 0) { throw "rshbuild.exe failed compiling storetrainer-help.rshp!" }
}

$vsCandidates = @(
    "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvarsall.bat"
)
$vcvars = $null
foreach ($c in $vsCandidates) {
    if (Test-Path $c) { $vcvars = $c; break }
}
if (-not $vcvars) { throw "Could not locate Visual Studio vcvarsall.bat." }
Write-Host "[1/4] Using Visual C++ Toolchain: $vcvars" -ForegroundColor Green

foreach ($targetArch in @("arm64", "x64")) {
    $vcvarsArg = if ($hostIsArm64) {
        if ($targetArch -eq "arm64") { "arm64" } else { "arm64_x64" }
    } else {
        if ($targetArch -eq "arm64") { "amd64_arm64" } else { "amd64" }
    }

    Write-Host "[2/4] Compiling static /MT C++20 StoreTrainer.exe for [$targetArch]..." -ForegroundColor Cyan
    $outBinDir = Join-Path $CppRoot "bin\$targetArch"
    $objDir    = Join-Path $env:TEMP "storetrainer20-obj-$targetArch"
    $stageArch = Join-Path $CppRoot "build\INSTALLDIR\Release\$targetArch"
    Remove-Item -Recurse -Force $outBinDir, $stageArch -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force -Path $outBinDir, $objDir, $stageArch, (Join-Path $stageArch "Samples\StoreScripts") | Out-Null

    $batchPath = Join-Path $objDir "compile-$targetArch.cmd"
    $batchLines = @(
        "@echo off",
        "call `"$vcvars`" $vcvarsArg >nul || exit /b 1",
        "rc.exe /nologo /fo `"$objDir\StoreTrainer.res`" `"$CppRoot\src\StoreTrainer.rc`" || exit /b 1",
        "cl.exe /nologo /std:c++20 /O2 /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /W4 /wd4100 /I`"$RsscIncDir`" `"$CppRoot\src\StoreTrainerMain.cpp`" `"$objDir\StoreTrainer.res`" /Fo`"$objDir\StoreTrainerMain.obj`" /Fe`"$outBinDir\StoreTrainer.exe`" /link /INCREMENTAL:NO /MANIFEST:NO /SUBSYSTEM:WINDOWS || exit /b 1",
        "cl.exe /nologo /std:c++20 /O2 /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /W4 /wd4100 /I`"$RsscIncDir`" `"$CppRoot\src\tests\StoreTrainerTests.cpp`" /Fo`"$objDir\StoreTrainerTests.obj`" /Fe`"$outBinDir\storetrainertests.exe`" /link /INCREMENTAL:NO /MANIFEST:NO || exit /b 1"
    )
    Set-Content -Path $batchPath -Value ($batchLines -join "`r`n") -Encoding ASCII

    & cmd.exe /c "`"$batchPath`""
    if ($LASTEXITCODE -ne 0) { throw "C++20 compilation failed for [$targetArch]!" }

    Copy-Item "$outBinDir\StoreTrainer.exe" "$stageArch\StoreTrainer.exe" -Force
    Copy-Item "$CppRoot\samples\storescripts\*.rssc" "$stageArch\Samples\StoreScripts\" -Force

    # Stage offline F1 Help module (`raggiesoft.storetrainer`) + native `RaggieSoftHelp.exe` viewer
    $helpModSrc = Join-Path $CppRoot "help\out\HelpModules\raggiesoft.storetrainer"
    if (Test-Path $helpModSrc) {
        New-Item -ItemType Directory -Force -Path "$stageArch\HelpModules\raggiesoft.storetrainer" | Out-Null
        Copy-Item "$helpModSrc\*" "$stageArch\HelpModules\raggiesoft.storetrainer\" -Recurse -Force
    }
    $viewerSrc = Join-Path $HelpStudioRoot "bin\$targetArch\RaggieSoftHelp.exe"
    if (Test-Path $viewerSrc) {
        New-Item -ItemType Directory -Force -Path "$stageArch\HelpViewer" | Out-Null
        Copy-Item $viewerSrc "$stageArch\HelpViewer\RaggieSoftHelp.exe" -Force
    }
    $kb = [math]::Round((Get-Item "$outBinDir\StoreTrainer.exe").Length / 1KB, 1)
    Write-Host "      [OK] Built StoreTrainer.exe ($kb KB, $targetArch)." -ForegroundColor Green
}

$nativeExe   = Join-Path $CppRoot "bin\$nativeArch\StoreTrainer.exe"
$nativeTests = Join-Path $CppRoot "bin\$nativeArch\storetrainertests.exe"

Write-Host "[3/4] Running StoreTrainer.exe --headless-smoke..." -ForegroundColor Cyan
$smokeSandbox = Join-Path $env:TEMP "st20-gui-smoke"
Remove-Item -Recurse -Force $smokeSandbox -ErrorAction SilentlyContinue
$pSmoke = Start-Process -FilePath $nativeExe -ArgumentList @("--headless-smoke", "--test-sandbox=$smokeSandbox") -Wait -PassThru
Remove-Item -Recurse -Force $smokeSandbox -ErrorAction SilentlyContinue
if ($pSmoke.ExitCode -ne 0) { throw "StoreTrainer.exe --headless-smoke failed ($($pSmoke.ExitCode))!" }
Write-Host "      [OK] Headless GUI smoke test passed." -ForegroundColor Green

Write-Host "[4/4] Running storetrainertests.exe C++20 verification suite..." -ForegroundColor Cyan
& $nativeTests $CppRoot
if ($LASTEXITCODE -ne 0) { throw "storetrainertests.exe reported failures!" }

Write-Host ""
Write-Host "ALL RAGGIESOFT STORETRAINER v2.0.0 x64 + ARM64 STATIC /MT BINARIES & SELF-TESTS PASSED!" -ForegroundColor Green
