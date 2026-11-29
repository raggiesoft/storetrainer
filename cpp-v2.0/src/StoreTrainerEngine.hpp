// ================================================================================
// FILE: src/StoreTrainerEngine.hpp
// PROJECT: RaggieSoft StoreTrainer 2.0 (Zero-Dependency Static /MT Win32 C++20)
// WEBSITE: https://storetrainer.raggiesoft.com
// LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)
//
// PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
//   What does `StoreTrainerEngine.hpp` do?
//     This header implements all of the core desktop automation and game-safety
//     workflows behind StoreTrainer 2.0:
//
//       1. Library Folder Discovery (`StoreTrainerLibraryPaths`):
//          - Resolves `Documents\StoreFiles\` for modern `.stfx` game profiles,
//            `Documents\StoreFiles\SaveBackups\` for rolling save-game backups,
//            `Documents\StoreFiles\Trainers\` for unpacked trainer archives, AND
//            `Documents\My StoreFiles\` for classic StoreTrainer 1.0 / 1.1 `.stf`
//            files (plus `--test-sandbox=<dir>` isolation for automated testing!).
//
//       2. Pre-Launch Save-Game Backup & 1-Click Restore ("Trainer Insurance"):
//          - Compresses a game's save folder into a timestamped `.zip` snapshot
//            before launching with a trainer or applying a StoreScript save patch,
//            automatically pruning older snapshots past `maxSaveBackups`!
//
//       3. Trainer `.ZIP` Archive Inspector & Protected-Folder Extractor:
//          - Lists and extracts downloaded `.zip` trainer packages safely (blocking
//            `../` Zip-Slip traversal paths), automatically spotting `.exe` trainers
//            and `.nfo` / `file_id.diz` info files, and cleanly requesting Windows
//            permission (`--elevated-copy`) ONLY when extracting directly into a
//            protected `Program Files` game directory!
//
//       4. Native Embedded `StoreScript` (`use storescript;`) Engine:
//          - Compiles, runs `test` checks, and applies binary or JSON save-game
//            patches directly in-process via `RaggieScriptVm`, creating a safety
//            `.bak` backup copy before touching any save file!
//
//       5. Dual-Mode Game & Companion Trainer Launcher + Session Tracker:
//          - Supports *Play with Trainer* vs. *Play Unassisted*, Launch Order
//            (*Start Together*, *Trainer Starts Game*, *Start Game First*),
//            `0–30s` Launch Delay, *Wait for Game Window Ready*, CPU Core Limiter
//            (`1` or `2` CPU cores for classic 1990s/2000s games!), Auto-Close
//            Companion Trainer when you exit the game, and automatic Playtime
//            recording!
//
//       6. Desktop Shortcut Creator (`.lnk`), Offline `F1` Help Router, & PNG
//          Window Screenshot Exporter (`WindowsCodecs.lib` WIC).
// ================================================================================

#pragma once

#include "StoreTrainerIds.hpp"
#include "StoreTrainerModel.hpp"

#include <objbase.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wincodec.h>

#include <chrono>
#include <thread>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "windowscodecs.lib")

namespace storetrainer {

// ================================================================================
// SECTION 1: Standard User Folders & Isolated Test Sandbox Resolution
// ================================================================================

struct StoreTrainerLibraryPaths {
    std::filesystem::path documentsRoot;
    std::filesystem::path storeFilesDir;       // `Documents\StoreFiles` (`.stfx`)
    std::filesystem::path classicStoreDir;     // `Documents\My StoreFiles` (`.stf` v1.0 / v1.1)
    std::filesystem::path saveBackupsRoot;     // `Documents\StoreFiles\SaveBackups`
    std::filesystem::path extractedTrainersDir;// `Documents\StoreFiles\Trainers`
    std::filesystem::path settingsJsonPath;    // `Documents\StoreFiles\storetrainer-ui.json`

    static StoreTrainerLibraryPaths Resolve(const std::filesystem::path& optionalSandbox = {}) {
        StoreTrainerLibraryPaths out{};
        if (!optionalSandbox.empty()) {
            out.documentsRoot = optionalSandbox / L"Documents";
        } else {
            PWSTR rawDocs = nullptr;
            if (SUCCEEDED(::SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_CREATE, nullptr, &rawDocs)) && rawDocs) {
                out.documentsRoot = rawDocs;
                ::CoTaskMemFree(rawDocs);
            } else {
                wchar_t prof[MAX_PATH + 1]{};
                ::GetEnvironmentVariableW(L"USERPROFILE", prof, MAX_PATH);
                out.documentsRoot = std::filesystem::path(prof) / L"Documents";
            }
        }
        out.storeFilesDir        = out.documentsRoot / L"StoreFiles";
        out.classicStoreDir      = out.documentsRoot / L"My StoreFiles";
        out.saveBackupsRoot      = out.storeFilesDir / L"SaveBackups";
        out.extractedTrainersDir = out.storeFilesDir / L"Trainers";
        out.settingsJsonPath     = out.storeFilesDir / L"storetrainer-ui.json";

        std::error_code ec;
        std::filesystem::create_directories(out.storeFilesDir, ec);
        std::filesystem::create_directories(out.saveBackupsRoot, ec);
        std::filesystem::create_directories(out.extractedTrainersDir, ec);
        return out;
    }
};

/// Sanitizes a game title into a safe Windows filename stem (`"Ad Astra: Orbital"` -> `"Ad Astra - Orbital"`).
inline std::wstring SanitizeFileStemWide(std::wstring_view rawTitle) {
    std::wstring out;
    for (wchar_t ch : rawTitle) {
        if (ch == L':' ) {
            out += L" -";
        } else if (ch == L'<' || ch == L'>' || ch == L'"' || ch == L'/' || ch == L'\\' || ch == L'|' || ch == L'?' || ch == L'*' || ch < 32) {
            out.push_back(L'_');
        } else {
            out.push_back(ch);
        }
    }
    while (!out.empty() && (out.back() == L' ' || out.back() == L'.')) out.pop_back();
    while (!out.empty() && out.front() == L' ') out.erase(out.begin());
    return out.empty() ? L"GameProfile" : out;
}

/// Loads all `.stfx` game profiles inside `storeFilesDir`, sorted with Favorites (`★`) first!
inline std::vector<StoreFileProfile> LoadAllLibraryProfiles(const std::filesystem::path& storeFilesDir) {
    std::vector<StoreFileProfile> list;
    std::error_code ec;
    if (!std::filesystem::is_directory(storeFilesDir, ec)) return list;

    for (const auto& entry : std::filesystem::directory_iterator(storeFilesDir, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        const std::wstring ext = entry.path().extension().wstring();
        if (!rsw::rssc::plat::EqualsIgnoreCase(rsw::rssc::plat::WideToUtf8(ext), ".stfx")) continue;

        StoreFileProfile p{};
        std::string err;
        if (LoadStfxFile(entry.path(), p, err)) {
            list.push_back(std::move(p));
        }
    }

    std::sort(list.begin(), list.end(), [](const StoreFileProfile& a, const StoreFileProfile& b) {
        if (a.isFavorite != b.isFavorite) return a.isFavorite > b.isFavorite;
        return ::_wcsicmp(a.DisplayTitleWide().c_str(), b.DisplayTitleWide().c_str()) < 0;
    });
    return list;
}

// ================================================================================
// SECTION 2: Pre-Launch Save-Game Backup & 1-Click Restore ("Trainer Insurance")
// ================================================================================

struct SaveBackupSnapshot {
    std::filesystem::path zipPath;
    std::wstring          displayLabel;
    std::uint64_t         sizeBytes = 0;
};

inline std::filesystem::path ProfileSaveBackupFolder(
    const StoreTrainerLibraryPaths& paths,
    const StoreFileProfile& profile)
{
    return paths.saveBackupsRoot / SanitizeFileStemWide(profile.DisplayTitleWide());
}

inline std::vector<SaveBackupSnapshot> ListSaveBackupsForProfile(
    const StoreTrainerLibraryPaths& paths,
    const StoreFileProfile& profile)
{
    std::vector<SaveBackupSnapshot> out;
    const auto dir = ProfileSaveBackupFolder(paths, profile);
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) return out;

    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        if (!rsw::rssc::plat::EqualsIgnoreCase(rsw::rssc::plat::WideToUtf8(entry.path().extension().wstring()), ".zip")) continue;
        SaveBackupSnapshot snap{};
        snap.zipPath      = entry.path();
        snap.sizeBytes    = entry.file_size(ec);
        snap.displayLabel = entry.path().filename().wstring() + L" (" +
                            std::to_wstring(std::max<std::uint64_t>(1, snap.sizeBytes / 1024)) + L" KB)";
        out.push_back(std::move(snap));
    }
    // Newest timestamped `.zip` first!
    std::sort(out.begin(), out.end(), [](const SaveBackupSnapshot& a, const SaveBackupSnapshot& b) {
        return a.zipPath.filename().wstring() > b.zipPath.filename().wstring();
    });
    return out;
}

/// Creates a rolling `.zip` snapshot of `profile.saveFolderPath` and prunes older snapshots
/// beyond `profile.maxSaveBackups`.
inline bool CreateSaveGameBackupZip(
    const StoreTrainerLibraryPaths& paths,
    const StoreFileProfile& profile,
    std::filesystem::path& outCreatedZip,
    std::string& outErr)
{
    if (profile.saveFolderPath.empty()) {
        outErr = "No Save-Game Folder has been configured on this game profile yet.";
        return false;
    }
    const std::filesystem::path saveSrc(rsw::rssc::plat::Utf8ToWide(profile.saveFolderPath));
    std::error_code ec;
    if (!std::filesystem::exists(saveSrc, ec)) {
        outErr = "The configured Save-Game Folder could not be found on disk.";
        return false;
    }

    const auto backupDir = ProfileSaveBackupFolder(paths, profile);
    std::filesystem::create_directories(backupDir, ec);

    const std::string stamp = rsw::rssc::domain_engines::FormatUnixTimestamp(
        rsw::rssc::domain_engines::UnixSecondsNow(), true, "YYYYMMDD-HHmmss");
    // Ensure uniqueness if two backups run within the same second in automated tests:
    int suffix = 0;
    do {
        const std::string name = suffix == 0
            ? ("save-backup-" + stamp + ".zip")
            : ("save-backup-" + stamp + "-" + std::to_string(suffix) + ".zip");
        outCreatedZip = backupDir / rsw::rssc::plat::Utf8ToWide(name);
        ++suffix;
    } while (std::filesystem::exists(outCreatedZip, ec));

    std::string sha256;
    if (!rsw::rssc::archive_engine::CreateArchiveByKind(
            rsw::rssc::archive_engine::ArchiveKind::Zip,
            saveSrc,
            outCreatedZip,
            sha256,
            outErr)) {
        return false;
    }

    // Prune older snapshots past `maxSaveBackups`.
    const int keepMax = std::clamp(profile.maxSaveBackups, 1, 50);
    const auto all    = ListSaveBackupsForProfile(paths, profile);
    for (std::size_t i = static_cast<std::size_t>(keepMax); i < all.size(); ++i) {
        std::filesystem::remove(all[i].zipPath, ec);
    }
    return true;
}

/// Restores a `.zip` save snapshot cleanly back into `profile.saveFolderPath`.
inline bool RestoreSaveGameBackupZip(
    const std::filesystem::path& zipFile,
    const std::filesystem::path& targetSaveFolder,
    std::string& outErr)
{
    std::error_code ec;
    std::filesystem::create_directories(targetSaveFolder, ec);
    int extractedCount = 0;
    return rsw::rssc::archive_engine::ExtractArchiveStaged(
        rsw::rssc::archive_engine::ArchiveKind::Zip,
        zipFile,
        targetSaveFolder,
        "",
        [](const std::filesystem::path& stagedSrc, const std::filesystem::path& finalDst) {
            std::error_code copyEc;
            if (!finalDst.parent_path().empty()) {
                std::filesystem::create_directories(finalDst.parent_path(), copyEc);
            }
            std::filesystem::copy_file(stagedSrc, finalDst, std::filesystem::copy_options::overwrite_existing, copyEc);
            return !copyEc;
        },
        extractedCount,
        outErr);
}

// ================================================================================
// SECTION 3: Trainer `.ZIP` Inspector & Protected-Folder Extractor (`--elevated-copy`)
// ================================================================================

struct ExtractedTrainerSummary {
    int                   fileCount = 0;
    std::filesystem::path detectedTrainerExe;
    std::filesystem::path detectedNfoFile;
    std::filesystem::path detectedStoreScript;
};

/// Copies all files from `srcDir` into `dstDir` (invoked directly or via `--elevated-copy`).
inline bool CopyTreeOverwrite(const std::filesystem::path& srcDir, const std::filesystem::path& dstDir) {
    std::error_code ec;
    std::filesystem::create_directories(dstDir, ec);
    if (ec) return false;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(srcDir, ec)) {
        if (ec || !entry.is_regular_file(ec)) continue;
        const auto rel    = std::filesystem::relative(entry.path(), srcDir, ec);
        const auto target = dstDir / rel;
        if (!target.parent_path().empty()) {
            std::filesystem::create_directories(target.parent_path(), ec);
            if (ec) return false;
        }
        std::filesystem::copy_file(entry.path(), target, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) return false;
    }
    return true;
}

/// Extracts a trainer `.zip` archive into `destFolder` (offering automatic UAC elevation
/// via `--elevated-copy` if `allowElevationPrompt` is true and `destFolder` is write-protected!)
/// and auto-discovers any `.exe`, `.nfo` / `file_id.diz`, and `.rssc` files inside!
inline bool ExtractTrainerZipArchive(
    const std::filesystem::path& zipFile,
    const std::filesystem::path& destFolder,
    bool allowElevationPrompt,
    ExtractedTrainerSummary& outSummary,
    std::string& outErr)
{
    outSummary = ExtractedTrainerSummary{};
    std::error_code ec;

    // Step 1: Unpack safely into an isolated temporary folder FIRST (verifying Zip-Slip!).
    const std::filesystem::path stagingDir =
        std::filesystem::temp_directory_path(ec) /
        (L"st-zip-" + std::to_wstring(::GetCurrentProcessId()) + L"-" +
         std::to_wstring(rsw::rssc::domain_engines::UnixMillisNow() & 0xFFFFF));

    int count = 0;
    const bool unpacked = rsw::rssc::archive_engine::ExtractArchiveStaged(
        rsw::rssc::archive_engine::ArchiveKind::Zip,
        zipFile,
        stagingDir,
        "",
        [](const std::filesystem::path& stagedSrc, const std::filesystem::path& finalDst) {
            std::error_code cEc;
            if (!finalDst.parent_path().empty()) std::filesystem::create_directories(finalDst.parent_path(), cEc);
            std::filesystem::copy_file(stagedSrc, finalDst, std::filesystem::copy_options::overwrite_existing, cEc);
            return !cEc;
        },
        count,
        outErr);

    if (!unpacked) {
        std::filesystem::remove_all(stagingDir, ec);
        return false;
    }

    // Step 2: Copy from `stagingDir` into `destFolder` (falling back to elevated `--elevated-copy`
    // ONLY if normal user copy fails due to protected `Program Files` permissions!).
    bool copied = CopyTreeOverwrite(stagingDir, destFolder);
    if (!copied && allowElevationPrompt) {
        wchar_t selfExe[MAX_PATH + 1]{};
        ::GetModuleFileNameW(nullptr, selfExe, MAX_PATH);
        const std::wstring params = L"--elevated-copy \"" + stagingDir.wstring() + L"\" \"" + destFolder.wstring() + L"\"";

        SHELLEXECUTEINFOW sei{};
        sei.cbSize       = sizeof(sei);
        sei.fMask        = SEE_MASK_NOCLOSEPROCESS;
        sei.lpVerb       = L"runas";
        sei.lpFile       = selfExe;
        sei.lpParameters = params.c_str();
        sei.nShow        = SW_HIDE;
        if (::ShellExecuteExW(&sei) && sei.hProcess) {
            ::WaitForSingleObject(sei.hProcess, 60000);
            DWORD exitCode = 1;
            ::GetExitCodeProcess(sei.hProcess, &exitCode);
            ::CloseHandle(sei.hProcess);
            copied = (exitCode == 0);
        }
    }

    std::filesystem::remove_all(stagingDir, ec);
    if (!copied) {
        outErr = "Could not write trainer files into the selected destination folder.";
        return false;
    }

    // Step 3: Discover extracted `.exe`, `.nfo` / `file_id.diz` / `readme.txt`, and `.rssc` files.
    outSummary.fileCount = count;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(destFolder, ec)) {
        if (ec || !entry.is_regular_file(ec)) continue;
        const std::string ext  = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::WideToUtf8(entry.path().extension().wstring()));
        const std::string leaf = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::WideToUtf8(entry.path().filename().wstring()));

        if (ext == ".exe" && outSummary.detectedTrainerExe.empty()) {
            outSummary.detectedTrainerExe = entry.path();
        } else if (ext == ".rssc" && outSummary.detectedStoreScript.empty()) {
            outSummary.detectedStoreScript = entry.path();
        } else if (ext == ".nfo" || leaf == "file_id.diz") {
            outSummary.detectedNfoFile = entry.path();
        } else if (ext == ".txt" && outSummary.detectedNfoFile.empty() &&
                   (leaf.find("read") != std::string::npos || leaf.find("trn") != std::string::npos || leaf.find("cheat") != std::string::npos)) {
            outSummary.detectedNfoFile = entry.path();
        }
    }
    return true;
}

// ================================================================================
// SECTION 4: Embedded `StoreScript` (`use storescript;`) Compiler, Tester & Patcher
// ================================================================================

struct StoreScriptRunSummary {
    bool        ok              = false;
    int         testsPassed     = 0;
    int         testsFailed     = 0;
    std::string profileTitle;
    std::string backupFileCreated;
    std::string reportLog;
};

/// Validates a `.rssc` source string, enforces that it uses the `storescript` safety
/// sandbox (`RSW702`), and runs any built-in `test "..." { ... }` blocks!
inline StoreScriptRunSummary ValidateAndTestStoreScript(
    const std::string& scriptSource,
    const std::filesystem::path& optionalScriptPath = {})
{
    StoreScriptRunSummary sum{};
    std::ostringstream log;

    rsw::rssc::ScriptProgram prog{};
    std::vector<rsw::rssc::ScriptDiagnostic> diags;
    if (!rsw::rssc::CompileRaggieScriptText(scriptSource, optionalScriptPath, prog, diags, {})) {
        log << "Script Check Found Issues:\r\n";
        for (const auto& d : diags) {
            log << "  Line " << d.line << ": [" << d.code << "] " << d.message << "\r\n";
        }
        sum.reportLog = log.str();
        return sum;
    }

    // Require `use storescript;` so StoreTrainer NEVER executes unrestricted setup scripts
    // inside the Save-Game Patcher!
    bool hasStoreScriptSandbox = false;
    for (const auto& dom : prog.importedDomains) {
        if (rsw::rssc::plat::EqualsIgnoreCase(dom, "storescript")) {
            hasStoreScriptSandbox = true;
            break;
        }
    }
    if (!hasStoreScriptSandbox) {
        sum.reportLog = "Safety Check: Save-trainer scripts must begin with 'use storescript;' so they run inside the Save-File Safety Sandbox.\r\n";
        return sum;
    }

    rsw::rssc::RaggieScriptVm vm(prog);
    const auto tests = vm.RunTests();
    log << "StoreScript Safety Check Passed (0 syntax or sandbox issues).\r\n";
    if (tests.empty()) {
        log << "No self-test blocks declared in script.\r\n";
    } else {
        for (const auto& t : tests) {
            if (t.passed) {
                ++sum.testsPassed;
                log << "  [PASS] " << t.name << " (" << t.durationMs << " ms)\r\n";
            } else {
                ++sum.testsFailed;
                log << "  [FAIL] " << t.name << " — " << t.errorMessage << "\r\n";
            }
        }
    }
    sum.ok        = (sum.testsFailed == 0);
    sum.reportLog = log.str();
    return sum;
}

/// Applies a `use storescript;` `.rssc` script (`fn applyPatch(...)` or top-level patch)
/// to a target binary or `.json` save file on disk, automatically creating a `.bak`
/// backup copy right next to the save file before modifying anything!
inline StoreScriptRunSummary ApplyStoreScriptToSaveFile(
    const std::string& scriptSource,
    const std::filesystem::path& optionalScriptPath,
    const std::filesystem::path& targetSaveFile)
{
    StoreScriptRunSummary sum{};
    std::error_code ec;
    if (!std::filesystem::is_regular_file(targetSaveFile, ec)) {
        sum.reportLog = "Please choose an existing save-game file on disk before applying a patch.\r\n";
        return sum;
    }

    rsw::rssc::ScriptProgram prog{};
    std::vector<rsw::rssc::ScriptDiagnostic> diags;
    if (!rsw::rssc::CompileRaggieScriptText(scriptSource, optionalScriptPath, prog, diags, {})) {
        std::ostringstream log;
        for (const auto& d : diags) {
            log << "Line " << d.line << ": [" << d.code << "] " << d.message << "\r\n";
        }
        sum.reportLog = log.str();
        return sum;
    }

    bool hasStoreScriptSandbox = false;
    for (const auto& dom : prog.importedDomains) {
        if (rsw::rssc::plat::EqualsIgnoreCase(dom, "storescript")) {
            hasStoreScriptSandbox = true;
            break;
        }
    }
    if (!hasStoreScriptSandbox) {
        sum.reportLog = "Blocked: Save-trainer scripts must declare 'use storescript;' at the top of the file.\r\n";
        return sum;
    }

    // Step 1: Read original save file bytes AND create an automatic `.storetrainer.bak` backup!
    std::ifstream in(targetSaveFile, std::ios::binary);
    if (!in) {
        sum.reportLog = "Could not open the selected save file for reading.\r\n";
        return sum;
    }
    std::vector<std::uint8_t> rawBytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    std::filesystem::path bakPath = targetSaveFile;
    bakPath += L".storetrainer.bak";
    std::filesystem::copy_file(targetSaveFile, bakPath, std::filesystem::copy_options::overwrite_existing, ec);
    sum.backupFileCreated = rsw::rssc::plat::WideToUtf8(bakPath.wstring());

    // Step 2: Hydrate both the binary buffer AND (if `.json` or `{...}`) the JSON buffer.
    rsw::rssc::RaggieScriptVm vm(prog);
    vm.LoadStoreScriptBuffer(rawBytes);

    const std::string extLow = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::WideToUtf8(targetSaveFile.extension().wstring()));
    const std::string asText(reinterpret_cast<const char*>(rawBytes.data()), rawBytes.size());
    const std::string trimmed = rsw::rssc::plat::TrimAscii(asText);
    const bool isJsonSave = (extLow == ".json") || (!trimmed.empty() && trimmed.front() == '{' && trimmed.back() == '}');
    if (isJsonSave) {
        vm.LoadStoreScriptJson(asText);
    }

    std::string initErr;
    if (!vm.InitializeForMsiCustomAction({}, initErr)) {
        sum.reportLog = "StoreScript startup error: " + initErr + "\r\n";
        return sum;
    }

    // Step 3: If the script defines `fn applyPatch(...)`, call it and check its boolean return!
    bool hasApplyFn = false;
    for (const auto& fn : prog.functions) {
        if (fn.name == "applyPatch") {
            hasApplyFn = true;
            break;
        }
    }
    if (hasApplyFn) {
        std::string fnErr;
        const rsw::rssc::Value ret = vm.InvokeFunction("applyPatch", {}, fnErr);
        if (!fnErr.empty()) {
            sum.reportLog = "StoreScript error during applyPatch(): " + fnErr + "\r\n";
            return sum;
        }
        if (ret.kind == rsw::rssc::ValKind::Bool && !ret.AsBool()) {
            sum.reportLog = "applyPatch() reported that the expected save signature was not found. Your save file was left unchanged.\r\n";
            return sum;
        }
    }

    // Step 4: Write the updated JSON or binary save buffer back to `targetSaveFile`.
    if (isJsonSave && !vm.ExportStoreScriptJson().empty()) {
        if (!rsw::rssc::plat::WriteUtf8File(targetSaveFile, vm.ExportStoreScriptJson() + "\n")) {
            sum.reportLog = "Could not write updated JSON save file to disk.\r\n";
            return sum;
        }
    } else {
        const auto& outBytes = vm.ExportStoreScriptBuffer();
        std::ofstream out(targetSaveFile, std::ios::binary | std::ios::trunc);
        if (!out) {
            sum.reportLog = "Could not write updated binary save file to disk.\r\n";
            return sum;
        }
        out.write(reinterpret_cast<const char*>(outBytes.data()), static_cast<std::streamsize>(outBytes.size()));
    }

    sum.ok        = true;
    sum.reportLog = "Save patch applied cleanly! Automatic backup saved to:\r\n  " + sum.backupFileCreated + "\r\n";
    return sum;
}

// ================================================================================
// SECTION 5: Dual-Mode Game & Trainer Launcher, CPU Limiter & Session Tracker
// ================================================================================

namespace proc_detail {

inline bool StartConfiguredProcess(
    const std::string& exePathUtf8,
    const std::string& argsUtf8,
    const std::string& workDirUtf8,
    int cpuCoreLimit,
    PROCESS_INFORMATION& outPi,
    std::wstring& outErrWide)
{
    outPi = PROCESS_INFORMATION{};
    const std::filesystem::path exePath(rsw::rssc::plat::Utf8ToWide(exePathUtf8));
    std::error_code ec;
    if (!std::filesystem::is_regular_file(exePath, ec)) {
        outErrWide = L"Could not find file on disk:\n" + exePath.wstring();
        return false;
    }

    std::wstring workDir = rsw::rssc::plat::Utf8ToWide(workDirUtf8);
    if (workDir.empty() && exePath.has_parent_path()) {
        workDir = exePath.parent_path().wstring();
    }

    std::wstring cmdLine = L"\"" + exePath.wstring() + L"\"";
    if (!argsUtf8.empty()) {
        cmdLine += L" " + rsw::rssc::plat::Utf8ToWide(argsUtf8);
    }
    std::vector<wchar_t> mutableCmd(cmdLine.begin(), cmdLine.end());
    mutableCmd.push_back(L'\0');

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    if (!::CreateProcessW(
            exePath.wstring().c_str(),
            mutableCmd.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            workDir.empty() ? nullptr : workDir.c_str(),
            &si,
            &outPi)) {
        // If `CreateProcessW` returned `ERROR_ELEVATION_REQUIRED` (740 — common for trainers!),
        // fall back to `ShellExecuteExW` so Windows prompts cleanly.
        if (::GetLastError() == ERROR_ELEVATION_REQUIRED) {
            const std::wstring wArgs = rsw::rssc::plat::Utf8ToWide(argsUtf8);
            SHELLEXECUTEINFOW sei{};
            sei.cbSize       = sizeof(sei);
            sei.fMask        = SEE_MASK_NOCLOSEPROCESS;
            sei.lpVerb       = L"open";
            sei.lpFile       = exePath.wstring().c_str();
            sei.lpParameters = wArgs.empty() ? nullptr : wArgs.c_str();
            sei.lpDirectory  = workDir.empty() ? nullptr : workDir.c_str();
            sei.nShow        = SW_SHOWNORMAL;
            if (::ShellExecuteExW(&sei)) {
                outPi.hProcess = sei.hProcess;
                return true;
            }
        }
        outErrWide = L"Windows could not start:\n" + exePath.wstring();
        return false;
    }

    // Apply optional Classic PC CPU Core Affinity Limiter (`1` = Core 0, `2` = Cores 0 & 1).
    if (cpuCoreLimit == 1 || cpuCoreLimit == 2) {
        const DWORD_PTR mask = (cpuCoreLimit == 1) ? 0x1u : 0x3u;
        ::SetProcessAffinityMask(outPi.hProcess, mask);
    }
    return true;
}

inline void GracefullyCloseTrainerProcess(HANDLE hTrainerProc, DWORD trainerPid) {
    if (!hTrainerProc) return;
    DWORD waitRes = ::WaitForSingleObject(hTrainerProc, 0);
    if (waitRes == WAIT_OBJECT_0) return;

    // Ask all top-level windows owned by `trainerPid` to close cleanly (`WM_CLOSE`) first!
    if (trainerPid != 0) {
        ::EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
            DWORD pid = 0;
            ::GetWindowThreadProcessId(hwnd, &pid);
            if (pid == static_cast<DWORD>(lParam)) {
                ::PostMessageW(hwnd, WM_CLOSE, 0, 0);
            }
            return TRUE;
        }, static_cast<LPARAM>(trainerPid));
    }
    if (::WaitForSingleObject(hTrainerProc, 1500) != WAIT_OBJECT_0) {
        ::TerminateProcess(hTrainerProc, 0);
    }
}

} // namespace proc_detail

/// Launches `profile` either with its active companion trainer (`withTrainer = true`)
/// or completely unassisted (`withTrainer = false`), optionally tracking session
/// playtime and auto-closing the trainer on a background thread when the game exits!
inline bool LaunchGameSession(
    HWND ownerHwnd,
    const StoreTrainerLibraryPaths& paths,
    StoreFileProfile& profile,
    bool withTrainer,
    bool blockUntilGameExits,
    std::wstring& outStatusMessage)
{
    TrainerEntry& trn = profile.GetOrCreateActiveTrainer();

    // 1. Validate required paths.
    if (profile.gamePath.empty() && (!withTrainer || !profile.trainerLaunchesGame)) {
        outStatusMessage = L"Please select the Game Executable (.exe) before starting.";
        return false;
    }
    if (withTrainer && trn.path.empty()) {
        outStatusMessage = L"No companion trainer executable is set on this slot—use 'Play Unassisted' or browse for a trainer.";
        return false;
    }

    // 2. Verify Trusted Trainer File Snapshot if enabled!
    if (withTrainer && trn.verifyBeforeLaunch && !trn.sha256Fingerprint.empty()) {
        std::string currentHash;
        const std::filesystem::path tp(rsw::rssc::plat::Utf8ToWide(trn.path));
        if (!rsw::rssc::plat::ComputeFileSha256Hex(tp, currentHash) ||
            !rsw::rssc::plat::EqualsIgnoreCase(currentHash, trn.sha256Fingerprint)) {
            const int choice = ::MessageBoxW(
                ownerHwnd,
                L"Heads up: This companion trainer file has changed on disk since you saved its trusted snapshot.\n\n"
                L"Do you still want to launch this trainer?",
                L"Trainer File Changed — RaggieSoft StoreTrainer",
                MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2);
            if (choice != IDYES) {
                outStatusMessage = L"Launch cancelled because the trainer file did not match its saved snapshot.";
                return false;
            }
        }
    }

    // 3. Run Pre-Launch Save-Game Backup ("Trainer Insurance") if requested!
    if (withTrainer && profile.backupSavesBeforeLaunch && !profile.saveFolderPath.empty()) {
        std::filesystem::path zipOut;
        std::string bakErr;
        (void)CreateSaveGameBackupZip(paths, profile, zipOut, bakErr);
    }

    // 4. Launch processes in the player's chosen order.
    PROCESS_INFORMATION gamePi{};
    PROCESS_INFORMATION trnPi{};
    std::wstring launchErr;

    const int delayMs = std::clamp(profile.launchDelaySeconds, 0, 30) * 1000;

    if (!withTrainer) {
        if (!proc_detail::StartConfiguredProcess(profile.gamePath, profile.gameSwitch, profile.gameWorkingDirectory, profile.cpuCoreLimit, gamePi, launchErr)) {
            outStatusMessage = launchErr;
            return false;
        }
    } else if (profile.trainerLaunchesGame) {
        // Mode A: Trainer itself launches the game executable.
        if (!proc_detail::StartConfiguredProcess(trn.path, trn.switchArgs, trn.workingDirectory, 0, trnPi, launchErr)) {
            outStatusMessage = launchErr;
            return false;
        }
    } else if (profile.launchGameFirst) {
        // Mode B: Launch Game FIRST -> optional `WaitForInputIdle` + Delay -> Launch Trainer.
        if (!proc_detail::StartConfiguredProcess(profile.gamePath, profile.gameSwitch, profile.gameWorkingDirectory, profile.cpuCoreLimit, gamePi, launchErr)) {
            outStatusMessage = launchErr;
            return false;
        }
        if (profile.waitForGameReady && gamePi.hProcess) {
            ::WaitForInputIdle(gamePi.hProcess, 5000);
        }
        if (delayMs > 0) ::Sleep(static_cast<DWORD>(delayMs));
        if (!proc_detail::StartConfiguredProcess(trn.path, trn.switchArgs, trn.workingDirectory, 0, trnPi, launchErr)) {
            if (gamePi.hThread)  ::CloseHandle(gamePi.hThread);
            if (gamePi.hProcess) ::CloseHandle(gamePi.hProcess);
            outStatusMessage = launchErr;
            return false;
        }
    } else {
        // Mode C (Default): Launch Trainer FIRST -> optional Delay -> Launch Game.
        if (!proc_detail::StartConfiguredProcess(trn.path, trn.switchArgs, trn.workingDirectory, 0, trnPi, launchErr)) {
            outStatusMessage = launchErr;
            return false;
        }
        if (profile.waitForGameReady && trnPi.hProcess) {
            ::WaitForInputIdle(trnPi.hProcess, 3000);
        }
        if (delayMs > 0) ::Sleep(static_cast<DWORD>(delayMs));
        if (!proc_detail::StartConfiguredProcess(profile.gamePath, profile.gameSwitch, profile.gameWorkingDirectory, profile.cpuCoreLimit, gamePi, launchErr)) {
            if (trnPi.hThread)  ::CloseHandle(trnPi.hThread);
            if (trnPi.hProcess) ::CloseHandle(trnPi.hProcess);
            outStatusMessage = launchErr;
            return false;
        }
    }

    if (gamePi.hThread) ::CloseHandle(gamePi.hThread);
    if (trnPi.hThread)  ::CloseHandle(trnPi.hThread);

    // 5. Record Launch Count & UTC timestamp immediately.
    profile.launchCount += 1;
    profile.lastPlayedUtc = rsw::rssc::domain_engines::FormatUnixTimestamp(
        rsw::rssc::domain_engines::UnixSecondsNow(), false, "ISO8601");
    if (!profile.filePath.empty()) {
        std::string saveErr;
        (void)SaveStfxFile(profile, profile.filePath, saveErr);
    }

    // 6. Monitor session duration & auto-close companion trainer when the game exits!
    const HANDLE primaryWatch = gamePi.hProcess ? gamePi.hProcess : trnPi.hProcess;
    if (primaryWatch) {
        const std::filesystem::path savedPath = profile.filePath;
        const bool shouldCloseTrn = withTrainer && profile.autoCloseTrainerOnGameExit && (gamePi.hProcess != nullptr) && (trnPi.hProcess != nullptr);
        const DWORD trnPid = trnPi.dwProcessId;
        const HANDLE hTrn  = trnPi.hProcess;

        auto monitorFn = [primaryWatch, hTrn, trnPid, shouldCloseTrn, savedPath]() {
            const auto startSec = rsw::rssc::domain_engines::UnixSecondsNow();
            ::WaitForSingleObject(primaryWatch, INFINITE);
            const auto elapsedMin = static_cast<int>(std::max<std::int64_t>(1, (rsw::rssc::domain_engines::UnixSecondsNow() - startSec + 30) / 60));

            if (shouldCloseTrn && hTrn) {
                proc_detail::GracefullyCloseTrainerProcess(hTrn, trnPid);
            }
            if (hTrn && hTrn != primaryWatch) ::CloseHandle(hTrn);
            ::CloseHandle(primaryWatch);

            if (!savedPath.empty()) {
                StoreFileProfile reloaded{};
                std::string err;
                if (LoadStfxFile(savedPath, reloaded, err)) {
                    reloaded.totalPlayMinutes += elapsedMin;
                    (void)SaveStfxFile(reloaded, savedPath, err);
                }
            }
        };

        if (blockUntilGameExits) {
            monitorFn();
        } else {
            std::thread(monitorFn).detach();
        }
    }

    outStatusMessage = withTrainer
        ? (L"Started " + profile.DisplayTitleWide() + L" with companion trainer.")
        : (L"Started " + profile.DisplayTitleWide() + L" (unassisted clean session).");
    return true;
}

// ================================================================================
// SECTION 6: 1-Click Desktop Shortcut (`.lnk`), Offline `F1` Help & PNG Captures
// ================================================================================

/// Creates a 1-click Desktop `.lnk` shortcut that runs `StoreTrainer.exe /l "<profile>.stfx"`
/// using the game's own icon!
inline bool CreateDesktopGameShortcut(const StoreFileProfile& profile, std::wstring& outShortcutPath, std::wstring& outErr) {
    if (profile.filePath.empty()) {
        outErr = L"Please save this game profile first so the Desktop shortcut knows which StoreFile to launch.";
        return false;
    }

    PWSTR rawDesktop = nullptr;
    if (FAILED(::SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &rawDesktop)) || !rawDesktop) {
        outErr = L"Could not locate your Desktop folder.";
        return false;
    }
    const std::filesystem::path desktopDir(rawDesktop);
    ::CoTaskMemFree(rawDesktop);

    const std::filesystem::path lnkPath = desktopDir / (SanitizeFileStemWide(profile.DisplayTitleWide()) + L".lnk");

    wchar_t selfExe[MAX_PATH + 1]{};
    ::GetModuleFileNameW(nullptr, selfExe, MAX_PATH);
    const std::wstring args = L"/l \"" + profile.filePath.wstring() + L"\"";

    IShellLinkW* psl = nullptr;
    HRESULT hr = ::CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&psl));
    if (FAILED(hr) || !psl) {
        outErr = L"Could not initialize the Windows Shortcut service.";
        return false;
    }

    psl->SetPath(selfExe);
    psl->SetArguments(args.c_str());
    psl->SetDescription((L"Launch " + profile.DisplayTitleWide() + L" via RaggieSoft StoreTrainer").c_str());

    const std::wstring gameWide = rsw::rssc::plat::Utf8ToWide(profile.gamePath);
    if (!gameWide.empty() && std::filesystem::exists(gameWide)) {
        psl->SetIconLocation(gameWide.c_str(), 0);
    } else {
        psl->SetIconLocation(selfExe, 0);
    }

    IPersistFile* ppf = nullptr;
    hr = psl->QueryInterface(IID_PPV_ARGS(&ppf));
    if (SUCCEEDED(hr) && ppf) {
        hr = ppf->Save(lnkPath.wstring().c_str(), TRUE);
        ppf->Release();
    }
    psl->Release();

    if (FAILED(hr)) {
        outErr = L"Could not save shortcut onto the Desktop.";
        return false;
    }
    outShortcutPath = lnkPath.wstring();
    return true;
}

/// Opens our bundled offline `RaggieSoftHelp.exe` viewer to a specific `F1` Context ID
/// (falling back cleanly to `https://storetrainer.raggiesoft.com` during standalone dev runs).
inline void OpenStoreTrainerHelpTopic(HWND ownerHwnd, unsigned int contextId = IDH_MAIN_LIBRARY) {
    wchar_t selfBuf[MAX_PATH + 1]{};
    ::GetModuleFileNameW(nullptr, selfBuf, MAX_PATH);
    const std::filesystem::path exeDir = std::filesystem::path(selfBuf).parent_path();

    // Check bundled `HelpViewer\RaggieSoftHelp.exe` (installed layout) and dev build layout.
    const std::filesystem::path candidates[] = {
        exeDir / L"HelpViewer" / L"RaggieSoftHelp.exe",
        exeDir / L"StoreTrainerHelp.exe",
        exeDir.parent_path().parent_path() / L"help" / L"out" / L"StoreTrainerHelp.exe"
    };

    wchar_t hexBuf[32]{};
    std::swprintf(hexBuf, 32, L"0x%04X", contextId);

    for (const auto& viewer : candidates) {
        std::error_code ec;
        if (std::filesystem::is_regular_file(viewer, ec)) {
            std::wstring params;
            if (viewer.filename() == L"StoreTrainerHelp.exe") {
                params = std::wstring(L"--context-id ") + hexBuf;
            } else {
                const auto localModule = exeDir / L"HelpModules" / kHelpModuleId / L"module.rshm.json";
                if (std::filesystem::is_regular_file(localModule, ec)) {
                    params = L"\"" + localModule.wstring() + L"\" --context-id " + hexBuf;
                } else {
                    params = std::wstring(L"--module ") + kHelpModuleId + L" --context-id " + hexBuf;
                }
            }
            ::ShellExecuteW(ownerHwnd, L"open", viewer.wstring().c_str(), params.c_str(), exeDir.wstring().c_str(), SW_SHOWNORMAL);
            return;
        }
    }

    ::ShellExecuteW(ownerHwnd, L"open", kPortalUrl, nullptr, nullptr, SW_SHOWNORMAL);
}

/// Captures any live `HWND` (full window chrome + client area via `PrintWindow(PW_RENDERFULLCONTENT)`)
/// and encodes it directly to a crisp 32-bit PNG using inbox `WindowsCodecs.lib` (`WIC`)!
inline bool CaptureWindowToPngFile(HWND hwnd, const std::filesystem::path& outPngPath) {
    if (!::IsWindow(hwnd)) return false;
    ::ShowWindow(hwnd, SW_SHOWNORMAL);
    ::RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN | RDW_FRAME);
    ::UpdateWindow(hwnd);

    RECT wr{};
    if (!::GetWindowRect(hwnd, &wr)) return false;
    const int w = wr.right - wr.left;
    const int h = wr.bottom - wr.top;
    if (w <= 16 || h <= 16) return false;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = w;
    bmi.bmiHeader.biHeight      = -h; // Top-down DIB
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC screenDc = ::GetDC(nullptr);
    HDC memDc    = ::CreateCompatibleDC(screenDc);
    void* bits   = nullptr;
    HBITMAP hBmp = ::CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!hBmp || !bits) {
        if (hBmp) ::DeleteObject(hBmp);
        ::DeleteDC(memDc);
        ::ReleaseDC(nullptr, screenDc);
        return false;
    }

    HGDIOBJ oldBmp = ::SelectObject(memDc, hBmp);
    // `PW_RENDERFULLCONTENT` (`0x00000002`) captures modern DWM window frames + child controls cleanly!
    if (!::PrintWindow(hwnd, memDc, 0x00000002u)) {
        ::PrintWindow(hwnd, memDc, 0);
    }
    ::GdiFlush();

    // Force opaque alpha (`0xFF`) on every pixel because Win32 GDI child controls leave the alpha byte `0x00`.
    auto* px = static_cast<std::uint8_t*>(bits);
    const std::size_t totalPx = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    for (std::size_t i = 0; i < totalPx; ++i) {
        px[i * 4 + 3] = 0xFFu;
    }

    std::error_code ec;
    if (!outPngPath.parent_path().empty()) {
        std::filesystem::create_directories(outPngPath.parent_path(), ec);
    }

    bool encodedOk = false;
    IWICImagingFactory* factory = nullptr;
    if (SUCCEEDED(::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) && factory) {
        IWICStream* stream = nullptr;
        if (SUCCEEDED(factory->CreateStream(&stream)) && stream) {
            if (SUCCEEDED(stream->InitializeFromFilename(outPngPath.wstring().c_str(), GENERIC_WRITE))) {
                IWICBitmapEncoder* encoder = nullptr;
                if (SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) && encoder) {
                    if (SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache))) {
                        IWICBitmapFrameEncode* frame = nullptr;
                        if (SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && frame) {
                            if (SUCCEEDED(frame->Initialize(nullptr)) &&
                                SUCCEEDED(frame->SetSize(static_cast<UINT>(w), static_cast<UINT>(h)))) {
                                WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
                                if (SUCCEEDED(frame->SetPixelFormat(&fmt)) &&
                                    SUCCEEDED(frame->WritePixels(
                                        static_cast<UINT>(h),
                                        static_cast<UINT>(w * 4),
                                        static_cast<UINT>(totalPx * 4),
                                        static_cast<BYTE*>(bits))) &&
                                    SUCCEEDED(frame->Commit()) &&
                                    SUCCEEDED(encoder->Commit())) {
                                    encodedOk = true;
                                }
                            }
                            frame->Release();
                        }
                    }
                    encoder->Release();
                }
            }
            stream->Release();
        }
        factory->Release();
    }

    ::SelectObject(memDc, oldBmp);
    ::DeleteObject(hBmp);
    ::DeleteDC(memDc);
    ::ReleaseDC(nullptr, screenDc);
    return encodedOk;
}

} // namespace storetrainer
