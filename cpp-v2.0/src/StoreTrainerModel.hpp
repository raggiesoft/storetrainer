// ================================================================================
// FILE: src/StoreTrainerModel.hpp
// PROJECT: RaggieSoft StoreTrainer 2.0 (Zero-Dependency Static /MT Win32 C++20)
// WEBSITE: https://storetrainer.raggiesoft.com
// LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)
//
// PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
//   What does `StoreTrainerModel.hpp` do?
//     This header defines all of the data structures and file converters that power
//     RaggieSoft StoreTrainer 2.0—with zero external libraries required:
//
//       1. Modern `.stfx` Game Profiles (`StoreFileProfile`, `TrainerEntry`, `HotkeyItem`):
//          - Just like `.doc` evolved into `.docx`, StoreTrainer 2.0 saves game
//            profiles as clean, human-readable JSON files (`Documents\StoreFiles\*.stfx`).
//          - Each `.stfx` file stores the game path, launch arguments, CPU core limit,
//            multiple companion trainers (plus companion `.nfo` readme files and
//            `.rssc` StoreScript save-patcher scripts!), save-game backup settings,
//            hotkey cheat rows, personal notes, and playtime statistics.
//
//       2. Non-Destructive Classic `.stf` Importer (`ImportClassicStfFile`):
//          - Reads classic INI-style `My Documents\My StoreFiles\*.stf` files created
//            by StoreTrainer 1.0 (Michael's pre-AI Visual Basic 6 reconstruction of
//            his lost 1998 original) and StoreTrainer 1.1, converting every setting
//            into a modern `.stfx` profile while leaving the original `.stf` file
//            100% untouched on disk!
//
//       3. Classic IBM PC Code Page 437 (`CP437`) `.NFO` Decoder & Shortcut Finder:
//          - Classic PC game trainers from the late 1990s and 2000s shipped with
//            `.nfo` and `file_id.diz` text files drawn with MS-DOS box-drawing art
//            (bytes `128..255`). Opening those files in modern Notepad scrambles the
//            boxes into accented letters. Our built-in `DecodeCp437ToWide()` lookup
//            table translates every byte `0x00..0xFF` into its authentic Unicode
//            block/line glyph (`░▒▓█╔═╗║╚╝`), and `ExtractHotkeysFromNfoText()`
//            automatically spots lines like `Numpad 1 - Unlimited Credits` so you
//            can import a trainer's shortcut keys in one click!
// ================================================================================

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>

#define RSW_RSSC_DLL_TARGET 1
#include <raggiescript/RaggieScriptSdk.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace storetrainer {

// ================================================================================
// SECTION 1: Data Models (`TrainerEntry`, `HotkeyItem`, `StoreFileProfile`)
// ================================================================================

/// Represents one companion trainer or save-patcher attached to a game profile.
/// Why allow a list of trainers instead of just one?
///   Many classic PC games have separate trainers for different patch versions
///   (e.g., "+5 Campaign Trainer" vs. "+12 Expansion Trainer") PLUS an optional
///   `.rssc` StoreScript save-game booster!
struct TrainerEntry {
    std::string id               = "trn-primary";
    std::string label            = "Primary Trainer";
    std::string path;
    std::string switchArgs;
    std::string workingDirectory;
    std::string nfoPath;
    std::string storeScriptPath;
    std::string targetSavePath;
    bool        verifyBeforeLaunch = false;
    std::string sha256Fingerprint;

    /// Builds a friendly summary label for the Trainer Slot drop-down box.
    [[nodiscard]] std::wstring ComboDisplayLabel() const {
        const std::wstring wLabel = rsw::rssc::plat::Utf8ToWide(label.empty() ? "Trainer" : label);
        if (path.empty() && storeScriptPath.empty()) {
            return wLabel + L" (no trainer selected)";
        }
        if (!path.empty()) {
            const std::filesystem::path p(rsw::rssc::plat::Utf8ToWide(path));
            return wLabel + L" — " + p.filename().wstring();
        }
        const std::filesystem::path sp(rsw::rssc::plat::Utf8ToWide(storeScriptPath));
        return wLabel + L" — [Save Script] " + sp.filename().wstring();
    }
};

/// Represents one shortcut key row shown in the editor and floating Cheat Card.
struct HotkeyItem {
    std::string keys;
    std::string effect;
};

/// Represents a complete StoreTrainer 2.0 `.stfx` game profile on disk.
struct StoreFileProfile {
    // Runtime-only disk path (`Documents\StoreFiles\<Game>.stfx`); never written inside
    // the JSON body itself so renaming a `.stfx` file in Explorer never leaves stale paths!
    std::filesystem::path filePath;

    std::string schemaVersion             = "2.0";
    std::string displayName;
    std::string category                  = "General";
    bool        isFavorite                = false;

    // Launch order modes (mutually exclusive when either `trainerLaunchesGame` or `launchGameFirst` is true;
    // when both are false, StoreTrainer starts the trainer first and then starts the game).
    bool        trainerLaunchesGame       = false;
    bool        launchGameFirst           = false;
    bool        waitForGameReady          = true;
    int         launchDelaySeconds        = 0;
    bool        autoCloseTrainerOnGameExit = true;

    // Classic PC multi-core stability limiter (`0` = All Cores, `1` = Single Core, `2` = Dual Core).
    int         cpuCoreLimit              = 0;

    // Primary game executable settings.
    std::string gamePath;
    std::string gameSwitch;
    std::string gameWorkingDirectory;

    // Companion trainers & active selection.
    std::string               activeTrainerId = "trn-primary";
    std::vector<TrainerEntry> trainers        = {TrainerEntry{}};

    // Pre-launch Save-Game Backup ("Trainer Insurance").
    std::string saveFolderPath;
    bool        backupSavesBeforeLaunch   = false;
    int         maxSaveBackups            = 5;

    // Shortcut cheat sheet & personal notes.
    std::vector<HotkeyItem> hotkeys;
    std::string             notes;

    // Automatic session & playtime history.
    std::string lastPlayedUtc;
    int         totalPlayMinutes          = 0;
    int         launchCount               = 0;

    /// Guarantees at least one `TrainerEntry` exists and returns the active slot.
    TrainerEntry& GetOrCreateActiveTrainer() {
        if (trainers.empty()) {
            TrainerEntry first;
            first.id = "trn-1";
            trainers.push_back(first);
            activeTrainerId = first.id;
            return trainers[0];
        }
        for (auto& t : trainers) {
            if (rsw::rssc::plat::EqualsIgnoreCase(t.id, activeTrainerId)) {
                return t;
            }
        }
        activeTrainerId = trainers[0].id;
        return trainers[0];
    }

    [[nodiscard]] const TrainerEntry& ActiveTrainerConst() const {
        for (const auto& t : trainers) {
            if (rsw::rssc::plat::EqualsIgnoreCase(t.id, activeTrainerId)) {
                return t;
            }
        }
        static const TrainerEntry kEmpty{};
        return trainers.empty() ? kEmpty : trainers[0];
    }

    /// Human-friendly title shown in the left-hand Game Library list.
    [[nodiscard]] std::wstring DisplayTitleWide() const {
        if (!displayName.empty()) {
            return rsw::rssc::plat::Utf8ToWide(displayName);
        }
        if (!filePath.empty()) {
            return filePath.stem().wstring();
        }
        return L"Untitled Game Profile";
    }

    /// Formats `totalPlayMinutes` into warm, everyday language (`"2 hr 15 min"`).
    [[nodiscard]] std::wstring PlaytimeSummaryWide() const {
        if (launchCount <= 0 && totalPlayMinutes <= 0) {
            return L"Ready to play (not launched yet)";
        }
        std::wostringstream oss;
        oss << L"Played ";
        if (totalPlayMinutes <= 0) {
            oss << L"under 1 min";
        } else if (totalPlayMinutes < 60) {
            oss << totalPlayMinutes << L" min";
        } else {
            const int hrs  = totalPlayMinutes / 60;
            const int mins = totalPlayMinutes % 60;
            oss << hrs << L" hr";
            if (mins > 0) oss << L" " << mins << L" min";
        }
        oss << L" across " << launchCount << (launchCount == 1 ? L" session" : L" sessions");
        if (!lastPlayedUtc.empty() && lastPlayedUtc.size() >= 10) {
            oss << L" • Last played " << rsw::rssc::plat::Utf8ToWide(lastPlayedUtc.substr(0, 10));
        }
        return oss.str();
    }
};

// ================================================================================
// SECTION 2: Zero-Dependency `.stfx` JSON Reader & Pretty-Printed Writer
// ================================================================================
// TEACHING NOTE — Why reuse `rsw::rssc::vm_json`?
//   Because `RaggieScriptSdk.hpp` already includes a battle-tested recursive-descent
//   JSON parser (`vm_json::Reader`) and escaped writer, we can parse and emit
//   100% standards-compliant `.stfx` JSON with zero external JSON libraries!

namespace model_detail {

inline std::string EscapeJsonStr(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char hex[8]{};
                    std::snprintf(hex, sizeof(hex), "\\u%04x", static_cast<unsigned int>(c));
                    out += hex;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    return out;
}

inline std::string MapGetStr(const rsw::rssc::Value& mapVal, const char* key, const char* fallback = "") {
    if (mapVal.kind != rsw::rssc::ValKind::Map || !mapVal.mapVal) return fallback;
    auto it = mapVal.mapVal->find(key);
    if (it == mapVal.mapVal->end() || it->second.kind == rsw::rssc::ValKind::Null) return fallback;
    return it->second.AsString();
}

inline bool MapGetBool(const rsw::rssc::Value& mapVal, const char* key, bool fallback = false) {
    if (mapVal.kind != rsw::rssc::ValKind::Map || !mapVal.mapVal) return fallback;
    auto it = mapVal.mapVal->find(key);
    if (it == mapVal.mapVal->end() || it->second.kind == rsw::rssc::ValKind::Null) return fallback;
    return it->second.AsBool();
}

inline int MapGetInt(const rsw::rssc::Value& mapVal, const char* key, int fallback = 0) {
    if (mapVal.kind != rsw::rssc::ValKind::Map || !mapVal.mapVal) return fallback;
    auto it = mapVal.mapVal->find(key);
    if (it == mapVal.mapVal->end() || it->second.kind == rsw::rssc::ValKind::Null) return fallback;
    return static_cast<int>(it->second.AsInt());
}

inline std::string MakeShortId(int seq) {
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "trn-%lld-%d",
                  static_cast<long long>(rsw::rssc::domain_engines::UnixMillisNow() & 0xFFFFFF),
                  seq);
    return buf;
}

} // namespace model_detail

/// Serializes a `StoreFileProfile` into clean, 2-space indented `.stfx` UTF-8 JSON.
inline std::string SerializeStfxJson(const StoreFileProfile& p) {
    using model_detail::EscapeJsonStr;
    std::ostringstream o;
    o << "{\n";
    o << "  \"schemaVersion\": \"" << EscapeJsonStr(p.schemaVersion.empty() ? "2.0" : p.schemaVersion) << "\",\n";
    o << "  \"displayName\": \"" << EscapeJsonStr(p.displayName) << "\",\n";
    o << "  \"category\": \"" << EscapeJsonStr(p.category.empty() ? "General" : p.category) << "\",\n";
    o << "  \"isFavorite\": " << (p.isFavorite ? "true" : "false") << ",\n";
    o << "  \"trainerLaunchesGame\": " << (p.trainerLaunchesGame ? "true" : "false") << ",\n";
    o << "  \"launchGameFirst\": " << (p.launchGameFirst ? "true" : "false") << ",\n";
    o << "  \"waitForGameReady\": " << (p.waitForGameReady ? "true" : "false") << ",\n";
    o << "  \"launchDelaySeconds\": " << std::clamp(p.launchDelaySeconds, 0, 30) << ",\n";
    o << "  \"autoCloseTrainerOnGameExit\": " << (p.autoCloseTrainerOnGameExit ? "true" : "false") << ",\n";
    o << "  \"cpuCoreLimit\": " << std::clamp(p.cpuCoreLimit, 0, 2) << ",\n";
    o << "  \"gamePath\": \"" << EscapeJsonStr(p.gamePath) << "\",\n";
    o << "  \"gameSwitch\": \"" << EscapeJsonStr(p.gameSwitch) << "\",\n";
    o << "  \"gameWorkingDirectory\": \"" << EscapeJsonStr(p.gameWorkingDirectory) << "\",\n";
    o << "  \"activeTrainerId\": \"" << EscapeJsonStr(p.activeTrainerId) << "\",\n";

    o << "  \"trainers\": [\n";
    for (std::size_t i = 0; i < p.trainers.size(); ++i) {
        const auto& t = p.trainers[i];
        o << "    {\n";
        o << "      \"id\": \"" << EscapeJsonStr(t.id.empty() ? "trn-primary" : t.id) << "\",\n";
        o << "      \"label\": \"" << EscapeJsonStr(t.label.empty() ? "Primary Trainer" : t.label) << "\",\n";
        o << "      \"path\": \"" << EscapeJsonStr(t.path) << "\",\n";
        o << "      \"switchArgs\": \"" << EscapeJsonStr(t.switchArgs) << "\",\n";
        o << "      \"workingDirectory\": \"" << EscapeJsonStr(t.workingDirectory) << "\",\n";
        o << "      \"nfoPath\": \"" << EscapeJsonStr(t.nfoPath) << "\",\n";
        o << "      \"storeScriptPath\": \"" << EscapeJsonStr(t.storeScriptPath) << "\",\n";
        o << "      \"targetSavePath\": \"" << EscapeJsonStr(t.targetSavePath) << "\",\n";
        o << "      \"verifyBeforeLaunch\": " << (t.verifyBeforeLaunch ? "true" : "false") << ",\n";
        o << "      \"sha256Fingerprint\": \"" << EscapeJsonStr(t.sha256Fingerprint) << "\"\n";
        o << "    }" << (i + 1 < p.trainers.size() ? "," : "") << "\n";
    }
    o << "  ],\n";

    o << "  \"saveFolderPath\": \"" << EscapeJsonStr(p.saveFolderPath) << "\",\n";
    o << "  \"backupSavesBeforeLaunch\": " << (p.backupSavesBeforeLaunch ? "true" : "false") << ",\n";
    o << "  \"maxSaveBackups\": " << std::clamp(p.maxSaveBackups, 1, 50) << ",\n";

    o << "  \"hotkeys\": [\n";
    for (std::size_t i = 0; i < p.hotkeys.size(); ++i) {
        const auto& h = p.hotkeys[i];
        o << "    { \"keys\": \"" << EscapeJsonStr(h.keys)
          << "\", \"effect\": \"" << EscapeJsonStr(h.effect) << "\" }"
          << (i + 1 < p.hotkeys.size() ? "," : "") << "\n";
    }
    o << "  ],\n";

    o << "  \"notes\": \"" << EscapeJsonStr(p.notes) << "\",\n";
    if (p.lastPlayedUtc.empty()) {
        o << "  \"lastPlayedUtc\": null,\n";
    } else {
        o << "  \"lastPlayedUtc\": \"" << EscapeJsonStr(p.lastPlayedUtc) << "\",\n";
    }
    o << "  \"totalPlayMinutes\": " << std::max(0, p.totalPlayMinutes) << ",\n";
    o << "  \"launchCount\": " << std::max(0, p.launchCount) << "\n";
    o << "}\n";
    return o.str();
}

/// Parses a UTF-8 `.stfx` JSON string into `outProfile`.
inline bool ParseStfxJson(std::string_view jsonText, StoreFileProfile& outProfile, std::string& outErr) {
    using namespace model_detail;
    const std::string copy(jsonText);
    rsw::rssc::vm_json::Reader jr{copy, 0};
    const rsw::rssc::Value root = jr.ParseVal();
    if (root.kind != rsw::rssc::ValKind::Map || !root.mapVal) {
        outErr = "Invalid .stfx profile format (expected a JSON object).";
        return false;
    }

    StoreFileProfile p{};
    p.schemaVersion              = MapGetStr(root, "schemaVersion", "2.0");
    p.displayName                = MapGetStr(root, "displayName", "");
    p.category                   = MapGetStr(root, "category", "General");
    p.isFavorite                 = MapGetBool(root, "isFavorite", false);
    p.trainerLaunchesGame        = MapGetBool(root, "trainerLaunchesGame", false);
    p.launchGameFirst            = MapGetBool(root, "launchGameFirst", false);
    p.waitForGameReady           = MapGetBool(root, "waitForGameReady", true);
    p.launchDelaySeconds         = std::clamp(MapGetInt(root, "launchDelaySeconds", 0), 0, 30);
    p.autoCloseTrainerOnGameExit = MapGetBool(root, "autoCloseTrainerOnGameExit", true);
    p.cpuCoreLimit               = std::clamp(MapGetInt(root, "cpuCoreLimit", 0), 0, 2);

    // Enforce mutually exclusive launch flags if a hand-edited JSON set both true.
    if (p.trainerLaunchesGame && p.launchGameFirst) {
        p.launchGameFirst = false;
    }

    p.gamePath                   = MapGetStr(root, "gamePath", "");
    p.gameSwitch                 = MapGetStr(root, "gameSwitch", "");
    p.gameWorkingDirectory       = MapGetStr(root, "gameWorkingDirectory", "");
    p.activeTrainerId            = MapGetStr(root, "activeTrainerId", "");

    p.trainers.clear();
    auto trIt = root.mapVal->find("trainers");
    if (trIt != root.mapVal->end() && trIt->second.kind == rsw::rssc::ValKind::Array && trIt->second.arrVal) {
        int idx = 1;
        for (const auto& item : *trIt->second.arrVal) {
            if (item.kind != rsw::rssc::ValKind::Map) continue;
            TrainerEntry te{};
            te.id                 = MapGetStr(item, "id", MakeShortId(idx++).c_str());
            te.label              = MapGetStr(item, "label", "Primary Trainer");
            te.path               = MapGetStr(item, "path", "");
            te.switchArgs         = MapGetStr(item, "switchArgs", "");
            te.workingDirectory   = MapGetStr(item, "workingDirectory", "");
            te.nfoPath            = MapGetStr(item, "nfoPath", "");
            te.storeScriptPath    = MapGetStr(item, "storeScriptPath", "");
            te.targetSavePath     = MapGetStr(item, "targetSavePath", "");
            te.verifyBeforeLaunch = MapGetBool(item, "verifyBeforeLaunch", false);
            te.sha256Fingerprint  = MapGetStr(item, "sha256Fingerprint", "");
            p.trainers.push_back(std::move(te));
        }
    }
    if (p.trainers.empty()) {
        p.trainers.push_back(TrainerEntry{});
    }
    (void)p.GetOrCreateActiveTrainer();

    p.saveFolderPath             = MapGetStr(root, "saveFolderPath", "");
    p.backupSavesBeforeLaunch    = MapGetBool(root, "backupSavesBeforeLaunch", false);
    p.maxSaveBackups             = std::clamp(MapGetInt(root, "maxSaveBackups", 5), 1, 50);

    p.hotkeys.clear();
    auto hkIt = root.mapVal->find("hotkeys");
    if (hkIt != root.mapVal->end() && hkIt->second.kind == rsw::rssc::ValKind::Array && hkIt->second.arrVal) {
        for (const auto& item : *hkIt->second.arrVal) {
            if (item.kind != rsw::rssc::ValKind::Map) continue;
            HotkeyItem hk{};
            hk.keys   = MapGetStr(item, "keys", "");
            hk.effect = MapGetStr(item, "effect", "");
            if (!hk.keys.empty() || !hk.effect.empty()) {
                p.hotkeys.push_back(std::move(hk));
            }
        }
    }

    p.notes                      = MapGetStr(root, "notes", "");
    p.lastPlayedUtc              = MapGetStr(root, "lastPlayedUtc", "");
    p.totalPlayMinutes           = std::max(0, MapGetInt(root, "totalPlayMinutes", 0));
    p.launchCount                = std::max(0, MapGetInt(root, "launchCount", 0));

    outProfile = std::move(p);
    return true;
}

inline bool LoadStfxFile(const std::filesystem::path& stfxPath, StoreFileProfile& outProfile, std::string& outErr) {
    std::string raw;
    if (!rsw::rssc::plat::ReadUtf8File(stfxPath, raw)) {
        outErr = "Could not read profile file: " + rsw::rssc::plat::WideToUtf8(stfxPath.wstring());
        return false;
    }
    // Strip UTF-8 BOM if present so hand-saved Notepad files parse cleanly.
    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);
    }
    if (!ParseStfxJson(raw, outProfile, outErr)) {
        return false;
    }
    outProfile.filePath = stfxPath;
    if (outProfile.displayName.empty()) {
        outProfile.displayName = rsw::rssc::plat::WideToUtf8(stfxPath.stem().wstring());
    }
    return true;
}

inline bool SaveStfxFile(StoreFileProfile& profile, const std::filesystem::path& destPath, std::string& outErr) {
    std::error_code ec;
    if (!destPath.parent_path().empty()) {
        std::filesystem::create_directories(destPath.parent_path(), ec);
    }
    const std::string json = SerializeStfxJson(profile);
    if (!rsw::rssc::plat::WriteUtf8File(destPath, json)) {
        outErr = "Could not save profile to: " + rsw::rssc::plat::WideToUtf8(destPath.wstring());
        return false;
    }
    profile.filePath = destPath;
    return true;
}

// ================================================================================
// SECTION 3: Non-Destructive Classic `.stf` (`v1.0` & `v1.1` INI) Importer
// ================================================================================
// TEACHING NOTE — How Classic Visual Basic 6.0 `.stf` Files Worked (`1998 -> 2020`):
//   In StoreTrainer 1.0 and 1.1 (`SFile.bas`), each `.stf` file is a Windows INI
//   configuration file containing `[StoreTrainer]`, `[Game]`, and `[Trainer]`
//   sections:
//     [StoreTrainer]
//     STF.Version=1.0
//     TrainerLaunchesGame=0   (or True/1/-1 in VB6)
//     LaunchGameFirst=1
//     LaunchDelay=3           (added in v1.1; safely ignored by v1.0!)
//     [Game]
//     Path=C:\Games\Game.exe
//     Switch=-windowed
//     [Trainer]
//     Path=C:\Games\Trainer.exe
//     Switch=
//
//   Rather than calling Win32 `GetPrivateProfileStringW` (which has legacy ANSI
//   quirks), we parse the INI lines directly in pure C++20—preserving 100%
//   read-only safety so the original `.stf` file is NEVER modified or locked!

inline bool ParseClassicStfText(
    std::string_view iniText,
    std::string_view fallbackDisplayName,
    StoreFileProfile& outProfile,
    std::string& outErr)
{
    std::istringstream iss{std::string(iniText)};
    std::string line;
    std::string currentSection;
    bool sawAnySectionOrKey = false;

    StoreFileProfile p{};
    p.displayName = std::string(fallbackDisplayName);
    p.category    = "Imported Classic Library";
    TrainerEntry trn{};
    trn.id    = "trn-classic-1";
    trn.label = "Classic Companion Trainer";

    auto parseVbBool = [](std::string_view v) -> bool {
        const std::string s = rsw::rssc::plat::TrimAscii(v);
        return s == "1" || s == "-1" ||
               rsw::rssc::plat::EqualsIgnoreCase(s, "true") ||
               rsw::rssc::plat::EqualsIgnoreCase(s, "yes");
    };

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string trimmed = rsw::rssc::plat::TrimAscii(line);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#') continue;

        if (trimmed.front() == '[' && trimmed.back() == ']') {
            currentSection = rsw::rssc::plat::AsciiLower(trimmed.substr(1, trimmed.size() - 2));
            sawAnySectionOrKey = true;
            continue;
        }

        const auto eq = trimmed.find('=');
        if (eq == std::string::npos) continue;
        sawAnySectionOrKey = true;

        const std::string key = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::TrimAscii(std::string_view(trimmed).substr(0, eq)));
        std::string val       = rsw::rssc::plat::TrimAscii(std::string_view(trimmed).substr(eq + 1));
        if (val.size() >= 2 && val.front() == '"' && val.back() == '"') {
            val = val.substr(1, val.size() - 2);
        }

        if (currentSection == "storetrainer" || currentSection == "general" || currentSection.empty()) {
            if (key == "trainerlaunchesgame" || key == "trnlaunchesgame") {
                p.trainerLaunchesGame = parseVbBool(val);
            } else if (key == "launchgamefirst" || key == "gamefirst") {
                p.launchGameFirst = parseVbBool(val);
            } else if (key == "launchdelay" || key == "delay") {
                p.launchDelaySeconds = std::clamp(static_cast<int>(std::strtol(val.c_str(), nullptr, 10)), 0, 30);
            } else if (key == "title" || key == "name" || key == "gamename") {
                if (!val.empty()) p.displayName = val;
            }
        } else if (currentSection == "game") {
            if (key == "launchgamefirst" || key == "gamefirst") {
                p.launchGameFirst = parseVbBool(val);
            } else if (key == "path" || key == "file" || key == "exe") {
                p.gamePath = val;
            } else if (key == "switch" || key == "switches" || key == "args") {
                p.gameSwitch = val;
            } else if (key == "workdir" || key == "workingdirectory") {
                p.gameWorkingDirectory = val;
            }
        } else if (currentSection == "trainer") {
            if (key == "trainerlaunchesgame" || key == "trnlaunchesgame") {
                p.trainerLaunchesGame = parseVbBool(val);
            } else if (key == "path" || key == "file" || key == "exe") {
                trn.path = val;
            } else if (key == "switch" || key == "switches" || key == "args") {
                trn.switchArgs = val;
            } else if (key == "workdir" || key == "workingdirectory") {
                trn.workingDirectory = val;
            }
        }
    }

    if (!sawAnySectionOrKey) {
        outErr = "Classic .stf file did not contain valid [StoreTrainer], [Game], or [Trainer] settings.";
        return false;
    }

    if (p.trainerLaunchesGame && p.launchGameFirst) {
        p.launchGameFirst = false;
    }

    // Auto-fill parent folders as working directories just like StoreTrainer 1.1's `SFile.bas` fix!
    if (!p.gamePath.empty() && p.gameWorkingDirectory.empty()) {
        const std::filesystem::path gp(rsw::rssc::plat::Utf8ToWide(p.gamePath));
        if (gp.has_parent_path()) p.gameWorkingDirectory = rsw::rssc::plat::WideToUtf8(gp.parent_path().wstring());
    }
    if (!trn.path.empty() && trn.workingDirectory.empty()) {
        const std::filesystem::path tp(rsw::rssc::plat::Utf8ToWide(trn.path));
        if (tp.has_parent_path()) trn.workingDirectory = rsw::rssc::plat::WideToUtf8(tp.parent_path().wstring());
    }

    p.activeTrainerId = trn.id;
    p.trainers        = {std::move(trn)};
    p.notes           = "Upgraded from Classic StoreFile (.stf). Your original .stf file remains untouched.";
    outProfile        = std::move(p);
    return true;
}

/// Reads a classic `.stf` file (ANSI Windows-1252 or UTF-8) WITHOUT modifying a single byte of it!
inline bool ImportClassicStfFile(
    const std::filesystem::path& stfPath,
    StoreFileProfile& outProfile,
    std::string& outErr)
{
    std::ifstream in(stfPath, std::ios::binary);
    if (!in) {
        outErr = "Could not open classic .stf file: " + rsw::rssc::plat::WideToUtf8(stfPath.wstring());
        return false;
    }
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    // Classic VB6 wrote Windows-1252 ANSI bytes; convert safely if non-UTF8 high bytes exist.
    std::string utf8Text;
    int wlen = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    if (wlen > 0) {
        utf8Text = bytes;
    } else {
        wlen = ::MultiByteToWideChar(1252, 0, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
        std::wstring wide(static_cast<std::size_t>(std::max(0, wlen)), L'\0');
        if (wlen > 0) {
            ::MultiByteToWideChar(1252, 0, bytes.data(), static_cast<int>(bytes.size()), wide.data(), wlen);
        }
        utf8Text = rsw::rssc::plat::WideToUtf8(wide);
    }

    const std::string fallbackName = rsw::rssc::plat::WideToUtf8(stfPath.stem().wstring());
    return ParseClassicStfText(utf8Text, fallbackName, outProfile, outErr);
}

// ================================================================================
// SECTION 4: Classic IBM PC Code Page 437 (`CP437`) `.NFO` Decoder & Key Parser
// ================================================================================
// TEACHING NOTE — Why Do Classic `.NFO` Files Look Broken in Modern Text Editors?
//   Original IBM PC / MS-DOS text screens used **Code Page 437**, where byte values
//   `128..255` (`0x80..0xFF`) held double-line box corners (`╔═╗║╚╝`), shaded blocks
//   (`░▒▓█`), and mathematical symbols. Below is the exact 128-entry hardware ROM
//   character table mapping `0x80..0xFF` to Unicode UTF-16 so `.nfo` and `file_id.diz`
//   readme files look crisp and authentic on modern displays!

inline std::wstring DecodeCp437ToWide(const std::vector<std::uint8_t>& rawBytes) {
    // If the file begins with a UTF-8 BOM (`EF BB BF`), decode directly as UTF-8.
    if (rawBytes.size() >= 3 && rawBytes[0] == 0xEF && rawBytes[1] == 0xBB && rawBytes[2] == 0xBF) {
        const std::string s(reinterpret_cast<const char*>(rawBytes.data() + 3), rawBytes.size() - 3);
        return rsw::rssc::plat::Utf8ToWide(s);
    }

    static constexpr wchar_t kCp437High[128] = {
        0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
        0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
        0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
        0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192,
        0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
        0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
        0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
        0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
        0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F,
        0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
        0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B,
        0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
        0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4,
        0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229,
        0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248,
        0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0
    };

    std::wstring out;
    out.reserve(rawBytes.size() + 64);
    for (std::size_t i = 0; i < rawBytes.size(); ++i) {
        const std::uint8_t b = rawBytes[i];
        if (b == '\r') {
            out += L"\r\n";
            if (i + 1 < rawBytes.size() && rawBytes[i + 1] == '\n') {
                ++i; // Normalize `\r\n` cleanly for Win32 multiline `EDIT` controls!
            }
        } else if (b == '\n') {
            out += L"\r\n";
        } else if (b == '\t') {
            out += L"    ";
        } else if (b >= 0x20 && b < 0x7F) {
            out.push_back(static_cast<wchar_t>(b));
        } else if (b >= 0x80) {
            out.push_back(kCp437High[b - 0x80]);
        }
    }
    return out;
}

inline bool LoadCp437FileToWide(const std::filesystem::path& nfoPath, std::wstring& outText, std::string& outErr) {
    std::ifstream in(nfoPath, std::ios::binary);
    if (!in) {
        outErr = "Could not open info file: " + rsw::rssc::plat::WideToUtf8(nfoPath.wstring());
        return false;
    }
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    outText = DecodeCp437ToWide(bytes);
    return true;
}

/// Scans decoded `.NFO` or `README` text for trainer shortcut rows such as:
///   `[Numpad 1]  -  Unlimited Credits`
///   `F1          :  Toggle Shield`
///   `Ctrl+F5     -> Instant Research`
inline std::vector<HotkeyItem> ExtractHotkeysFromNfoText(std::wstring_view wideText) {
    std::vector<HotkeyItem> found;
    const std::string utf8 = rsw::rssc::plat::WideToUtf8(wideText);
    std::istringstream iss(utf8);
    std::string rawLine;

    auto looksLikeKeyLead = [](const std::string& s) -> bool {
        const std::string low = rsw::rssc::plat::AsciiLower(s);
        if (low.rfind("numpad", 0) == 0 || low.rfind("num ", 0) == 0 ||
            low.rfind("ctrl", 0) == 0 || low.rfind("alt", 0) == 0 ||
            low.rfind("shift", 0) == 0 || low.rfind("insert", 0) == 0 ||
            low.rfind("home", 0) == 0 || low.rfind("end", 0) == 0 ||
            low.rfind("pgup", 0) == 0 || low.rfind("pgdn", 0) == 0 ||
            low.rfind("page ", 0) == 0 || low.rfind("backspace", 0) == 0) {
            return true;
        }
        // Function keys `F1` .. `F12`
        if (low.size() >= 2 && low.size() <= 3 && low[0] == 'f' && std::isdigit(static_cast<unsigned char>(low[1]))) {
            return true;
        }
        return false;
    };

    while (std::getline(iss, rawLine)) {
        // Strip leading/trailing ASCII & CP437 box borders (`║`, `│`, `*`, whitespace)
        std::string cleaned;
        for (std::size_t i = 0; i < rawLine.size();) {
            const unsigned char c = static_cast<unsigned char>(rawLine[i]);
            // UTF-8 3-byte box-drawing range (`E2 94 ..` / `E2 95 ..` / `E2 96 ..`)
            if (c == 0xE2 && i + 2 < rawLine.size()) {
                const unsigned char b1 = static_cast<unsigned char>(rawLine[i + 1]);
                if (b1 >= 0x94 && b1 <= 0x96) {
                    cleaned.push_back(' ');
                    i += 3;
                    continue;
                }
            }
            cleaned.push_back(static_cast<char>(c));
            ++i;
        }

        std::string line = rsw::rssc::plat::TrimAscii(cleaned);
        if (line.size() < 5) continue;

        // Strip optional `[Numpad 1]` brackets around key label
        if (line.front() == '[') {
            const auto closeBr = line.find(']');
            if (closeBr != std::string::npos && closeBr > 1 && closeBr < 24) {
                const std::string keyPart = rsw::rssc::plat::TrimAscii(std::string_view(line).substr(1, closeBr - 1));
                std::string rest          = rsw::rssc::plat::TrimAscii(std::string_view(line).substr(closeBr + 1));
                while (!rest.empty() && (rest.front() == '-' || rest.front() == ':' || rest.front() == '=' || rest.front() == '>' || rest.front() == '.' || rest.front() == ' ')) {
                    rest.erase(rest.begin());
                }
                if (looksLikeKeyLead(keyPart) && !rest.empty() && rest.size() <= 96) {
                    found.push_back({keyPart, rest});
                }
                continue;
            }
        }

        // Split on ` - `, ` : `, ` = `, ` -> `, or 2+ spaces
        std::size_t sepPos = std::string::npos;
        std::size_t sepLen = 0;
        for (const char* tok : {" -> ", " - ", " : ", " = ", ": ", "\t"}) {
            const std::size_t p = line.find(tok);
            if (p != std::string::npos && p > 0 && p < 24 && (sepPos == std::string::npos || p < sepPos)) {
                sepPos = p;
                sepLen = std::strlen(tok);
            }
        }
        if (sepPos == std::string::npos) {
            const std::size_t twoSpaces = line.find("  ");
            if (twoSpaces != std::string::npos && twoSpaces > 1 && twoSpaces < 22) {
                sepPos = twoSpaces;
                sepLen = 2;
            }
        }
        if (sepPos != std::string::npos) {
            const std::string keyPart = rsw::rssc::plat::TrimAscii(std::string_view(line).substr(0, sepPos));
            std::string effectPart    = rsw::rssc::plat::TrimAscii(std::string_view(line).substr(sepPos + sepLen));
            while (!effectPart.empty() && (effectPart.front() == '.' || effectPart.front() == '-')) {
                effectPart = rsw::rssc::plat::TrimAscii(std::string_view(effectPart).substr(1));
            }
            if (looksLikeKeyLead(keyPart) && !effectPart.empty() && effectPart.size() <= 96) {
                found.push_back({keyPart, effectPart});
            }
        }
    }
    return found;
}

} // namespace storetrainer
