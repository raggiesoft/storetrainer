// ================================================================================
// FILE: src/StoreTrainerIds.hpp
// PROJECT: RaggieSoft StoreTrainer 2.0 (Zero-Dependency Static /MT Win32 C++20)
// WEBSITE: https://storetrainer.raggiesoft.com
// LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)
//
// PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
//   What is this file?
//     Every button, text box, list, menu item, icon, and keyboard shortcut inside
//     a native Windows desktop program has a unique whole-number ID (such as `101`
//     for the main application icon or `2001` for `File -> New Game Profile`).
//
//     Centralizing all of those numbers and shared display strings in one header
//     guarantees that:
//       1. Our Resource Script (`StoreTrainer.rc`), Main Window (`StoreTrainerMain.cpp`),
//          and Popup Dialogs (`StoreTrainerDialogs.hpp`) agree 100% on every ID.
//       2. Pressing `F1` anywhere in StoreTrainer routes to the exact matching
//          topic in our offline Help Manual (`IDH_*` context IDs `0x1001`..`0x1006`).
//       3. Every piece of visible copy stays warm, clear, and free of technical
//          jargon—including our mandatory Fictitious Persons & Entities Disclaimer!
// ================================================================================

#pragma once

namespace storetrainer {

// --------------------------------------------------------------------------------
// 1. Application Version, Mutex & Folder Constants
// --------------------------------------------------------------------------------
inline constexpr const wchar_t* kAppTitle          = L"RaggieSoft StoreTrainer";
inline constexpr const wchar_t* kAppVersionText    = L"2.0.0";
inline constexpr const wchar_t* kAppMutexName      = L"RaggieSoft_StoreTrainer_Mutex";
inline constexpr const wchar_t* kPortalUrl         = L"https://storetrainer.raggiesoft.com";
inline constexpr const wchar_t* kGitHubUrl         = L"https://github.com/raggiesoft/storetrainer";
inline constexpr const wchar_t* kHelpModuleId      = L"raggiesoft.storetrainer";

// Mandatory Fictitious Persons & Entities Disclaimer shown in About & Help views.
inline constexpr const wchar_t* kFictitiousDisclaimer =
    L"Fictitious Persons & Entities Disclaimer: While RaggieSoft StoreTrainer is a "
    L"real-world PC game organizer authored by Michael P. Ragsdale, all narrative "
    L"characters, bands, biographies, universities (including Commonwealth Polytechnic "
    L"Institute / CPI, Virginia Dominion University / VDU, The Forgers, and The Crucible), "
    L"corporations (including OmniCorp, Apex Records, Prairie Coachworks, and Sainte-Claire), "
    L"transit agencies (Blue Ridge Transit and CVTA), sample fictional game titles, and any "
    L"entity with LLC, Trust, or Holdings in its name across the RaggieSoft network are "
    L"works of fiction. Any resemblance to actual persons (living or dead), businesses, "
    L"institutions, or events is purely coincidental.";

// --------------------------------------------------------------------------------
// 2. Resource & Accelerator Table IDs (Shared with `StoreTrainer.rc`)
// --------------------------------------------------------------------------------
#define IDI_STORETRAINER_APP       101
#define IDR_STORETRAINER_ACCEL     102

// --------------------------------------------------------------------------------
// 3. Offline `F1` Help Context IDs (Matched 1:1 in `help/storetrainer-help.rshp`)
// --------------------------------------------------------------------------------
inline constexpr unsigned int IDH_MAIN_LIBRARY     = 0x1001;
inline constexpr unsigned int IDH_COMPACT_1998     = 0x1002;
inline constexpr unsigned int IDH_UPGRADE_WIZARD   = 0x1003;
inline constexpr unsigned int IDH_STORESCRIPT      = 0x1004;
inline constexpr unsigned int IDH_SAVE_BACKUPS     = 0x1005;
inline constexpr unsigned int IDH_NFO_CHEATCARD    = 0x1006;

// --------------------------------------------------------------------------------
// 4. Top Menu Bar & Keyboard Command IDs (`WM_COMMAND`)
// --------------------------------------------------------------------------------
enum CommandId : int {
    // File Menu
    IDM_FILE_NEW_PROFILE        = 2001,
    IDM_FILE_OPEN_PROFILE       = 2002,
    IDM_FILE_SAVE_PROFILE       = 2003,
    IDM_FILE_DUPLICATE_PROFILE  = 2004,
    IDM_FILE_DELETE_PROFILE     = 2005,
    IDM_FILE_UPGRADE_CLASSIC    = 2006,
    IDM_FILE_IMPORT_ZIP         = 2007,
    IDM_FILE_OPEN_FOLDER        = 2008,
    IDM_FILE_DESKTOP_SHORTCUT   = 2009,
    IDM_FILE_EXIT               = 2010,

    // Play & Tools Menu
    IDM_PLAY_WITH_TRAINER       = 2101,
    IDM_PLAY_CLEAN              = 2102,
    IDM_TOOLS_CHEAT_CARD        = 2103,
    IDM_TOOLS_NFO_VIEWER        = 2104,
    IDM_TOOLS_STORESCRIPT       = 2105,
    IDM_TOOLS_SAVE_BACKUPS      = 2106,
    IDM_TOOLS_TRUST_SNAPSHOT    = 2107,

    // View Menu (Includes Nostalgia Classic 1998 Single-Window Compact Mode!)
    IDM_VIEW_MODERN_LIBRARY     = 2201,
    IDM_VIEW_COMPACT_1998       = 2202,
    IDM_VIEW_TOGGLE_COMPACT     = 2203,
    IDM_VIEW_THEME_SYSTEM       = 2204,
    IDM_VIEW_THEME_LIGHT        = 2205,
    IDM_VIEW_THEME_DARK         = 2206,
    IDM_VIEW_FAVORITES_ONLY     = 2207,

    // Help Menu
    IDM_HELP_USER_GUIDE         = 2301,
    IDM_HELP_ORIGIN_1998        = 2302,
    IDM_HELP_WEBSITE            = 2303,
    IDM_HELP_CHECK_UPDATES      = 2304,
    IDM_HELP_ABOUT              = 2305,

    // Interactive Child Control IDs inside Main Window
    IDC_SEARCH_BOX              = 3001,
    IDC_FAV_FILTER_CHK          = 3002,
    IDC_PROFILE_LIST            = 3003,
    IDC_BTN_NEW_GAME            = 3004,
    IDC_BTN_UPGRADE_STF         = 3005,
    IDC_BTN_EXTRACT_ZIP         = 3006,
    IDC_BTN_COMPACT_MODE        = 3007,

    // Editor Panel Controls
    IDC_EDIT_DISPLAY_NAME       = 3101,
    IDC_EDIT_CATEGORY           = 3102,
    IDC_CHK_FAVORITE            = 3103,
    IDC_BTN_PLAY_WITH_TRAINER   = 3104,
    IDC_BTN_PLAY_UNASSISTED     = 3105,
    IDC_BTN_SAVE_CHANGES        = 3106,

    IDC_EDIT_GAME_PATH          = 3110,
    IDC_BTN_BROWSE_GAME         = 3111,
    IDC_EDIT_GAME_ARGS          = 3112,
    IDC_COMBO_CPU_LIMIT         = 3113,

    IDC_COMBO_TRAINER_SLOT      = 3120,
    IDC_BTN_ADD_TRAINER         = 3121,
    IDC_BTN_REMOVE_TRAINER      = 3122,
    IDC_EDIT_TRAINER_LABEL      = 3123,
    IDC_EDIT_TRAINER_PATH       = 3124,
    IDC_BTN_BROWSE_TRAINER      = 3125,
    IDC_EDIT_TRAINER_ARGS       = 3126,
    IDC_EDIT_NFO_PATH           = 3127,
    IDC_BTN_OPEN_NFO            = 3128,
    IDC_EDIT_SCRIPT_PATH        = 3129,
    IDC_BTN_OPEN_STORESCRIPT    = 3130,

    // Launch Sequence & Save Insurance Controls
    IDC_RADIO_LAUNCH_TOGETHER   = 3140,
    IDC_RADIO_TRAINER_STARTS    = 3141,
    IDC_RADIO_GAME_FIRST        = 3142,
    IDC_EDIT_DELAY_SEC          = 3143,
    IDC_CHK_WAIT_READY          = 3144,
    IDC_CHK_AUTO_CLOSE_TRN      = 3145,
    IDC_CHK_VERIFY_SNAPSHOT     = 3146,

    IDC_EDIT_SAVE_FOLDER        = 3150,
    IDC_BTN_BROWSE_SAVE_DIR     = 3151,
    IDC_CHK_AUTO_BACKUP_SAVES   = 3152,
    IDC_BTN_MANAGE_BACKUPS      = 3153,

    // Shortcut Keys & Personal Notes Controls
    IDC_HOTKEY_LIST             = 3160,
    IDC_EDIT_HK_KEYS            = 3161,
    IDC_EDIT_HK_EFFECT          = 3162,
    IDC_BTN_ADD_HOTKEY          = 3163,
    IDC_BTN_DEL_HOTKEY          = 3164,
    IDC_BTN_FLOAT_CHEAT_CARD    = 3165,
    IDC_EDIT_NOTES              = 3166
};

} // namespace storetrainer
