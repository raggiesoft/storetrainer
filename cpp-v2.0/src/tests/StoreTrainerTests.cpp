// ================================================================================
// FILE: src/tests/StoreTrainerTests.cpp
// PROJECT: RaggieSoft StoreTrainer 2.0 — Automated C++20 Verification Suite
// WEBSITE: https://storetrainer.raggiesoft.com
// LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)
//
// PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
//   What does `storetrainertests.exe` verify automatically on every build?
//     1. `.stfx` JSON Round-Trip: Multi-trainer slots, StoreScript paths, hotkeys,
//        CPU core limits, and playtime counters save and reload losslessly.
//     2. Non-Destructive Classic `.stf` Upgrade (`1.0` & `1.1` -> `2.0`):
//        Converts classic INI StoreFiles while verifying byte-for-byte that the
//        original `.stf` file on disk is NEVER modified!
//     3. Classic IBM PC `CP437` `.NFO` ASCII Art Decoder & Shortcut Extractor:
//        Translates MS-DOS box-drawing bytes (`0xC9` -> `╔`) and extracts hotkey
//        rows (`[Numpad 1] - Unlimited Credits`) automatically.
//     4. Save-Game Backup ("Trainer Insurance") `.zip` Creation, Pruning & Restore.
//     5. Embedded `StoreScript` (`use storescript;`) Binary & JSON Save Patching +
//        `RSW702` Safety Sandbox enforcement.
//     6. Static `/MT` PE Import Directory Audit: Confirms `StoreTrainer.exe` has
//        ZERO `.NET` (`mscoree.dll`), ZERO dynamic CRT (`VCRUNTIME140.dll`,
//        `MSVCP140.dll`, `ucrtbase.dll`), and ZERO `WebView2` runtime dependencies!
// ================================================================================

#include "../StoreTrainerEngine.hpp"

#include <iostream>

namespace {

int gPassed = 0;
int gFailed = 0;

void Check(bool cond, const char* label) {
    if (cond) {
        ++gPassed;
        std::cout << "  [PASS] " << label << "\n";
    } else {
        ++gFailed;
        std::cerr << "  [FAIL] " << label << "\n";
    }
}

/// Inspects a compiled Windows `.exe` PE Import Directory on disk to verify 100%
/// static `/MT` linkage (zero `.NET`, zero `VCRUNTIME`/`MSVCP`/`ucrtbase` DLLs).
bool VerifyStaticMtPeImports(const std::filesystem::path& exePath) {
    std::ifstream in(exePath, std::ios::binary);
    if (!in) return false;
    std::vector<std::uint8_t> pe((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (pe.size() < 512 || pe[0] != 'M' || pe[1] != 'Z') return false;

    // Scan raw ASCII strings in the binary's import/rdata sections as a fast,
    // architecture-independent (`x64` + `ARM64`) forbidden-DLL check:
    const std::string haystack = rsw::rssc::plat::AsciiLower(
        std::string(reinterpret_cast<const char*>(pe.data()), pe.size()));

    for (const char* forbidden : {"mscoree.dll", "vcruntime140", "msvcp140", "ucrtbase.dll", "webview2loader.dll"}) {
        if (haystack.find(forbidden) != std::string::npos) {
            std::cerr << "    Forbidden dynamic dependency found in " << exePath.filename().string() << ": " << forbidden << "\n";
            return false;
        }
    }
    return true;
}

} // namespace

int wmain(int argc, wchar_t* argv[]) {
    const std::filesystem::path repoRoot = (argc > 1) ? std::filesystem::path(argv[1]) : std::filesystem::current_path();
    const std::filesystem::path tempRoot = std::filesystem::temp_directory_path() /
                                           (L"st20-unit-" + std::to_wstring(::GetCurrentProcessId()));
    std::error_code ec;
    std::filesystem::remove_all(tempRoot, ec);
    std::filesystem::create_directories(tempRoot, ec);

    std::cout << "Running RaggieSoft StoreTrainer 2.0 C++20 Self-Tests...\n";

    // 1. `.stfx` JSON Round-Trip
    {
        storetrainer::StoreFileProfile orig{};
        orig.displayName                = "Ad Astra: Orbital Command";
        orig.category                   = "Space Strategy";
        orig.isFavorite                 = true;
        orig.cpuCoreLimit               = 2;
        orig.launchGameFirst            = true;
        orig.launchDelaySeconds         = 4;
        orig.gamePath                   = "C:\\Games\\Orbital\\Orbital.exe";
        orig.gameSwitch                 = "-windowed";
        orig.totalPlayMinutes           = 125;
        orig.launchCount                = 7;
        orig.hotkeys                    = {{"Numpad 1", "Unlimited Credits"}, {"F5", "Instant Shield"}};
        auto& trn                       = orig.GetOrCreateActiveTrainer();
        trn.label                       = "+8 Campaign Trainer";
        trn.path                        = "C:\\Games\\Orbital\\trn.exe";
        trn.storeScriptPath             = "samples\\orbital-command-credits.rssc";

        const auto stfxFile = tempRoot / L"Orbital.stfx";
        std::string err;
        Check(storetrainer::SaveStfxFile(orig, stfxFile, err), ".stfx JSON profile saves cleanly");

        storetrainer::StoreFileProfile loaded{};
        Check(storetrainer::LoadStfxFile(stfxFile, loaded, err), ".stfx JSON profile reloads cleanly");
        Check(loaded.displayName == orig.displayName &&
              loaded.cpuCoreLimit == 2 &&
              loaded.launchGameFirst &&
              loaded.launchDelaySeconds == 4 &&
              loaded.hotkeys.size() == 2 &&
              loaded.GetOrCreateActiveTrainer().storeScriptPath == trn.storeScriptPath,
              ".stfx JSON preserves multi-trainer, StoreScript, hotkey & CPU core fields");
    }

    // 2. Non-Destructive Classic `.stf` (`STF.Version=1.0`) Import
    {
        const auto stfFile = tempRoot / L"ClassicGame.stf";
        const std::string classicIni =
            "[General]\r\n"
            "STF.Version=1.0\r\n"
            "LaunchDelay=3\r\n"
            "[Game]\r\n"
            "LaunchGameFirst=true\r\n"
            "Path=C:\\RetroGames\\Starlight\\Drift.exe\r\n"
            "Switch=-nosound\r\n"
            "[Trainer]\r\n"
            "TrainerLaunchesGame=false\r\n"
            "Path=C:\\RetroGames\\Starlight\\Plus4Trn.exe\r\n"
            "Switch=-fast\r\n";
        rsw::rssc::plat::WriteUtf8File(stfFile, classicIni);
        std::string beforeSha;
        rsw::rssc::plat::ComputeFileSha256Hex(stfFile, beforeSha);

        storetrainer::StoreFileProfile upgraded{};
        std::string err;
        Check(storetrainer::ImportClassicStfFile(stfFile, upgraded, err), "Classic .stf (v1.0/v1.1) imports cleanly");
        Check(upgraded.launchGameFirst && !upgraded.trainerLaunchesGame &&
              upgraded.launchDelaySeconds == 3 &&
              upgraded.gameSwitch == "-nosound" &&
              upgraded.GetOrCreateActiveTrainer().path == "C:\\RetroGames\\Starlight\\Plus4Trn.exe",
              "Classic .stf maps Game, Trainer, Switches, and LaunchDelay accurately");

        std::string afterSha;
        rsw::rssc::plat::ComputeFileSha256Hex(stfFile, afterSha);
        Check(!beforeSha.empty() && beforeSha == afterSha, "Original classic .stf file remains 100% byte-for-byte untouched");
    }

    // 3. Classic IBM PC `CP437` `.NFO` Box-Drawing & Shortcut Extractor
    {
        // `0xC9` = `╔`, `0xCD` = `═`, `0xBB` = `╗`, `0xBA` = `║` in CP437
        const std::vector<std::uint8_t> cp437Bytes = {
            0xC9, 0xCD, 0xCD, 0xBB, '\r', '\n',
            0xBA, ' ', '[', 'N', 'u', 'm', 'p', 'a', 'd', ' ', '1', ']', ' ', '-', ' ', 'U', 'n', 'l', 'i', 'm', 'i', 't', 'e', 'd', ' ', 'F', 'u', 'e', 'l', ' ', 0xBA, '\r', '\n',
            0xBA, ' ', 'F', '2', ' ', ':', ' ', 'F', 'u', 'l', 'l', ' ', 'S', 'h', 'i', 'e', 'l', 'd', 's', ' ', 0xBA, '\r', '\n'
        };
        const std::wstring wide = storetrainer::DecodeCp437ToWide(cp437Bytes);
        Check(!wide.empty() && wide[0] == 0x2554 && wide[1] == 0x2550, "CP437 decodes MS-DOS double-line box art (U+2554 / U+2550)");
        const auto keys = storetrainer::ExtractHotkeysFromNfoText(wide);
        Check(keys.size() == 2 && keys[0].keys == "Numpad 1" && keys[1].keys == "F2",
              "Shortcut key extractor parses [Numpad 1] and F2 rows inside CP437 box borders");
    }

    // 4. Save-Game Backup ("Trainer Insurance") Creation, Pruning & 1-Click Restore
    {
        auto paths = storetrainer::StoreTrainerLibraryPaths::Resolve(tempRoot / L"LibrarySandbox");
        const auto saveDir = tempRoot / L"MockGameSaves";
        std::filesystem::create_directories(saveDir, ec);
        rsw::rssc::plat::WriteUtf8File(saveDir / L"campaign.sav", "GOLD=5000");

        storetrainer::StoreFileProfile prof{};
        prof.displayName    = "Ironstone";
        prof.saveFolderPath = rsw::rssc::plat::WideToUtf8(saveDir.wstring());
        prof.maxSaveBackups = 2;

        std::filesystem::path z1, z2, z3;
        std::string err;
        Check(storetrainer::CreateSaveGameBackupZip(paths, prof, z1, err), "Creates Save-Game Backup .zip #1");
        Check(storetrainer::CreateSaveGameBackupZip(paths, prof, z2, err), "Creates Save-Game Backup .zip #2");
        Check(storetrainer::CreateSaveGameBackupZip(paths, prof, z3, err), "Creates Save-Game Backup .zip #3");
        const auto listed = storetrainer::ListSaveBackupsForProfile(paths, prof);
        Check(listed.size() == 2, "Rolling backup retention prunes older snapshots to maxSaveBackups (2)");

        // Corrupt the live save and restore from snapshot!
        rsw::rssc::plat::WriteUtf8File(saveDir / L"campaign.sav", "CORRUPTED");
        Check(storetrainer::RestoreSaveGameBackupZip(listed[0].zipPath, saveDir, err), "Restores Save-Game Backup .zip cleanly");
        std::string restoredTxt;
        rsw::rssc::plat::ReadUtf8File(saveDir / L"campaign.sav", restoredTxt);
        Check(restoredTxt == "GOLD=5000", "Restored save file matches original pre-trainer bytes");
    }

    // 5. Embedded `StoreScript` (`use storescript;`) Sample Self-Tests, Binary/JSON Patching & Sandbox Gate
    {
        for (const wchar_t* sampleLeaf : {L"orbital-command-credits.rssc", L"ironstone-tactics-party-save.rssc", L"starlight-drift-unlocks.rssc"}) {
            const auto samplePath = repoRoot / L"samples" / L"storescripts" / sampleLeaf;
            std::string code;
            if (rsw::rssc::plat::ReadUtf8File(samplePath, code)) {
                const auto res = storetrainer::ValidateAndTestStoreScript(code, samplePath);
                Check(res.ok && res.testsFailed == 0, ("Sample StoreScript passes check & tests: " + rsw::rssc::plat::WideToUtf8(sampleLeaf)).c_str());
            }
        }

        // Apply JSON StoreScript patch end-to-end (and verify `.storetrainer.bak` creation!)
        const auto jsonSave = tempRoot / L"party-slot1.json";
        rsw::rssc::plat::WriteUtf8File(jsonSave, "{ \"party\": { \"gold\": 400, \"supplies\": 10 } }");
        std::string rpgScript;
        rsw::rssc::plat::ReadUtf8File(repoRoot / L"samples" / L"storescripts" / L"ironstone-tactics-party-save.rssc", rpgScript);
        const auto patchRes = storetrainer::ApplyStoreScriptToSaveFile(rpgScript, {}, jsonSave);
        Check(patchRes.ok && std::filesystem::exists(tempRoot / L"party-slot1.json.storetrainer.bak"),
              "ApplyStoreScriptToSaveFile patches JSON save and writes automatic .storetrainer.bak backup");

        // Verify `RSW702` capability sandbox blocks `proc.run(...)` inside a `use storescript;` script!
        const std::string hostile = "use storescript;\nproc.run(\"cmd.exe\");\n";
        const auto hostileRes = storetrainer::ValidateAndTestStoreScript(hostile);
        Check(!hostileRes.ok, "RSW702 Save-File Safety Sandbox blocks process execution inside StoreScript");
    }

    // 6. Static `/MT` PE Import Audit across `arm64` and `x64` builds
    for (const wchar_t* arch : {L"arm64", L"x64"}) {
        const auto exe = repoRoot / L"bin" / arch / L"StoreTrainer.exe";
        if (std::filesystem::exists(exe, ec)) {
            Check(VerifyStaticMtPeImports(exe),
                  ("Static /MT zero-.NET & zero-VCRUNTIME PE import check (" + rsw::rssc::plat::WideToUtf8(arch) + ")").c_str());
        }
    }

    std::filesystem::remove_all(tempRoot, ec);
    std::cout << "\nSummary: " << gPassed << " passed, " << gFailed << " failed.\n";
    return (gFailed == 0) ? 0 : 1;
}
