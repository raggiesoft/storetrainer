// ================================================================================
// FILE: src/StoreTrainerMain.cpp
// PROJECT: RaggieSoft StoreTrainer 2.0 (Zero-Dependency Static /MT Win32 C++20)
// WEBSITE: https://storetrainer.raggiesoft.com
// LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)
//
// PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
//   What is `StoreTrainerMain.cpp`?
//     This is the main entry point (`wWinMain`) and interactive desktop window
//     controller for **RaggieSoft StoreTrainer 2.0**—rebuilt from the ground up
//     in pure, zero-dependency Windows C++20 so it launches in milliseconds with
//     zero external framework downloads!
//
//   Why does StoreTrainer offer BOTH a Modern Library View AND a "Classic 1998
//   Compact Mode" (`Ctrl+M`)?
//     All the way back in 1998, StoreTrainer was the very first program Michael P.
//     Ragsdale ever started writing in Visual Basic 6.0. Although that 1998 source
//     code was lost long ago (and reconstructed from memory in our untouched
//     pre-AI Version 1.0 archive), pressing `Ctrl+M` lets you switch anytime
//     between:
//       - **Full Two-Column Library View**: Searchable game shelf with real game
//         icons, multiple trainers per game, StoreScript save-game boosters,
//         save-game backup insurance, .NFO ASCII art reader, and floating hotkey
//         cheat cards; AND
//       - **Classic 1998 Single-Window Compact Mode**: A nostalgic, focused
//         single-panel layout inspired directly by the 1998 original!
//
//   Supported Command-Line Switches:
//     - `/l "<file>.stfx"` (or `.stf`): Immediately launches the game + trainer
//       and exits once the session starts (used by Desktop game shortcuts!).
//     - `/e "<file>.stfx"` (or `.stf`): Opens StoreTrainer directly to that game.
//     - `--elevated-copy "<src>" "<dst>"`: Copies unpacked trainer files into a
//       protected game folder when you approve Windows administrator permission.
//     - `--headless-smoke [--test-sandbox=<dir>]`: Automated CI self-verification.
//     - `--export-screenshots <outDir>`: Renders real PNG screenshots of every
//       StoreTrainer 2.0 view for `storetrainer.raggiesoft.com`!
// ================================================================================

#include "StoreTrainerDialogs.hpp"

#include <shellapi.h>

namespace storetrainer {

// ================================================================================
// SECTION 1: Main Application Controller (`StoreTrainerAppWindow`)
// ================================================================================

class StoreTrainerAppWindow {
public:
    explicit StoreTrainerAppWindow(StoreTrainerLibraryPaths paths)
        : paths_(std::move(paths)) {}

    bool CreateAndShow(int nCmdShow, bool headlessMode = false) {
        EnsureClassRegistered();
        palette_.Rebuild(themeChoice_);

        const int initW = DpiScale(nullptr, 1180);
        const int initH = DpiScale(nullptr, 780);

        hwnd_ = ::CreateWindowExW(
            WS_EX_ACCEPTFILES,
            kMainClassName,
            L"RaggieSoft StoreTrainer 2.0 — PC Game & Companion Trainer Organizer",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            initW,
            initH,
            nullptr,
            BuildMenuBar(),
            ::GetModuleHandleW(nullptr),
            this);
        if (!hwnd_) return false;

        ApplyWindowDarkChrome(hwnd_, palette_);
        ReloadLibraryFromDisk();

        if (!headlessMode) {
            ::ShowWindow(hwnd_, nCmdShow);
            ::UpdateWindow(hwnd_);
        }
        return true;
    }

    [[nodiscard]] HWND Handle() const noexcept { return hwnd_; }

    /// Opens or imports a `.stfx` or `.stf` file passed on the command line (`/e`).
    void OpenOrImportFile(const std::filesystem::path& file) {
        const std::string ext = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::WideToUtf8(file.extension().wstring()));
        if (ext == ".stf") {
            StoreFileProfile imported{};
            std::string err;
            if (ImportClassicStfFile(file, imported, err)) {
                const auto dest = paths_.storeFilesDir / (SanitizeFileStemWide(imported.DisplayTitleWide()) + L".stfx");
                if (SaveStfxFile(imported, dest, err)) {
                    ReloadLibraryFromDisk(dest);
                    SetStatus(L"Imported classic .stf profile cleanly (original .stf file left untouched).");
                }
            }
            return;
        }
        if (ext == ".stfx") {
            ReloadLibraryFromDisk(file);
        }
    }

    /// Generates all official StoreTrainer 2.0 PNG screenshots into `outDir` using
    /// copyright-safe RaggieSoft showcase profiles!
    bool ExportAllScreenshots(const std::filesystem::path& outDir) {
        SeedShowcaseProfilesForScreenshots();
        ReloadLibraryFromDisk();

        auto pumpMessages = []() {
            MSG msg{};
            while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                ::TranslateMessage(&msg);
                ::DispatchMessageW(&msg);
            }
        };

        ::ShowWindow(hwnd_, SW_SHOWNORMAL);
        ::SetWindowPos(hwnd_, HWND_TOP, 60, 40, DpiScale(hwnd_, 1140), DpiScale(hwnd_, 760), SWP_SHOWWINDOW);
        pumpMessages();

        // 1. Modern Two-Column Library View — Dark Theme
        SetThemeChoice(AppThemeChoice::ForceDark);
        SetCompactMode(false);
        pumpMessages();
        const auto p1 = outDir / L"storetrainer-v2-library-dark.png";
        if (!CaptureWindowToPngFile(hwnd_, p1)) return false;

        // 2. Modern Two-Column Library View — Daylight Silver & Teal Theme
        SetThemeChoice(AppThemeChoice::ForceLight);
        pumpMessages();
        const auto p2 = outDir / L"storetrainer-v2-library-light.png";
        if (!CaptureWindowToPngFile(hwnd_, p2)) return false;

        // 3. Nostalgia Classic 1998 Single-Window Compact Mode (Light Classic Feel!)
        SetCompactMode(true);
        pumpMessages();
        const auto p3 = outDir / L"storetrainer-v2-compact-1998.png";
        if (!CaptureWindowToPngFile(hwnd_, p3)) return false;

        // Restore Full Library Dark Theme for companion tool window captures
        SetCompactMode(false);
        SetThemeChoice(AppThemeChoice::ForceDark);
        pumpMessages();

        // 4. Built-In StoreScript Save-Game Patcher Window (with live `[PASS]` test run!)
        const auto p4 = outDir / L"storetrainer-v2-storescript.png";
        ShowStoreScriptDialog(hwnd_, current_, palette_, &p4);

        // 5. Classic CP437 `.NFO` ASCII Art Viewer & Shortcut Importer
        const auto p5 = outDir / L"storetrainer-v2-nfo-viewer.png";
        ShowNfoViewerDialog(hwnd_, current_, palette_, &p5);

        // 6. Floating Always-On-Top Hotkey Cheat Card
        cheatCard_.ShowOrUpdate(hwnd_, current_, palette_);
        pumpMessages();
        const auto p6 = outDir / L"storetrainer-v2-cheat-card.png";
        if (cheatCard_.Handle()) {
            CaptureWindowToPngFile(cheatCard_.Handle(), p6);
        }
        cheatCard_.CloseIfOpen();
        return true;
    }

private:
    static constexpr const wchar_t* kMainClassName = L"RaggieSoftStoreTrainerMainWnd20";

    StoreTrainerLibraryPaths      paths_;
    UiPalette                     palette_{};
    AppThemeChoice                themeChoice_       = AppThemeChoice::FollowSystem;
    bool                          compactMode1998_   = false;
    bool                          favoritesOnly_     = false;
    bool                          suppressSync_      = false;

    std::vector<StoreFileProfile> allProfiles_;
    std::vector<std::size_t>      filteredIndices_;
    StoreFileProfile              current_{};
    HIMAGELIST                    gameImageList_     = nullptr;
    CheatCardWindow               cheatCard_{};

    // Window & Font Handles
    HWND  hwnd_              = nullptr;
    HFONT fontBanner_        = nullptr;
    HFONT fontSection_       = nullptr;
    HFONT fontUi_            = nullptr;
    HFONT fontBoldBtn_       = nullptr;

    // Header & Sidebar Controls
    HWND lblBannerTitle_     = nullptr;
    HWND lblBannerSub_       = nullptr;
    HWND btnToggleCompact_   = nullptr;

    HWND grpLibrary_         = nullptr;
    HWND lblSearch_          = nullptr;
    HWND editSearch_         = nullptr;
    HWND chkFavFilter_       = nullptr;
    HWND listProfiles_       = nullptr;
    HWND btnNewProfile_      = nullptr;
    HWND btnUpgradeClassic_  = nullptr;
    HWND btnUnpackZip_       = nullptr;

    // Editor Controls
    HWND grpProfileHeader_   = nullptr;
    HWND lblTitle_           = nullptr;
    HWND editTitle_          = nullptr;
    HWND lblCategory_        = nullptr;
    HWND editCategory_       = nullptr;
    HWND chkFavorite_        = nullptr;
    HWND lblPlaytime_        = nullptr;
    HWND btnPlayTrainer_     = nullptr;
    HWND btnPlayClean_       = nullptr;
    HWND btnSaveProfile_     = nullptr;

    HWND grpGame_            = nullptr;
    HWND lblGamePath_        = nullptr;
    HWND editGamePath_       = nullptr;
    HWND btnBrowseGame_      = nullptr;
    HWND lblGameArgs_        = nullptr;
    HWND editGameArgs_       = nullptr;
    HWND lblCpuLimit_        = nullptr;
    HWND comboCpuLimit_      = nullptr;

    HWND grpTrainer_         = nullptr;
    HWND lblTrainerSlot_     = nullptr;
    HWND comboTrainerSlot_   = nullptr;
    HWND btnAddTrainer_      = nullptr;
    HWND btnDelTrainer_      = nullptr;
    HWND lblTrainerLabel_    = nullptr;
    HWND editTrainerLabel_   = nullptr;
    HWND lblTrainerPath_     = nullptr;
    HWND editTrainerPath_    = nullptr;
    HWND btnBrowseTrainer_   = nullptr;
    HWND lblTrainerArgs_     = nullptr;
    HWND editTrainerArgs_    = nullptr;
    HWND lblNfoPath_         = nullptr;
    HWND editNfoPath_        = nullptr;
    HWND btnOpenNfo_         = nullptr;
    HWND lblScriptPath_      = nullptr;
    HWND editScriptPath_     = nullptr;
    HWND btnOpenScript_      = nullptr;

    HWND grpLaunchAndSave_   = nullptr;
    HWND radTogether_        = nullptr;
    HWND radTrainerStarts_   = nullptr;
    HWND radGameFirst_       = nullptr;
    HWND lblDelay_           = nullptr;
    HWND editDelay_          = nullptr;
    HWND chkWaitReady_       = nullptr;
    HWND chkAutoCloseTrn_    = nullptr;
    HWND chkVerifySnapshot_  = nullptr;
    HWND lblSaveDir_         = nullptr;
    HWND editSaveDir_        = nullptr;
    HWND btnBrowseSaveDir_   = nullptr;
    HWND chkAutoBackup_      = nullptr;
    HWND btnManageBackups_   = nullptr;

    HWND grpHotkeys_         = nullptr;
    HWND listHotkeys_        = nullptr;
    HWND editHkKey_          = nullptr;
    HWND editHkEffect_       = nullptr;
    HWND btnAddHotkey_       = nullptr;
    HWND btnDelHotkey_       = nullptr;
    HWND btnFloatCheat_      = nullptr;
    HWND lblNotes_           = nullptr;
    HWND editNotes_          = nullptr;

    HWND lblStatusBar_       = nullptr;

    static void EnsureClassRegistered() {
        static bool sRegistered = false;
        if (sRegistered) return;
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.style         = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc   = &StoreTrainerAppWindow::WndProc;
        wc.hInstance     = ::GetModuleHandleW(nullptr);
        wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = ::LoadIconW(wc.hInstance, MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        wc.hIconSm       = wc.hIcon;
        wc.lpszClassName = kMainClassName;
        ::RegisterClassExW(&wc);
        sRegistered = true;
    }

    static HMENU BuildMenuBar() {
        HMENU bar   = ::CreateMenu();
        HMENU mFile = ::CreatePopupMenu();
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_NEW_PROFILE,       L"&New Game Profile\tCtrl+N");
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_OPEN_PROFILE,      L"&Open StoreFile...\tCtrl+O");
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_SAVE_PROFILE,      L"&Save Profile\tCtrl+S");
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_DUPLICATE_PROFILE, L"&Duplicate Profile");
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_DELETE_PROFILE,    L"De&lete Profile");
        ::AppendMenuW(mFile, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_UPGRADE_CLASSIC,   L"&Upgrade Classic 1.0 / 1.1 StoreFiles (.STF)...\tCtrl+U");
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_IMPORT_ZIP,        L"Unpack Trainer &Archive (.ZIP)...");
        ::AppendMenuW(mFile, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_DESKTOP_SHORTCUT,  L"Create &Desktop Game Shortcut");
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_OPEN_FOLDER,       L"Open My &StoreFiles Folder");
        ::AppendMenuW(mFile, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mFile, MF_STRING, IDM_FILE_EXIT,              L"E&xit");

        HMENU mPlay = ::CreatePopupMenu();
        ::AppendMenuW(mPlay, MF_STRING, IDM_PLAY_WITH_TRAINER,      L"&Play with Companion Trainer\tF5");
        ::AppendMenuW(mPlay, MF_STRING, IDM_PLAY_CLEAN,             L"Play &Unassisted (No Trainer)\tShift+F5");
        ::AppendMenuW(mPlay, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mPlay, MF_STRING, IDM_TOOLS_CHEAT_CARD,       L"Pin Floating Shortcut &Cheat Card\tCtrl+K");
        ::AppendMenuW(mPlay, MF_STRING, IDM_TOOLS_NFO_VIEWER,       L"Read Trainer .&NFO / Readme...");
        ::AppendMenuW(mPlay, MF_STRING, IDM_TOOLS_STORESCRIPT,      L"Open &StoreScript Save-Game Patcher...\tCtrl+J");
        ::AppendMenuW(mPlay, MF_STRING, IDM_TOOLS_SAVE_BACKUPS,     L"Manage Save-Game &Backups (Trainer Insurance)...");
        ::AppendMenuW(mPlay, MF_STRING, IDM_TOOLS_TRUST_SNAPSHOT,   L"Save &Trusted Trainer File Snapshot");

        HMENU mView = ::CreatePopupMenu();
        ::AppendMenuW(mView, MF_STRING | MF_CHECKED, IDM_VIEW_MODERN_LIBRARY, L"&Full Two-Column Library View");
        ::AppendMenuW(mView, MF_STRING,              IDM_VIEW_COMPACT_1998,   L"&Classic 1998 Single-Window Compact Mode\tCtrl+M");
        ::AppendMenuW(mView, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mView, MF_STRING,              IDM_VIEW_FAVORITES_ONLY, L"Show &Favorites Only");
        ::AppendMenuW(mView, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mView, MF_STRING | MF_CHECKED, IDM_VIEW_THEME_SYSTEM,   L"Theme: Follow &System Appearance");
        ::AppendMenuW(mView, MF_STRING,              IDM_VIEW_THEME_LIGHT,    L"Theme: &Daylight Silver && Teal");
        ::AppendMenuW(mView, MF_STRING,              IDM_VIEW_THEME_DARK,     L"Theme: &Midnight Teal Dark");

        HMENU mHelp = ::CreatePopupMenu();
        ::AppendMenuW(mHelp, MF_STRING, IDM_HELP_USER_GUIDE,        L"StoreTrainer &User Guide\tF1");
        ::AppendMenuW(mHelp, MF_STRING, IDM_HELP_ORIGIN_1998,       L"The &1998 Origin Story...");
        ::AppendMenuW(mHelp, MF_STRING, IDM_HELP_WEBSITE,           L"Visit &storetrainer.raggiesoft.com");
        ::AppendMenuW(mHelp, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(mHelp, MF_STRING, IDM_HELP_ABOUT,             L"&About RaggieSoft StoreTrainer...");

        // Canonical Windows/CUA Menu Bar Order: File -> View -> [Domain] -> Help
        ::AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(mFile), L"&File");
        ::AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(mView), L"&View");
        ::AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(mPlay), L"&Play && Tools");
        ::AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(mHelp), L"&Help");
        return bar;
    }

    void RebuildFonts() {
        if (fontBanner_)  { ::DeleteObject(fontBanner_);  fontBanner_  = nullptr; }
        if (fontSection_) { ::DeleteObject(fontSection_); fontSection_ = nullptr; }
        if (fontUi_)      { ::DeleteObject(fontUi_);      fontUi_      = nullptr; }
        if (fontBoldBtn_) { ::DeleteObject(fontBoldBtn_); fontBoldBtn_ = nullptr; }

        fontBanner_  = ::CreateFontW(-DpiScale(hwnd_, 17), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        fontSection_ = ::CreateFontW(-DpiScale(hwnd_, 13), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        fontUi_      = ::CreateFontW(-DpiScale(hwnd_, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        fontBoldBtn_ = ::CreateFontW(-DpiScale(hwnd_, 13), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        ::EnumChildWindows(hwnd_, [](HWND child, LPARAM lParam) -> BOOL {
            auto* self = reinterpret_cast<StoreTrainerAppWindow*>(lParam);
            HFONT f = self->fontUi_;
            if (child == self->lblBannerTitle_) {
                f = self->fontBanner_;
            } else if (child == self->btnPlayTrainer_ || child == self->btnPlayClean_) {
                f = self->fontBoldBtn_;
            } else if (child == self->grpLibrary_ || child == self->grpProfileHeader_ ||
                       child == self->grpGame_ || child == self->grpTrainer_ ||
                       child == self->grpLaunchAndSave_ || child == self->grpHotkeys_) {
                f = self->fontSection_;
            }
            ::SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(f), TRUE);
            return TRUE;
        }, reinterpret_cast<LPARAM>(this));
    }

    void CreateAllChildControls() {
        HINSTANCE hi = ::GetModuleHandleW(nullptr);
        auto mkStatic = [&](const wchar_t* t) {
            return ::CreateWindowExW(0, L"STATIC", t, WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS | SS_NOPREFIX, 0, 0, 10, 10, hwnd_, nullptr, hi, nullptr);
        };
        auto mkEdit = [&](int id, DWORD extra = ES_AUTOHSCROLL) {
            return ::CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | extra,
                                     0, 0, 10, 10, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hi, nullptr);
        };
        auto mkBtn = [&](const wchar_t* t, int id, DWORD kind = BS_PUSHBUTTON) {
            return ::CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | kind,
                                     0, 0, 10, 10, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hi, nullptr);
        };
        auto mkGroup = [&](const wchar_t* t) {
            return ::CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | BS_GROUPBOX, 0, 0, 10, 10, hwnd_, nullptr, hi, nullptr);
        };

        // Top Header Banner
        lblBannerTitle_   = mkStatic(L"RaggieSoft StoreTrainer 2.0");
        lblBannerSub_     = mkStatic(L"Born in 1998 • Pair classic & modern PC games with companion trainers, save backups, .NFO art & StoreScript boosters");
        btnToggleCompact_ = mkBtn(L"1998 &Compact Mode (Ctrl+M)", IDC_BTN_COMPACT_MODE);

        // Left Sidebar — Game Library
        grpLibrary_        = mkGroup(L"My Game && Trainer Library");
        lblSearch_         = mkStatic(L"Search:");
        editSearch_        = mkEdit(IDC_SEARCH_BOX);
        chkFavFilter_      = mkBtn(L"★ &Favorites Only", IDC_FAV_FILTER_CHK, BS_AUTOCHECKBOX);
        listProfiles_      = ::CreateWindowExW(
            WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
            0, 0, 10, 10, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PROFILE_LIST)), hi, nullptr);
        ListView_SetExtendedListViewStyle(listProfiles_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
        {
            LVCOLUMNW col{};
            col.mask     = LVCF_TEXT | LVCF_WIDTH;
            col.cx       = 190;
            wchar_t c0[] = L"Game Title";
            col.pszText  = c0;
            ListView_InsertColumn(listProfiles_, 0, &col);
            col.cx       = 105;
            wchar_t c1[] = L"Category";
            col.pszText  = c1;
            ListView_InsertColumn(listProfiles_, 1, &col);
        }
        btnNewProfile_     = mkBtn(L"+ &New Game", IDC_BTN_NEW_GAME);
        btnUpgradeClassic_ = mkBtn(L"&Upgrade .STF", IDC_BTN_UPGRADE_STF);
        btnUnpackZip_      = mkBtn(L"Unpack .&ZIP", IDC_BTN_EXTRACT_ZIP);

        // Right Column — Profile Header & Launch Bar
        grpProfileHeader_  = mkGroup(L"Selected Game Profile && One-Click Launch");
        lblTitle_          = mkStatic(L"Game Title:");
        editTitle_         = mkEdit(IDC_EDIT_DISPLAY_NAME);
        lblCategory_       = mkStatic(L"Category:");
        editCategory_      = mkEdit(IDC_EDIT_CATEGORY);
        chkFavorite_       = mkBtn(L"★ Favorite", IDC_CHK_FAVORITE, BS_AUTOCHECKBOX);
        lblPlaytime_       = mkStatic(L"Ready to play");
        btnPlayTrainer_    = mkBtn(L"▶ &Play with Trainer (F5)", IDC_BTN_PLAY_WITH_TRAINER, BS_DEFPUSHBUTTON);
        btnPlayClean_      = mkBtn(L"▶ Play &Unassisted", IDC_BTN_PLAY_UNASSISTED);
        btnSaveProfile_    = mkBtn(L"&Save Profile", IDC_BTN_SAVE_CHANGES);

        // Game Executable & CPU Limiter Group
        grpGame_           = mkGroup(L"1. PC Game Executable && Classic Compatibility");
        lblGamePath_       = mkStatic(L"Game File (.exe):");
        editGamePath_      = mkEdit(IDC_EDIT_GAME_PATH);
        btnBrowseGame_     = mkBtn(L"Browse &Game...", IDC_BTN_BROWSE_GAME);
        lblGameArgs_       = mkStatic(L"Launch Switches:");
        editGameArgs_      = mkEdit(IDC_EDIT_GAME_ARGS);
        lblCpuLimit_       = mkStatic(L"Classic CPU Limit:");
        comboCpuLimit_     = ::CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                               0, 0, 10, 160, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COMBO_CPU_LIMIT)), hi, nullptr);
        ::SendMessageW(comboCpuLimit_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"All Processor Cores (Modern Default)"));
        ::SendMessageW(comboCpuLimit_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Single Processor Core (1990s Classics)"));
        ::SendMessageW(comboCpuLimit_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Dual Processor Cores (Early 2000s Games)"));
        ::SendMessageW(comboCpuLimit_, CB_SETCURSEL, 0, 0);

        // Companion Trainers & StoreScript Group
        grpTrainer_        = mkGroup(L"2. Companion Trainers, .NFO Art && StoreScript Save Boosters");
        lblTrainerSlot_    = mkStatic(L"Active Trainer:");
        comboTrainerSlot_  = ::CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                               0, 0, 10, 180, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COMBO_TRAINER_SLOT)), hi, nullptr);
        btnAddTrainer_     = mkBtn(L"+ Slot", IDC_BTN_ADD_TRAINER);
        btnDelTrainer_     = mkBtn(L"Remove", IDC_BTN_REMOVE_TRAINER);
        lblTrainerLabel_   = mkStatic(L"Slot Label:");
        editTrainerLabel_  = mkEdit(IDC_EDIT_TRAINER_LABEL);
        lblTrainerPath_    = mkStatic(L"Trainer (.exe):");
        editTrainerPath_   = mkEdit(IDC_EDIT_TRAINER_PATH);
        btnBrowseTrainer_  = mkBtn(L"Browse &Trainer...", IDC_BTN_BROWSE_TRAINER);
        lblTrainerArgs_    = mkStatic(L"Trainer Switches:");
        editTrainerArgs_   = mkEdit(IDC_EDIT_TRAINER_ARGS);
        lblNfoPath_        = mkStatic(L"Info (.NFO/Txt):");
        editNfoPath_       = mkEdit(IDC_EDIT_NFO_PATH);
        btnOpenNfo_        = mkBtn(L"Read .&NFO", IDC_BTN_OPEN_NFO);
        lblScriptPath_     = mkStatic(L"StoreScript:");
        editScriptPath_    = mkEdit(IDC_EDIT_SCRIPT_PATH);
        btnOpenScript_     = mkBtn(L"Save &Patcher...", IDC_BTN_OPEN_STORESCRIPT);

        // Launch Timing & Save-Game Backup Insurance Group
        grpLaunchAndSave_  = mkGroup(L"3. Launch Sequence && Save-Game Backup Insurance");
        radTogether_       = mkBtn(L"Start Trainer, Then Game", IDC_RADIO_LAUNCH_TOGETHER, BS_AUTORADIOBUTTON | WS_GROUP);
        radTrainerStarts_  = mkBtn(L"Trainer Starts Game Directly", IDC_RADIO_TRAINER_STARTS, BS_AUTORADIOBUTTON);
        radGameFirst_      = mkBtn(L"Start Game First, Then Trainer", IDC_RADIO_GAME_FIRST, BS_AUTORADIOBUTTON);
        lblDelay_          = mkStatic(L"Delay (0-30s):");
        editDelay_         = mkEdit(IDC_EDIT_DELAY_SEC, ES_NUMBER);
        chkWaitReady_      = mkBtn(L"Wait for Game Window", IDC_CHK_WAIT_READY, BS_AUTOCHECKBOX | WS_GROUP);
        chkAutoCloseTrn_   = mkBtn(L"Close Trainer on Game Exit", IDC_CHK_AUTO_CLOSE_TRN, BS_AUTOCHECKBOX);
        chkVerifySnapshot_ = mkBtn(L"Verify Trainer File Snapshot", IDC_CHK_VERIFY_SNAPSHOT, BS_AUTOCHECKBOX);
        lblSaveDir_        = mkStatic(L"Save Folder:");
        editSaveDir_       = mkEdit(IDC_EDIT_SAVE_FOLDER);
        btnBrowseSaveDir_  = mkBtn(L"Folder...", IDC_BTN_BROWSE_SAVE_DIR);
        chkAutoBackup_     = mkBtn(L"Back Up Saves Before Play", IDC_CHK_AUTO_BACKUP_SAVES, BS_AUTOCHECKBOX);
        btnManageBackups_  = mkBtn(L"&Backups...", IDC_BTN_MANAGE_BACKUPS);

        // Shortcut Cheat Sheet & Personal Notes Group
        grpHotkeys_        = mkGroup(L"4. Shortcut Cheat Sheet && Personal Notes");
        listHotkeys_       = ::CreateWindowExW(
            WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_NOSORTHEADER,
            0, 0, 10, 10, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_HOTKEY_LIST)), hi, nullptr);
        ListView_SetExtendedListViewStyle(listHotkeys_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
        {
            LVCOLUMNW col{};
            col.mask     = LVCF_TEXT | LVCF_WIDTH;
            col.cx       = 110;
            wchar_t c0[] = L"Key";
            col.pszText  = c0;
            ListView_InsertColumn(listHotkeys_, 0, &col);
            col.cx       = 220;
            wchar_t c1[] = L"Trainer Effect";
            col.pszText  = c1;
            ListView_InsertColumn(listHotkeys_, 1, &col);
        }
        editHkKey_         = mkEdit(IDC_EDIT_HK_KEYS);
        editHkEffect_      = mkEdit(IDC_EDIT_HK_EFFECT);
        btnAddHotkey_      = mkBtn(L"+ Key", IDC_BTN_ADD_HOTKEY);
        btnDelHotkey_      = mkBtn(L"Del", IDC_BTN_DEL_HOTKEY);
        btnFloatCheat_     = mkBtn(L"Pin &Cheat Card", IDC_BTN_FLOAT_CHEAT_CARD);
        lblNotes_          = mkStatic(L"Notes:");
        editNotes_         = mkEdit(IDC_EDIT_NOTES, ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL);

        // Bottom Status Bar
        lblStatusBar_      = mkStatic(L"Ready — Select a game profile on the left, drop a .ZIP / .STF file onto this window, or press F1 for the User Guide.");

        RebuildFonts();
    }

    /// Dynamically positions every control for EITHER:
    ///   - `compactMode1998_ == true`: Nostalgia Classic 1998 Single-Window Compact Mode!
    ///   - `compactMode1998_ == false`: Modern Two-Column Library & Multi-Trainer Workspace!
    void LayoutControls() {
        if (!hwnd_) return;
        RECT rc{};
        ::GetClientRect(hwnd_, &rc);
        const int cw = std::max(360L, rc.right);
        const int ch = std::max(300L, rc.bottom);
        auto px = [&](int v) { return DpiScale(hwnd_, v); };

        const int bannerH = px(54);
        const int statusH = px(26);
        const int pad     = px(12);

        // Top Banner
        ::MoveWindow(lblBannerTitle_, pad, px(7), cw - px(240), px(22), TRUE);
        ::MoveWindow(lblBannerSub_,   pad, px(30), cw - px(240), px(18), TRUE);
        ::MoveWindow(btnToggleCompact_, cw - pad - px(215), px(12), px(215), px(30), TRUE);
        ::SetWindowTextW(btnToggleCompact_,
                         compactMode1998_ ? L"&Full Library View (Ctrl+M)" : L"1998 &Compact Mode (Ctrl+M)");

        // Bottom Status Bar
        ::MoveWindow(lblStatusBar_, pad, ch - statusH + px(4), cw - pad * 2, px(20), TRUE);

        // Helper to show/hide controls that are omitted in Classic 1998 Compact Mode
        auto setVis = [](HWND h, bool vis) {
            if (h) ::ShowWindow(h, vis ? SW_SHOW : SW_HIDE);
        };

        const bool full = !compactMode1998_;
        for (HWND h : {grpLibrary_, lblSearch_, editSearch_, chkFavFilter_, listProfiles_,
                       btnNewProfile_, btnUpgradeClassic_, btnUnpackZip_,
                       lblCategory_, editCategory_, chkFavorite_, lblPlaytime_,
                       lblCpuLimit_, comboCpuLimit_,
                       lblTrainerSlot_, comboTrainerSlot_, btnAddTrainer_, btnDelTrainer_,
                       lblTrainerLabel_, editTrainerLabel_,
                       lblNfoPath_, editNfoPath_, btnOpenNfo_,
                       lblScriptPath_, editScriptPath_, btnOpenScript_,
                       chkWaitReady_, chkAutoCloseTrn_, chkVerifySnapshot_,
                       lblSaveDir_, editSaveDir_, btnBrowseSaveDir_, chkAutoBackup_, btnManageBackups_,
                       grpHotkeys_, listHotkeys_, editHkKey_, editHkEffect_,
                       btnAddHotkey_, btnDelHotkey_, btnFloatCheat_, lblNotes_, editNotes_}) {
            setVis(h, full);
        }

        if (compactMode1998_) {
            // ====================================================================
            // NOSTALGIA CLASSIC 1998 SINGLE-WINDOW COMPACT LAYOUT
            // ====================================================================
            const int x  = pad;
            const int w  = cw - pad * 2;
            int y        = bannerH + px(8);
            const int in = px(12);

            ::SetWindowTextW(grpProfileHeader_, L"Classic 1998 StoreFile Quick Launcher");
            ::MoveWindow(grpProfileHeader_, x, y, w, px(84), TRUE);
            ::MoveWindow(lblTitle_,       x + in,          y + px(22), px(90),  px(20), TRUE);
            ::MoveWindow(editTitle_,      x + in + px(92), y + px(19), w - in * 2 - px(92), px(24), TRUE);
            const int btnW3 = (w - in * 2 - px(16)) / 3;
            ::MoveWindow(btnPlayTrainer_, x + in,                     y + px(49), btnW3, px(28), TRUE);
            ::MoveWindow(btnPlayClean_,   x + in + btnW3 + px(8),     y + px(49), btnW3, px(28), TRUE);
            ::MoveWindow(btnSaveProfile_, x + in + (btnW3 + px(8))*2, y + px(49), btnW3, px(28), TRUE);
            y += px(92);

            ::MoveWindow(grpGame_, x, y, w, px(84), TRUE);
            ::MoveWindow(lblGamePath_,   x + in,          y + px(22), px(108), px(20), TRUE);
            ::MoveWindow(editGamePath_,  x + in + px(110),y + px(19), w - in * 2 - px(236), px(24), TRUE);
            ::MoveWindow(btnBrowseGame_, x + w - in - px(120), y + px(19), px(120), px(24), TRUE);
            ::MoveWindow(lblGameArgs_,   x + in,          y + px(52), px(108), px(20), TRUE);
            ::MoveWindow(editGameArgs_,  x + in + px(110),y + px(49), w - in * 2 - px(110), px(24), TRUE);
            y += px(92);

            ::MoveWindow(grpTrainer_, x, y, w, px(84), TRUE);
            ::MoveWindow(lblTrainerPath_,   x + in,          y + px(22), px(108), px(20), TRUE);
            ::MoveWindow(editTrainerPath_,  x + in + px(110),y + px(19), w - in * 2 - px(236), px(24), TRUE);
            ::MoveWindow(btnBrowseTrainer_, x + w - in - px(120), y + px(19), px(120), px(24), TRUE);
            ::MoveWindow(lblTrainerArgs_,   x + in,          y + px(52), px(108), px(20), TRUE);
            ::MoveWindow(editTrainerArgs_,  x + in + px(110),y + px(49), w - in * 2 - px(110), px(24), TRUE);
            y += px(92);

            ::MoveWindow(grpLaunchAndSave_, x, y, w, px(76), TRUE);
            const int rw = (w - in * 2) / 3;
            ::MoveWindow(radTogether_,      x + in,          y + px(20), rw, px(22), TRUE);
            ::MoveWindow(radTrainerStarts_, x + in + rw,     y + px(20), rw, px(22), TRUE);
            ::MoveWindow(radGameFirst_,     x + in + rw * 2, y + px(20), rw, px(22), TRUE);
            ::MoveWindow(lblDelay_,         x + in,          y + px(47), px(95), px(20), TRUE);
            ::MoveWindow(editDelay_,        x + in + px(98), y + px(45), px(54), px(23), TRUE);
            return;
        }

        // ========================================================================
        // MODERN TWO-COLUMN LIBRARY & MULTI-TRAINER WORKSPACE LAYOUT
        // ========================================================================
        ::SetWindowTextW(grpProfileHeader_, L"Selected Game Profile && One-Click Launch");
        const int topY  = bannerH + px(8);
        const int bodyH = std::max(px(400), ch - topY - statusH - px(4));
        const int leftW = std::clamp(cw * 29 / 100, px(280), px(345));
        const int in    = px(10);

        // Left Column: Library
        ::MoveWindow(grpLibrary_, pad, topY, leftW, bodyH, TRUE);
        ::MoveWindow(lblSearch_,    pad + in,          topY + px(22), px(48), px(20), TRUE);
        ::MoveWindow(editSearch_,   pad + in + px(50), topY + px(19), leftW - in * 2 - px(50), px(24), TRUE);
        ::MoveWindow(chkFavFilter_, pad + in,          topY + px(47), leftW - in * 2, px(20), TRUE);

        const int lvTop = topY + px(72);
        const int lvH   = std::max(px(120), bodyH - px(114));
        ::MoveWindow(listProfiles_, pad + in, lvTop, leftW - in * 2, lvH, TRUE);
        ListView_SetColumnWidth(listProfiles_, 0, leftW - in * 2 - px(102));
        ListView_SetColumnWidth(listProfiles_, 1, px(96));

        const int lBtnY = topY + bodyH - px(36);
        const int lBtnW = (leftW - in * 2 - px(12)) / 3;
        ::MoveWindow(btnNewProfile_,     pad + in,                     lBtnY, lBtnW, px(28), TRUE);
        ::MoveWindow(btnUpgradeClassic_, pad + in + lBtnW + px(6),     lBtnY, lBtnW, px(28), TRUE);
        ::MoveWindow(btnUnpackZip_,      pad + in + (lBtnW + px(6))*2, lBtnY, lBtnW, px(28), TRUE);

        // Right Column: Editor Cards
        const int rx = pad + leftW + px(10);
        const int rw = std::max(px(420), cw - rx - pad);
        int ry       = topY;

        // Card 0: Header & Launch Bar (`98px`)
        const int hCard0 = px(98);
        ::MoveWindow(grpProfileHeader_, rx, ry, rw, hCard0, TRUE);
        const int titleEditW = std::max(px(140), rw - in * 2 - px(355));
        ::MoveWindow(lblTitle_,    rx + in,                         ry + px(22), px(76), px(20), TRUE);
        ::MoveWindow(editTitle_,   rx + in + px(78),                ry + px(19), titleEditW, px(24), TRUE);
        ::MoveWindow(lblCategory_, rx + in + px(86) + titleEditW,   ry + px(22), px(62), px(20), TRUE);
        ::MoveWindow(editCategory_,rx + in + px(150) + titleEditW,  ry + px(19), px(108), px(24), TRUE);
        ::MoveWindow(chkFavorite_, rx + rw - in - px(88),           ry + px(21), px(88), px(22), TRUE);

        ::MoveWindow(lblPlaytime_,    rx + in,                      ry + px(58), rw - px(475), px(22), TRUE);
        ::MoveWindow(btnPlayTrainer_, rx + rw - in - px(460),       ry + px(52), px(195), px(34), TRUE);
        ::MoveWindow(btnPlayClean_,   rx + rw - in - px(257),       ry + px(52), px(145), px(34), TRUE);
        ::MoveWindow(btnSaveProfile_, rx + rw - in - px(104),       ry + px(52), px(104), px(34), TRUE);
        ry += hCard0 + px(6);

        // Card 1: Game Executable & CPU Limiter (`82px`)
        const int hCard1 = px(82);
        ::MoveWindow(grpGame_, rx, ry, rw, hCard1, TRUE);
        ::MoveWindow(lblGamePath_,   rx + in,                ry + px(22), px(106), px(20), TRUE);
        ::MoveWindow(editGamePath_,  rx + in + px(108),      ry + px(19), rw - in * 2 - px(232), px(24), TRUE);
        ::MoveWindow(btnBrowseGame_, rx + rw - in - px(118), ry + px(19), px(118), px(24), TRUE);

        const int halfW = (rw - in * 2 - px(16)) / 2;
        ::MoveWindow(lblGameArgs_,   rx + in,                ry + px(51), px(106), px(20), TRUE);
        ::MoveWindow(editGameArgs_,  rx + in + px(108),      ry + px(48), halfW - px(108), px(24), TRUE);
        ::MoveWindow(lblCpuLimit_,   rx + in + halfW + px(12), ry + px(51), px(112), px(20), TRUE);
        ::MoveWindow(comboCpuLimit_, rx + in + halfW + px(126),ry + px(48), rw - in * 2 - halfW - px(126), px(24), TRUE);
        ry += hCard1 + px(6);

        // Card 2: Companion Trainers, .NFO & StoreScript (`140px`)
        const int hCard2 = px(140);
        ::MoveWindow(grpTrainer_, rx, ry, rw, hCard2, TRUE);
        ::MoveWindow(lblTrainerSlot_,   rx + in,                ry + px(22), px(106), px(20), TRUE);
        ::MoveWindow(comboTrainerSlot_, rx + in + px(108),      ry + px(19), px(230), px(24), TRUE);
        ::MoveWindow(btnAddTrainer_,    rx + in + px(344),      ry + px(19), px(58),  px(24), TRUE);
        ::MoveWindow(btnDelTrainer_,    rx + in + px(406),      ry + px(19), px(66),  px(24), TRUE);
        ::MoveWindow(lblTrainerLabel_,  rx + in + px(480),      ry + px(22), px(68),  px(20), TRUE);
        ::MoveWindow(editTrainerLabel_, rx + in + px(550),      ry + px(19), std::max(px(80), rw - in * 2 - px(550)), px(24), TRUE);

        ::MoveWindow(lblTrainerPath_,   rx + in,                ry + px(51), px(106), px(20), TRUE);
        ::MoveWindow(editTrainerPath_,  rx + in + px(108),      ry + px(48), rw - in * 2 - px(232), px(24), TRUE);
        ::MoveWindow(btnBrowseTrainer_, rx + rw - in - px(118), ry + px(48), px(118), px(24), TRUE);

        ::MoveWindow(lblTrainerArgs_,   rx + in,                ry + px(80), px(106), px(20), TRUE);
        ::MoveWindow(editTrainerArgs_,  rx + in + px(108),      ry + px(77), halfW - px(108), px(24), TRUE);
        ::MoveWindow(lblNfoPath_,       rx + in + halfW + px(12), ry + px(80), px(94), px(20), TRUE);
        ::MoveWindow(editNfoPath_,      rx + in + halfW + px(108),ry + px(77), rw - in * 2 - halfW - px(198), px(24), TRUE);
        ::MoveWindow(btnOpenNfo_,       rx + rw - in - px(84),  ry + px(77), px(84), px(24), TRUE);

        ::MoveWindow(lblScriptPath_,    rx + in,                ry + px(109), px(106), px(20), TRUE);
        ::MoveWindow(editScriptPath_,   rx + in + px(108),      ry + px(106), rw - in * 2 - px(232), px(24), TRUE);
        ::MoveWindow(btnOpenScript_,    rx + rw - in - px(118), ry + px(106), px(118), px(24), TRUE);
        ry += hCard2 + px(6);

        // Card 3: Launch Sequence & Save-Game Backup Insurance (`108px`)
        const int hCard3 = px(108);
        ::MoveWindow(grpLaunchAndSave_, rx, ry, rw, hCard3, TRUE);
        const int radW = (rw - in * 2 - px(140)) / 3;
        ::MoveWindow(radTogether_,      rx + in,                ry + px(21), radW, px(22), TRUE);
        ::MoveWindow(radTrainerStarts_, rx + in + radW,         ry + px(21), radW, px(22), TRUE);
        ::MoveWindow(radGameFirst_,     rx + in + radW * 2,     ry + px(21), radW, px(22), TRUE);
        ::MoveWindow(lblDelay_,         rx + rw - in - px(134), ry + px(23), px(82), px(20), TRUE);
        ::MoveWindow(editDelay_,        rx + rw - in - px(48),  ry + px(20), px(48), px(23), TRUE);

        const int chkW = (rw - in * 2) / 3;
        ::MoveWindow(chkWaitReady_,      rx + in,            ry + px(47), chkW, px(20), TRUE);
        ::MoveWindow(chkAutoCloseTrn_,   rx + in + chkW,     ry + px(47), chkW, px(20), TRUE);
        ::MoveWindow(chkVerifySnapshot_, rx + in + chkW * 2, ry + px(47), chkW, px(20), TRUE);

        ::MoveWindow(lblSaveDir_,       rx + in,                ry + px(76), px(82), px(20), TRUE);
        ::MoveWindow(editSaveDir_,      rx + in + px(84),       ry + px(73), rw - in * 2 - px(410), px(24), TRUE);
        ::MoveWindow(btnBrowseSaveDir_, rx + rw - in - px(320), ry + px(73), px(72), px(24), TRUE);
        ::MoveWindow(chkAutoBackup_,    rx + rw - in - px(242), ry + px(75), px(152), px(20), TRUE);
        ::MoveWindow(btnManageBackups_, rx + rw - in - px(86),  ry + px(73), px(86), px(24), TRUE);
        ry += hCard3 + px(6);

        // Card 4: Shortcut Cheat Sheet & Personal Notes (fills remaining height!)
        const int hCard4 = std::max(px(128), topY + bodyH - ry);
        ::MoveWindow(grpHotkeys_, rx, ry, rw, hCard4, TRUE);
        const int hkW   = (rw * 56) / 100;
        const int hkLvH = std::max(px(58), hCard4 - px(62));
        ::MoveWindow(listHotkeys_, rx + in, ry + px(21), hkW, hkLvH, TRUE);
        ListView_SetColumnWidth(listHotkeys_, 0, px(108));
        ListView_SetColumnWidth(listHotkeys_, 1, std::max(px(110), hkW - px(128)));

        const int hkRowY = ry + hCard4 - px(34);
        ::MoveWindow(editHkKey_,     rx + in,                hkRowY, px(92),  px(25), TRUE);
        ::MoveWindow(editHkEffect_,  rx + in + px(96),       hkRowY, std::max(px(80), hkW - px(316)), px(25), TRUE);
        ::MoveWindow(btnAddHotkey_,  rx + in + hkW - px(216),hkRowY, px(54),  px(25), TRUE);
        ::MoveWindow(btnDelHotkey_,  rx + in + hkW - px(158),hkRowY, px(44),  px(25), TRUE);
        ::MoveWindow(btnFloatCheat_, rx + in + hkW - px(110),hkRowY, px(110), px(25), TRUE);

        const int notesX = rx + in + hkW + px(10);
        const int notesW = std::max(px(120), rw - in * 2 - hkW - px(10));
        ::MoveWindow(lblNotes_,  notesX, ry + px(21), notesW, px(18), TRUE);
        ::MoveWindow(editNotes_, notesX, ry + px(41), notesW, hCard4 - px(50), TRUE);
    }

    void SetStatus(const std::wstring& msg) {
        if (lblStatusBar_) ::SetWindowTextW(lblStatusBar_, msg.c_str());
    }

    void SetThemeChoice(AppThemeChoice next) {
        themeChoice_ = next;
        palette_.Rebuild(themeChoice_);
        ApplyWindowDarkChrome(hwnd_, palette_);

        HMENU menu = ::GetMenu(hwnd_);
        if (menu) {
            ::CheckMenuItem(menu, IDM_VIEW_THEME_SYSTEM, MF_BYCOMMAND | (next == AppThemeChoice::FollowSystem ? MF_CHECKED : MF_UNCHECKED));
            ::CheckMenuItem(menu, IDM_VIEW_THEME_LIGHT,  MF_BYCOMMAND | (next == AppThemeChoice::ForceLight   ? MF_CHECKED : MF_UNCHECKED));
            ::CheckMenuItem(menu, IDM_VIEW_THEME_DARK,   MF_BYCOMMAND | (next == AppThemeChoice::ForceDark    ? MF_CHECKED : MF_UNCHECKED));
        }

        ApplyListColors();
        cheatCard_.RefreshIfOpen(current_, palette_);
        ::RedrawWindow(hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
    }

    void SetCompactMode(bool compact) {
        if (compactMode1998_ == compact) return;
        SyncFormToCurrentProfile();
        compactMode1998_ = compact;

        HMENU menu = ::GetMenu(hwnd_);
        if (menu) {
            ::CheckMenuItem(menu, IDM_VIEW_MODERN_LIBRARY, MF_BYCOMMAND | (!compact ? MF_CHECKED : MF_UNCHECKED));
            ::CheckMenuItem(menu, IDM_VIEW_COMPACT_1998,   MF_BYCOMMAND | (compact  ? MF_CHECKED : MF_UNCHECKED));
        }

        RECT wr{};
        ::GetWindowRect(hwnd_, &wr);
        const int targetW = DpiScale(hwnd_, compact ? 640 : 1180);
        const int targetH = DpiScale(hwnd_, compact ? 505 : 780);
        ::SetWindowPos(hwnd_, nullptr, wr.left, wr.top, targetW, targetH, SWP_NOZORDER | SWP_NOACTIVATE);
        LayoutControls();
        PopulateFormFromCurrentProfile();
        ::RedrawWindow(hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        SetStatus(compact
                      ? L"Switched to Classic 1998 Single-Window Compact Mode (press Ctrl+M anytime to return to Full Library View)."
                      : L"Returned to Full Two-Column Game & Trainer Library View.");
    }

    void ApplyListColors() {
        for (HWND lv : {listProfiles_, listHotkeys_}) {
            if (!lv) continue;
            ListView_SetBkColor(lv, palette_.inputBg);
            ListView_SetTextBkColor(lv, palette_.inputBg);
            ListView_SetTextColor(lv, palette_.inputText);
        }
    }

    void ReloadLibraryFromDisk(const std::filesystem::path& selectPath = {}) {
        allProfiles_ = LoadAllLibraryProfiles(paths_.storeFilesDir);
        RebuildFilteredProfileList(selectPath);
    }

    void RebuildFilteredProfileList(const std::filesystem::path& selectPath = {}) {
        if (!listProfiles_) return;
        filteredIndices_.clear();
        ListView_DeleteAllItems(listProfiles_);

        if (gameImageList_) {
            ::ImageList_Destroy(gameImageList_);
            gameImageList_ = nullptr;
        }
        const int iconPx = DpiScale(hwnd_, 18);
        gameImageList_ = ::ImageList_Create(iconPx, iconPx, ILC_COLOR32 | ILC_MASK, 16, 16);
        HICON fallbackIcon = ::LoadIconW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        ::ImageList_AddIcon(gameImageList_, fallbackIcon);
        ListView_SetImageList(listProfiles_, gameImageList_, LVSIL_SMALL);

        const std::string query = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::TrimAscii(ReadControlUtf8(editSearch_)));

        int selectRow = 0;
        for (std::size_t i = 0; i < allProfiles_.size(); ++i) {
            const auto& p = allProfiles_[i];
            if (favoritesOnly_ && !p.isFavorite) continue;
            if (!query.empty()) {
                const std::string hay = rsw::rssc::plat::AsciiLower(p.displayName + " " + p.category + " " + p.notes);
                if (hay.find(query) == std::string::npos) continue;
            }

            int imgIdx = 0;
            if (!p.gamePath.empty()) {
                const std::wstring gp = rsw::rssc::plat::Utf8ToWide(p.gamePath);
                SHFILEINFOW sfi{};
                if (::SHGetFileInfoW(gp.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_SMALLICON) && sfi.hIcon) {
                    const int added = ::ImageList_AddIcon(gameImageList_, sfi.hIcon);
                    if (added >= 0) imgIdx = added;
                    ::DestroyIcon(sfi.hIcon);
                }
            }

            const int row = static_cast<int>(filteredIndices_.size());
            filteredIndices_.push_back(i);

            std::wstring title = (p.isFavorite ? L"★ " : L"") + p.DisplayTitleWide();
            std::wstring cat   = rsw::rssc::plat::Utf8ToWide(p.category.empty() ? "General" : p.category);

            LVITEMW item{};
            item.mask    = LVIF_TEXT | LVIF_IMAGE;
            item.iItem   = row;
            item.iImage  = imgIdx;
            item.pszText = title.data();
            ListView_InsertItem(listProfiles_, &item);
            ListView_SetItemText(listProfiles_, row, 1, cat.data());

            if (!selectPath.empty() && p.filePath == selectPath) {
                selectRow = row;
            }
        }

        ApplyListColors();

        if (!filteredIndices_.empty()) {
            suppressSync_ = true;
            ListView_SetItemState(listProfiles_, selectRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            suppressSync_ = false;
            current_ = allProfiles_[filteredIndices_[static_cast<std::size_t>(selectRow)]];
        } else if (allProfiles_.empty()) {
            current_ = StoreFileProfile{};
            current_.displayName = "New PC Game Profile";
        }
        PopulateFormFromCurrentProfile();
    }

    void PopulateFormFromCurrentProfile() {
        suppressSync_ = true;

        SetControlUtf8(editTitle_,    current_.displayName);
        SetControlUtf8(editCategory_, current_.category);
        ::SendMessageW(chkFavorite_, BM_SETCHECK, current_.isFavorite ? BST_CHECKED : BST_UNCHECKED, 0);
        ::SetWindowTextW(lblPlaytime_, current_.PlaytimeSummaryWide().c_str());

        SetControlUtf8(editGamePath_, current_.gamePath);
        SetControlUtf8(editGameArgs_, current_.gameSwitch);
        ::SendMessageW(comboCpuLimit_, CB_SETCURSEL, std::clamp(current_.cpuCoreLimit, 0, 2), 0);

        // Trainer Slot ComboBox
        ::SendMessageW(comboTrainerSlot_, CB_RESETCONTENT, 0, 0);
        int activeIdx = 0;
        (void)current_.GetOrCreateActiveTrainer();
        for (std::size_t i = 0; i < current_.trainers.size(); ++i) {
            const std::wstring lbl = current_.trainers[i].ComboDisplayLabel();
            ::SendMessageW(comboTrainerSlot_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(lbl.c_str()));
            if (rsw::rssc::plat::EqualsIgnoreCase(current_.trainers[i].id, current_.activeTrainerId)) {
                activeIdx = static_cast<int>(i);
            }
        }
        ::SendMessageW(comboTrainerSlot_, CB_SETCURSEL, activeIdx, 0);

        const TrainerEntry& trn = current_.GetOrCreateActiveTrainer();
        SetControlUtf8(editTrainerLabel_, trn.label);
        SetControlUtf8(editTrainerPath_,  trn.path);
        SetControlUtf8(editTrainerArgs_,  trn.switchArgs);
        SetControlUtf8(editNfoPath_,      trn.nfoPath);
        SetControlUtf8(editScriptPath_,   trn.storeScriptPath);

        const bool modeTrainerStarts = current_.trainerLaunchesGame;
        const bool modeGameFirst     = !modeTrainerStarts && current_.launchGameFirst;
        const bool modeTogether      = !modeTrainerStarts && !modeGameFirst;
        ::SendMessageW(radTogether_,      BM_SETCHECK, modeTogether      ? BST_CHECKED : BST_UNCHECKED, 0);
        ::SendMessageW(radTrainerStarts_, BM_SETCHECK, modeTrainerStarts ? BST_CHECKED : BST_UNCHECKED, 0);
        ::SendMessageW(radGameFirst_,     BM_SETCHECK, modeGameFirst     ? BST_CHECKED : BST_UNCHECKED, 0);

        SetControlUtf8(editDelay_, std::to_string(std::clamp(current_.launchDelaySeconds, 0, 30)));
        ::SendMessageW(chkWaitReady_,      BM_SETCHECK, current_.waitForGameReady          ? BST_CHECKED : BST_UNCHECKED, 0);
        ::SendMessageW(chkAutoCloseTrn_,   BM_SETCHECK, current_.autoCloseTrainerOnGameExit ? BST_CHECKED : BST_UNCHECKED, 0);
        ::SendMessageW(chkVerifySnapshot_, BM_SETCHECK, trn.verifyBeforeLaunch             ? BST_CHECKED : BST_UNCHECKED, 0);

        SetControlUtf8(editSaveDir_, current_.saveFolderPath);
        ::SendMessageW(chkAutoBackup_, BM_SETCHECK, current_.backupSavesBeforeLaunch ? BST_CHECKED : BST_UNCHECKED, 0);

        RefreshHotkeysListView();

        std::string notesCrlf;
        for (std::size_t i = 0; i < current_.notes.size(); ++i) {
            if (current_.notes[i] == '\n' && (i == 0 || current_.notes[i - 1] != '\r')) notesCrlf.push_back('\r');
            notesCrlf.push_back(current_.notes[i]);
        }
        SetControlUtf8(editNotes_, notesCrlf);

        suppressSync_ = false;
        cheatCard_.RefreshIfOpen(current_, palette_);
    }

    void RefreshHotkeysListView() {
        if (!listHotkeys_) return;
        ListView_DeleteAllItems(listHotkeys_);
        for (std::size_t i = 0; i < current_.hotkeys.size(); ++i) {
            std::wstring wk = rsw::rssc::plat::Utf8ToWide(current_.hotkeys[i].keys);
            std::wstring we = rsw::rssc::plat::Utf8ToWide(current_.hotkeys[i].effect);
            LVITEMW item{};
            item.mask    = LVIF_TEXT;
            item.iItem   = static_cast<int>(i);
            item.pszText = wk.data();
            ListView_InsertItem(listHotkeys_, &item);
            ListView_SetItemText(listHotkeys_, static_cast<int>(i), 1, we.data());
        }
    }

    void SyncFormToCurrentProfile() {
        current_.displayName = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editTitle_));
        current_.category    = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editCategory_));
        if (current_.category.empty()) current_.category = "General";
        current_.isFavorite  = (::SendMessageW(chkFavorite_, BM_GETCHECK, 0, 0) == BST_CHECKED);

        current_.gamePath     = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editGamePath_));
        current_.gameSwitch   = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editGameArgs_));
        current_.cpuCoreLimit = std::clamp(static_cast<int>(::SendMessageW(comboCpuLimit_, CB_GETCURSEL, 0, 0)), 0, 2);

        TrainerEntry& trn      = current_.GetOrCreateActiveTrainer();
        trn.label              = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editTrainerLabel_));
        if (trn.label.empty()) trn.label = "Primary Trainer";
        trn.path               = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editTrainerPath_));
        trn.switchArgs         = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editTrainerArgs_));
        trn.nfoPath            = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editNfoPath_));
        trn.storeScriptPath    = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editScriptPath_));
        trn.verifyBeforeLaunch = (::SendMessageW(chkVerifySnapshot_, BM_GETCHECK, 0, 0) == BST_CHECKED);

        current_.trainerLaunchesGame = (::SendMessageW(radTrainerStarts_, BM_GETCHECK, 0, 0) == BST_CHECKED);
        current_.launchGameFirst     = !current_.trainerLaunchesGame &&
                                       (::SendMessageW(radGameFirst_, BM_GETCHECK, 0, 0) == BST_CHECKED);
        current_.launchDelaySeconds  = std::clamp(static_cast<int>(std::strtol(ReadControlUtf8(editDelay_).c_str(), nullptr, 10)), 0, 30);
        current_.waitForGameReady          = (::SendMessageW(chkWaitReady_,    BM_GETCHECK, 0, 0) == BST_CHECKED);
        current_.autoCloseTrainerOnGameExit = (::SendMessageW(chkAutoCloseTrn_, BM_GETCHECK, 0, 0) == BST_CHECKED);

        current_.saveFolderPath          = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editSaveDir_));
        current_.backupSavesBeforeLaunch = (::SendMessageW(chkAutoBackup_, BM_GETCHECK, 0, 0) == BST_CHECKED);

        std::string rawNotes = ReadControlUtf8(editNotes_);
        rawNotes.erase(std::remove(rawNotes.begin(), rawNotes.end(), '\r'), rawNotes.end());
        current_.notes = std::move(rawNotes);
    }

    bool SaveCurrentProfileToLibrary() {
        SyncFormToCurrentProfile();
        if (current_.displayName.empty()) {
            current_.displayName = "Untitled Game Profile";
        }
        std::filesystem::path target = current_.filePath;
        if (target.empty()) {
            target = paths_.storeFilesDir / (SanitizeFileStemWide(current_.DisplayTitleWide()) + L".stfx");
        }
        // Automatically snapshot SHA-256 if Verify Trainer File Snapshot is checked and hash is empty!
        TrainerEntry& trn = current_.GetOrCreateActiveTrainer();
        if (trn.verifyBeforeLaunch && trn.sha256Fingerprint.empty() && !trn.path.empty()) {
            (void)rsw::rssc::plat::ComputeFileSha256Hex(
                std::filesystem::path(rsw::rssc::plat::Utf8ToWide(trn.path)), trn.sha256Fingerprint);
        }

        std::string err;
        if (!SaveStfxFile(current_, target, err)) {
            SetStatus(rsw::rssc::plat::Utf8ToWide(err));
            return false;
        }
        ReloadLibraryFromDisk(target);
        SetStatus(L"Saved game profile: " + target.filename().wstring());
        return true;
    }

    void SeedShowcaseProfilesForScreenshots() {
        // Create 4 rich, 100% copyright-safe RaggieSoft universe game profiles for clean website screenshots!
        StoreFileProfile p1{};
        p1.displayName                = "Ad Astra: Orbital Command";
        p1.category                   = "Space Strategy";
        p1.isFavorite                 = true;
        p1.gamePath                   = "C:\\Games\\AdAstraOrbital\\OrbitalCommand.exe";
        p1.gameSwitch                 = "-windowed -skipintro";
        p1.cpuCoreLimit               = 2;
        p1.launchGameFirst            = true;
        p1.launchDelaySeconds         = 2;
        p1.waitForGameReady           = true;
        p1.autoCloseTrainerOnGameExit = true;
        p1.saveFolderPath             = "C:\\Users\\Player\\Saved Games\\AdAstraOrbital";
        p1.backupSavesBeforeLaunch    = true;
        p1.totalPlayMinutes           = 265;
        p1.launchCount                = 14;
        p1.lastPlayedUtc              = "2026-11-28T20:15:00Z";
        {
            TrainerEntry t1{};
            t1.id                 = "trn-orbital-1";
            t1.label              = "+8 Campaign & Fleet Trainer (v1.04)";
            t1.path               = "C:\\Games\\AdAstraOrbital\\Trainers\\OrbitalTrn104.exe";
            t1.nfoPath            = "C:\\Games\\AdAstraOrbital\\Trainers\\orbital.nfo";
            t1.storeScriptPath    = "Samples\\StoreScripts\\orbital-command-credits.rssc";
            t1.verifyBeforeLaunch = true;
            TrainerEntry t2{};
            t2.id                 = "trn-orbital-2";
            t2.label              = "Skirmish Sandbox Unlocker";
            t2.path               = "C:\\Games\\AdAstraOrbital\\Trainers\\SkirmishUnlock.exe";
            p1.trainers           = {t1, t2};
            p1.activeTrainerId    = t1.id;
        }
        p1.hotkeys = {
            {"Numpad 1", "Unlimited Campaign Credits"},
            {"Numpad 2", "Instant Reactor Fuel Recharge"},
            {"Numpad 3", "Full Hull & Shield Integrity"},
            {"Ctrl+F5",  "Reveal Sector Navigation Map"}
        };
        p1.notes = "Mission 7 tip: Keep Save-Game Backup enabled before testing fleet trainers. Use Dual-Core limit for smooth 60 FPS starfield camera panning.";

        StoreFileProfile p2{};
        p2.displayName      = "Ironstone Tactics '99";
        p2.category         = "Classic RPG";
        p2.isFavorite       = true;
        p2.gamePath         = "C:\\Games\\Ironstone99\\Ironstone.exe";
        p2.cpuCoreLimit     = 1;
        p2.totalPlayMinutes = 510;
        p2.launchCount      = 29;
        p2.lastPlayedUtc    = "2026-11-25T19:00:00Z";
        p2.notes            = "Uses ironstone-tactics-party-save.rssc for safe party gold & supply boosts.";

        StoreFileProfile p3{};
        p3.displayName      = "Starlight Drift 2000";
        p3.category         = "Arcade Racing";
        p3.isFavorite       = false;
        p3.gamePath         = "C:\\Games\\StarlightDrift\\Drift2000.exe";
        p3.totalPlayMinutes = 140;
        p3.launchCount      = 9;

        StoreFileProfile p4{};
        p4.displayName      = "Prairie Coachworks Dispatch";
        p4.category         = "Transit Simulation";
        p4.isFavorite       = false;
        p4.gamePath         = "C:\\Games\\PrairieDispatch\\DispatchSim.exe";
        p4.totalPlayMinutes = 95;
        p4.launchCount      = 6;

        std::string err;
        (void)SaveStfxFile(p1, paths_.storeFilesDir / L"Ad Astra - Orbital Command.stfx", err);
        (void)SaveStfxFile(p2, paths_.storeFilesDir / L"Ironstone Tactics 99.stfx", err);
        (void)SaveStfxFile(p3, paths_.storeFilesDir / L"Starlight Drift 2000.stfx", err);
        (void)SaveStfxFile(p4, paths_.storeFilesDir / L"Prairie Coachworks Dispatch.stfx", err);
    }

    void HandleUnpackTrainerZip(const std::filesystem::path& initialZip = {}) {
        std::filesystem::path zipFile = initialZip;
        if (zipFile.empty()) {
            if (!BrowseForExistingFile(
                    hwnd_,
                    L"Select Downloaded Trainer Archive (.ZIP)",
                    L"ZIP Trainer Archives (*.zip)\0*.zip\0All Files (*.*)\0*.*\0",
                    zipFile)) {
                return;
            }
        }

        SyncFormToCurrentProfile();
        std::filesystem::path destFolder = paths_.extractedTrainersDir / SanitizeFileStemWide(current_.DisplayTitleWide());
        if (!current_.gamePath.empty()) {
            const std::filesystem::path gp(rsw::rssc::plat::Utf8ToWide(current_.gamePath));
            if (gp.has_parent_path()) {
                const int ans = ::MessageBoxW(
                    hwnd_,
                    L"Where should StoreTrainer unpack this trainer archive?\n\n"
                    L"• Click YES to unpack directly into your game's folder (classic trainers that require living next to the game .exe).\n"
                    L"• Click NO to unpack cleanly into Documents\\StoreFiles\\Trainers.",
                    L"Unpack Trainer Archive (.ZIP)",
                    MB_ICONQUESTION | MB_YESNOCANCEL);
                if (ans == IDCANCEL) return;
                if (ans == IDYES) destFolder = gp.parent_path();
            }
        }

        ExtractedTrainerSummary summary{};
        std::string err;
        if (!ExtractTrainerZipArchive(zipFile, destFolder, true, summary, err)) {
            ::MessageBoxW(hwnd_, rsw::rssc::plat::Utf8ToWide(err).c_str(), L"Unpack Trainer Archive", MB_ICONWARNING | MB_OK);
            return;
        }

        TrainerEntry& trn = current_.GetOrCreateActiveTrainer();
        if (!summary.detectedTrainerExe.empty()) {
            trn.path = rsw::rssc::plat::WideToUtf8(summary.detectedTrainerExe.wstring());
            if (trn.label == "Primary Trainer") {
                trn.label = rsw::rssc::plat::WideToUtf8(summary.detectedTrainerExe.stem().wstring());
            }
        }
        if (!summary.detectedNfoFile.empty()) {
            trn.nfoPath = rsw::rssc::plat::WideToUtf8(summary.detectedNfoFile.wstring());
        }
        if (!summary.detectedStoreScript.empty()) {
            trn.storeScriptPath = rsw::rssc::plat::WideToUtf8(summary.detectedStoreScript.wstring());
        }
        PopulateFormFromCurrentProfile();
        SetStatus(L"Unpacked " + std::to_wstring(summary.fileCount) + L" file(s) from " + zipFile.filename().wstring() + L"!");
    }

    void HandleDroppedFiles(HDROP hDrop) {
        wchar_t pathBuf[MAX_PATH + 1]{};
        if (::DragQueryFileW(hDrop, 0, pathBuf, MAX_PATH) > 0) {
            const std::filesystem::path dropped(pathBuf);
            const std::string ext = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::WideToUtf8(dropped.extension().wstring()));
            if (ext == ".stfx" || ext == ".stf") {
                OpenOrImportFile(dropped);
            } else if (ext == ".zip") {
                HandleUnpackTrainerZip(dropped);
            } else if (ext == ".nfo" || ext == ".diz") {
                SyncFormToCurrentProfile();
                current_.GetOrCreateActiveTrainer().nfoPath = rsw::rssc::plat::WideToUtf8(dropped.wstring());
                PopulateFormFromCurrentProfile();
                if (ShowNfoViewerDialog(hwnd_, current_, palette_)) {
                    PopulateFormFromCurrentProfile();
                }
            } else if (ext == ".rssc") {
                SyncFormToCurrentProfile();
                current_.GetOrCreateActiveTrainer().storeScriptPath = rsw::rssc::plat::WideToUtf8(dropped.wstring());
                PopulateFormFromCurrentProfile();
                if (ShowStoreScriptDialog(hwnd_, current_, palette_)) {
                    PopulateFormFromCurrentProfile();
                }
            } else if (ext == ".exe") {
                SyncFormToCurrentProfile();
                if (current_.gamePath.empty()) {
                    current_.gamePath = rsw::rssc::plat::WideToUtf8(dropped.wstring());
                    if (current_.displayName.empty() || current_.displayName == "New PC Game Profile") {
                        current_.displayName = rsw::rssc::plat::WideToUtf8(dropped.stem().wstring());
                    }
                } else {
                    current_.GetOrCreateActiveTrainer().path = rsw::rssc::plat::WideToUtf8(dropped.wstring());
                }
                PopulateFormFromCurrentProfile();
                SetStatus(L"Assigned dropped executable: " + dropped.filename().wstring());
            }
        }
        ::DragFinish(hDrop);
    }

    void OnCommand(int id, int code) {
        if (suppressSync_) return;

        // Live search box filtering
        if (id == IDC_SEARCH_BOX && code == EN_CHANGE) {
            RebuildFilteredProfileList(current_.filePath);
            return;
        }
        // Active Trainer Slot selection changed
        if (id == IDC_COMBO_TRAINER_SLOT && code == CBN_SELCHANGE) {
            SyncFormToCurrentProfile();
            const int sel = static_cast<int>(::SendMessageW(comboTrainerSlot_, CB_GETCURSEL, 0, 0));
            if (sel >= 0 && static_cast<std::size_t>(sel) < current_.trainers.size()) {
                current_.activeTrainerId = current_.trainers[static_cast<std::size_t>(sel)].id;
                PopulateFormFromCurrentProfile();
            }
            return;
        }

        switch (id) {
            case IDM_FILE_NEW_PROFILE:
            case IDC_BTN_NEW_GAME: {
                current_             = StoreFileProfile{};
                current_.displayName = "New PC Game Profile";
                PopulateFormFromCurrentProfile();
                ::SetFocus(editTitle_);
                SetStatus(L"Started a fresh game profile — choose your Game .exe, Companion Trainer, and click Save Profile.");
                break;
            }
            case IDM_FILE_OPEN_PROFILE: {
                std::filesystem::path chosen;
                if (BrowseForExistingFile(
                        hwnd_,
                        L"Open Modern (.STFX) or Classic (.STF) StoreFile",
                        L"StoreTrainer Profiles (*.stfx;*.stf)\0*.stfx;*.stf\0All Files (*.*)\0*.*\0",
                        chosen)) {
                    OpenOrImportFile(chosen);
                }
                break;
            }
            case IDM_FILE_SAVE_PROFILE:
            case IDC_BTN_SAVE_CHANGES:
                (void)SaveCurrentProfileToLibrary();
                break;

            case IDM_FILE_DUPLICATE_PROFILE: {
                SyncFormToCurrentProfile();
                current_.filePath.clear();
                current_.displayName += " (Copy)";
                (void)SaveCurrentProfileToLibrary();
                break;
            }
            case IDM_FILE_DELETE_PROFILE: {
                if (current_.filePath.empty()) break;
                const std::wstring q = L"Move '" + current_.DisplayTitleWide() + L"' out of your StoreTrainer library?";
                if (::MessageBoxW(hwnd_, q.c_str(), L"Confirm Profile Removal", MB_ICONQUESTION | MB_YESNO) == IDYES) {
                    std::error_code ec;
                    std::filesystem::remove(current_.filePath, ec);
                    ReloadLibraryFromDisk();
                    SetStatus(L"Removed game profile from library.");
                }
                break;
            }
            case IDM_FILE_UPGRADE_CLASSIC:
            case IDC_BTN_UPGRADE_STF: {
                const int count = ShowUpgradeWizardDialog(hwnd_, paths_, palette_);
                if (count > 0) {
                    ReloadLibraryFromDisk();
                    SetStatus(L"Upgraded " + std::to_wstring(count) + L" classic .stf profile(s) into your modern library!");
                }
                break;
            }
            case IDM_FILE_IMPORT_ZIP:
            case IDC_BTN_EXTRACT_ZIP:
                HandleUnpackTrainerZip();
                break;

            case IDM_FILE_OPEN_FOLDER:
                ::ShellExecuteW(hwnd_, L"open", paths_.storeFilesDir.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                break;

            case IDM_FILE_DESKTOP_SHORTCUT: {
                if (current_.filePath.empty()) (void)SaveCurrentProfileToLibrary();
                std::wstring lnk, err;
                if (CreateDesktopGameShortcut(current_, lnk, err)) {
                    SetStatus(L"Created Desktop shortcut: " + lnk);
                    ::MessageBoxW(hwnd_, (L"Created 1-click Desktop game shortcut:\n" + lnk).c_str(),
                                  L"Desktop Shortcut Created", MB_ICONINFORMATION | MB_OK);
                } else {
                    ::MessageBoxW(hwnd_, err.c_str(), L"Desktop Shortcut", MB_ICONWARNING | MB_OK);
                }
                break;
            }
            case IDM_FILE_EXIT:
                ::PostMessageW(hwnd_, WM_CLOSE, 0, 0);
                break;

            case IDC_BTN_BROWSE_GAME: {
                std::filesystem::path chosen;
                if (BrowseForExistingFile(hwnd_, L"Select PC Game Executable (.EXE)",
                                          L"Game Executables (*.exe;*.bat;*.cmd)\0*.exe;*.bat;*.cmd\0All Files (*.*)\0*.*\0", chosen)) {
                    ::SetWindowTextW(editGamePath_, chosen.wstring().c_str());
                    if (ReadControlUtf8(editTitle_).empty() || ReadControlUtf8(editTitle_) == "New PC Game Profile") {
                        ::SetWindowTextW(editTitle_, chosen.stem().wstring().c_str());
                    }
                }
                break;
            }
            case IDC_BTN_BROWSE_TRAINER: {
                std::filesystem::path chosen;
                if (BrowseForExistingFile(hwnd_, L"Select Companion Trainer Executable (.EXE)",
                                          L"Trainer Executables (*.exe)\0*.exe\0All Files (*.*)\0*.*\0", chosen)) {
                    ::SetWindowTextW(editTrainerPath_, chosen.wstring().c_str());
                }
                break;
            }
            case IDC_BTN_BROWSE_SAVE_DIR: {
                std::filesystem::path dir;
                if (BrowseForDirectory(hwnd_, L"Select Game's Save-Game Folder for Automatic Backups", dir)) {
                    ::SetWindowTextW(editSaveDir_, dir.wstring().c_str());
                }
                break;
            }
            case IDC_BTN_ADD_TRAINER: {
                SyncFormToCurrentProfile();
                TrainerEntry next{};
                next.id    = model_detail::MakeShortId(static_cast<int>(current_.trainers.size() + 1));
                next.label = "Trainer Slot " + std::to_string(current_.trainers.size() + 1);
                current_.activeTrainerId = next.id;
                current_.trainers.push_back(std::move(next));
                PopulateFormFromCurrentProfile();
                break;
            }
            case IDC_BTN_REMOVE_TRAINER: {
                if (current_.trainers.size() <= 1) {
                    SetStatus(L"Each game profile keeps at least one trainer slot.");
                    break;
                }
                SyncFormToCurrentProfile();
                std::erase_if(current_.trainers, [&](const TrainerEntry& t) {
                    return rsw::rssc::plat::EqualsIgnoreCase(t.id, current_.activeTrainerId);
                });
                (void)current_.GetOrCreateActiveTrainer();
                PopulateFormFromCurrentProfile();
                break;
            }

            case IDM_PLAY_WITH_TRAINER:
            case IDC_BTN_PLAY_WITH_TRAINER: {
                SyncFormToCurrentProfile();
                std::wstring status;
                if (!LaunchGameSession(hwnd_, paths_, current_, true, false, status)) {
                    ::MessageBoxW(hwnd_, status.c_str(), L"RaggieSoft StoreTrainer", MB_ICONINFORMATION | MB_OK);
                } else {
                    PopulateFormFromCurrentProfile();
                }
                SetStatus(status);
                break;
            }
            case IDM_PLAY_CLEAN:
            case IDC_BTN_PLAY_UNASSISTED: {
                SyncFormToCurrentProfile();
                std::wstring status;
                if (!LaunchGameSession(hwnd_, paths_, current_, false, false, status)) {
                    ::MessageBoxW(hwnd_, status.c_str(), L"RaggieSoft StoreTrainer", MB_ICONINFORMATION | MB_OK);
                } else {
                    PopulateFormFromCurrentProfile();
                }
                SetStatus(status);
                break;
            }

            case IDM_TOOLS_CHEAT_CARD:
            case IDC_BTN_FLOAT_CHEAT_CARD:
                SyncFormToCurrentProfile();
                cheatCard_.ShowOrUpdate(hwnd_, current_, palette_);
                SetStatus(L"Pinned Always-On-Top Shortcut Cheat Card — move it onto a second monitor or beside a windowed game!");
                break;

            case IDM_TOOLS_NFO_VIEWER:
            case IDC_BTN_OPEN_NFO:
                SyncFormToCurrentProfile();
                if (ShowNfoViewerDialog(hwnd_, current_, palette_)) {
                    PopulateFormFromCurrentProfile();
                    SetStatus(L"Imported shortcut keys from trainer .NFO file!");
                }
                break;

            case IDM_TOOLS_STORESCRIPT:
            case IDC_BTN_OPEN_STORESCRIPT:
                SyncFormToCurrentProfile();
                if (ShowStoreScriptDialog(hwnd_, current_, palette_)) {
                    PopulateFormFromCurrentProfile();
                }
                break;

            case IDM_TOOLS_SAVE_BACKUPS:
            case IDC_BTN_MANAGE_BACKUPS:
                SyncFormToCurrentProfile();
                ShowSaveBackupsDialog(hwnd_, paths_, current_, palette_);
                break;

            case IDM_TOOLS_TRUST_SNAPSHOT: {
                SyncFormToCurrentProfile();
                TrainerEntry& trn = current_.GetOrCreateActiveTrainer();
                if (trn.path.empty()) {
                    ::MessageBoxW(hwnd_, L"Select a Companion Trainer (.exe) first to record its trusted file snapshot.",
                                  L"Trusted Trainer Snapshot", MB_ICONINFORMATION | MB_OK);
                    break;
                }
                std::string hash;
                if (rsw::rssc::plat::ComputeFileSha256Hex(
                        std::filesystem::path(rsw::rssc::plat::Utf8ToWide(trn.path)), hash)) {
                    trn.sha256Fingerprint  = hash;
                    trn.verifyBeforeLaunch = true;
                    PopulateFormFromCurrentProfile();
                    (void)SaveCurrentProfileToLibrary();
                    SetStatus(L"Recorded trusted trainer file snapshot — StoreTrainer will warn you if this trainer file ever changes.");
                }
                break;
            }

            case IDC_BTN_ADD_HOTKEY: {
                SyncFormToCurrentProfile();
                const std::string k = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editHkKey_));
                const std::string e = rsw::rssc::plat::TrimAscii(ReadControlUtf8(editHkEffect_));
                if (!k.empty() || !e.empty()) {
                    current_.hotkeys.push_back({k.empty() ? "Key" : k, e.empty() ? "Trainer Option" : e});
                    ::SetWindowTextW(editHkKey_, L"");
                    ::SetWindowTextW(editHkEffect_, L"");
                    RefreshHotkeysListView();
                    cheatCard_.RefreshIfOpen(current_, palette_);
                }
                break;
            }
            case IDC_BTN_DEL_HOTKEY: {
                const int sel = ListView_GetNextItem(listHotkeys_, -1, LVNI_SELECTED);
                if (sel >= 0 && static_cast<std::size_t>(sel) < current_.hotkeys.size()) {
                    current_.hotkeys.erase(current_.hotkeys.begin() + sel);
                    RefreshHotkeysListView();
                    cheatCard_.RefreshIfOpen(current_, palette_);
                }
                break;
            }

            case IDM_VIEW_MODERN_LIBRARY:
                SetCompactMode(false);
                break;
            case IDM_VIEW_COMPACT_1998:
                SetCompactMode(true);
                break;
            case IDM_VIEW_TOGGLE_COMPACT:
            case IDC_BTN_COMPACT_MODE:
                SetCompactMode(!compactMode1998_);
                break;

            case IDM_VIEW_FAVORITES_ONLY:
            case IDC_FAV_FILTER_CHK: {
                if (id == IDM_VIEW_FAVORITES_ONLY) {
                    favoritesOnly_ = !favoritesOnly_;
                    ::SendMessageW(chkFavFilter_, BM_SETCHECK, favoritesOnly_ ? BST_CHECKED : BST_UNCHECKED, 0);
                } else {
                    favoritesOnly_ = (::SendMessageW(chkFavFilter_, BM_GETCHECK, 0, 0) == BST_CHECKED);
                }
                HMENU menu = ::GetMenu(hwnd_);
                if (menu) {
                    ::CheckMenuItem(menu, IDM_VIEW_FAVORITES_ONLY, MF_BYCOMMAND | (favoritesOnly_ ? MF_CHECKED : MF_UNCHECKED));
                }
                RebuildFilteredProfileList(current_.filePath);
                break;
            }

            case IDM_VIEW_THEME_SYSTEM: SetThemeChoice(AppThemeChoice::FollowSystem); break;
            case IDM_VIEW_THEME_LIGHT:  SetThemeChoice(AppThemeChoice::ForceLight);   break;
            case IDM_VIEW_THEME_DARK:   SetThemeChoice(AppThemeChoice::ForceDark);    break;

            case IDM_HELP_USER_GUIDE:
                OpenStoreTrainerHelpTopic(hwnd_, compactMode1998_ ? IDH_COMPACT_1998 : IDH_MAIN_LIBRARY);
                break;
            case IDM_HELP_ORIGIN_1998:
                ShowAboutDialog(hwnd_, true);
                break;
            case IDM_HELP_WEBSITE:
                ::ShellExecuteW(hwnd_, L"open", kPortalUrl, nullptr, nullptr, SW_SHOWNORMAL);
                break;
            case IDM_HELP_ABOUT:
                ShowAboutDialog(hwnd_, false);
                break;
        }
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        auto* self = reinterpret_cast<StoreTrainerAppWindow*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<StoreTrainerAppWindow*>(cs->lpCreateParams);
            ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->hwnd_ = hwnd;
        }
        if (!self) return ::DefWindowProcW(hwnd, msg, wParam, lParam);

        switch (msg) {
            case WM_CREATE:
                self->CreateAllChildControls();
                self->LayoutControls();
                return 0;

            case WM_SIZE:
                if (wParam != SIZE_MINIMIZED) self->LayoutControls();
                return 0;

            case WM_GETMINMAXINFO: {
                auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
                mmi->ptMinTrackSize.x = DpiScale(hwnd, self->compactMode1998_ ? 540 : 940);
                mmi->ptMinTrackSize.y = DpiScale(hwnd, self->compactMode1998_ ? 460 : 660);
                return 0;
            }

            case WM_DPICHANGED: {
                const auto* suggested = reinterpret_cast<const RECT*>(lParam);
                ::SetWindowPos(hwnd, nullptr, suggested->left, suggested->top,
                               suggested->right - suggested->left, suggested->bottom - suggested->top,
                               SWP_NOZORDER | SWP_NOACTIVATE);
                self->RebuildFonts();
                self->LayoutControls();
                return 0;
            }

            case WM_SETTINGCHANGE: {
                if (self->themeChoice_ == AppThemeChoice::FollowSystem) {
                    self->palette_.Rebuild(self->themeChoice_);
                    ApplyWindowDarkChrome(hwnd, self->palette_);
                    self->ApplyListColors();
                    self->cheatCard_.RefreshIfOpen(self->current_, self->palette_);
                    ::RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
                }
                return 0;
            }

            case WM_ERASEBKGND: {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                ::FillRect(hdc, &rc, self->palette_.hWindowBrush);

                // Paint the signature nostalgic Deep Teal top header band!
                RECT band = rc;
                band.bottom = DpiScale(hwnd, 54);
                ::FillRect(hdc, &band, self->palette_.hHeaderBrush);
                return 1;
            }

            case WM_CTLCOLORSTATIC:
            case WM_CTLCOLORBTN: {
                HDC hdc   = reinterpret_cast<HDC>(wParam);
                HWND ctrl = reinterpret_cast<HWND>(lParam);
                if (ctrl == self->lblBannerTitle_ || ctrl == self->lblBannerSub_) {
                    ::SetTextColor(hdc, self->palette_.headerText);
                    ::SetBkColor(hdc, self->palette_.headerBg);
                    return reinterpret_cast<LRESULT>(self->palette_.hHeaderBrush);
                }
                if (ctrl == self->lblStatusBar_) {
                    ::SetTextColor(hdc, self->palette_.textMuted);
                    ::SetBkMode(hdc, TRANSPARENT);
                    return reinterpret_cast<LRESULT>(self->palette_.hWindowBrush);
                }
                ::SetTextColor(hdc, self->palette_.textPrimary);
                ::SetBkColor(hdc, self->palette_.windowBg);
                return reinterpret_cast<LRESULT>(self->palette_.hWindowBrush);
            }

            case WM_CTLCOLOREDIT:
            case WM_CTLCOLORLISTBOX: {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                ::SetTextColor(hdc, self->palette_.inputText);
                ::SetBkColor(hdc, self->palette_.inputBg);
                return reinterpret_cast<LRESULT>(self->palette_.hInputBrush);
            }

            case WM_NOTIFY: {
                const auto* nm = reinterpret_cast<const NMHDR*>(lParam);
                if (!self->suppressSync_ && nm && nm->idFrom == IDC_PROFILE_LIST && nm->code == LVN_ITEMCHANGED) {
                    const auto* lv = reinterpret_cast<const NMLISTVIEW*>(lParam);
                    if ((lv->uChanged & LVIF_STATE) && (lv->uNewState & LVIS_SELECTED)) {
                        if (lv->iItem >= 0 && static_cast<std::size_t>(lv->iItem) < self->filteredIndices_.size()) {
                            const std::size_t idx = self->filteredIndices_[static_cast<std::size_t>(lv->iItem)];
                            self->current_ = self->allProfiles_[idx];
                            self->PopulateFormFromCurrentProfile();
                        }
                    }
                }
                return 0;
            }

            case WM_COMMAND:
                self->OnCommand(LOWORD(wParam), HIWORD(wParam));
                return 0;

            case WM_DROPFILES:
                self->HandleDroppedFiles(reinterpret_cast<HDROP>(wParam));
                return 0;

            case WM_HELP:
                OpenStoreTrainerHelpTopic(hwnd, self->compactMode1998_ ? IDH_COMPACT_1998 : IDH_MAIN_LIBRARY);
                return TRUE;

            case WM_DESTROY:
                self->cheatCard_.CloseIfOpen();
                if (self->gameImageList_) { ::ImageList_Destroy(self->gameImageList_); self->gameImageList_ = nullptr; }
                if (self->fontBanner_)    { ::DeleteObject(self->fontBanner_);  self->fontBanner_  = nullptr; }
                if (self->fontSection_)   { ::DeleteObject(self->fontSection_); self->fontSection_ = nullptr; }
                if (self->fontUi_)        { ::DeleteObject(self->fontUi_);      self->fontUi_      = nullptr; }
                if (self->fontBoldBtn_)   { ::DeleteObject(self->fontBoldBtn_); self->fontBoldBtn_ = nullptr; }
                self->palette_.DestroyBrushes();
                ::PostQuitMessage(0);
                return 0;
        }
        return ::DefWindowProcW(hwnd, msg, wParam, lParam);
    }
};

} // namespace storetrainer

// ================================================================================
// SECTION 2: Win32 Application Entry Point (`wWinMain`)
// ================================================================================

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC  = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    ::InitCommonControlsEx(&icc);

    int argc = 0;
    LPWSTR* argv = ::CommandLineToArgvW(::GetCommandLineW(), &argc);

    std::filesystem::path sandboxOverride;
    std::filesystem::path screenshotOutDir;
    std::filesystem::path cliProfilePath;
    bool silentLaunchMode = false;
    bool headlessSmoke    = false;

    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        if (arg == L"--elevated-copy" && i + 2 < argc) {
            const bool ok = storetrainer::CopyTreeOverwrite(argv[i + 1], argv[i + 2]);
            ::LocalFree(argv);
            ::CoUninitialize();
            return ok ? 0 : 1;
        }
        if (arg == L"--headless-smoke") {
            headlessSmoke = true;
        } else if (arg.rfind(L"--test-sandbox=", 0) == 0) {
            sandboxOverride = arg.substr(15);
        } else if (arg == L"--export-screenshots" && i + 1 < argc) {
            screenshotOutDir = argv[++i];
        } else if (arg.rfind(L"--export-screenshots=", 0) == 0) {
            screenshotOutDir = arg.substr(21);
        } else if ((::_wcsicmp(arg.c_str(), L"/l") == 0 || ::_wcsicmp(arg.c_str(), L"-l") == 0) && i + 1 < argc) {
            silentLaunchMode = true;
            cliProfilePath   = argv[++i];
        } else if ((::_wcsicmp(arg.c_str(), L"/e") == 0 || ::_wcsicmp(arg.c_str(), L"-e") == 0) && i + 1 < argc) {
            cliProfilePath = argv[++i];
        } else if (!arg.empty() && arg[0] != L'-' && arg[0] != L'/') {
            cliProfilePath = arg;
        }
    }
    if (argv) ::LocalFree(argv);

    auto libPaths = storetrainer::StoreTrainerLibraryPaths::Resolve(sandboxOverride);

    // Mode 1: Fast Silent `/l "<file>.stfx"` Game Launch (from Desktop `.lnk` or Explorer!)
    if (silentLaunchMode && !cliProfilePath.empty()) {
        storetrainer::StoreFileProfile prof{};
        std::string err;
        const std::string ext = rsw::rssc::plat::AsciiLower(rsw::rssc::plat::WideToUtf8(cliProfilePath.extension().wstring()));
        const bool loaded = (ext == ".stf")
            ? storetrainer::ImportClassicStfFile(cliProfilePath, prof, err)
            : storetrainer::LoadStfxFile(cliProfilePath, prof, err);
        if (!loaded) {
            ::MessageBoxW(nullptr, rsw::rssc::plat::Utf8ToWide(err).c_str(), L"RaggieSoft StoreTrainer", MB_ICONWARNING | MB_OK);
            ::CoUninitialize();
            return 1;
        }
        std::wstring status;
        const bool ok = storetrainer::LaunchGameSession(nullptr, libPaths, prof, true, true, status);
        ::CoUninitialize();
        return ok ? 0 : 1;
    }

    // Named Win32 Mutex (`RaggieSoft_StoreTrainer_Mutex` — shared with installers & Classic v1.1!)
    HANDLE hMutex = nullptr;
    if (!headlessSmoke && screenshotOutDir.empty()) {
        hMutex = ::CreateMutexW(nullptr, FALSE, storetrainer::kAppMutexName);
    }

    storetrainer::StoreTrainerAppWindow app(libPaths);
    if (!app.CreateAndShow(nCmdShow, headlessSmoke)) {
        if (hMutex) ::CloseHandle(hMutex);
        ::CoUninitialize();
        return 1;
    }

    // Mode 2: Automated Headless GUI Smoke Verification
    if (headlessSmoke) {
        ::DestroyWindow(app.Handle());
        MSG msg{};
        while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
        ::CoUninitialize();
        return 0;
    }

    // Mode 3: Automated Website Screenshot Exporter (`--export-screenshots <outDir>`)
    if (!screenshotOutDir.empty()) {
        const std::filesystem::path isolatedDir =
            std::filesystem::temp_directory_path() / (L"st-shots-sbx-" + std::to_wstring(::GetCurrentProcessId()));
        ::DestroyWindow(app.Handle());
        MSG drain{};
        while (::PeekMessageW(&drain, nullptr, 0, 0, PM_REMOVE)) {
            ::TranslateMessage(&drain);
            ::DispatchMessageW(&drain);
        }

        storetrainer::StoreTrainerAppWindow shotApp(storetrainer::StoreTrainerLibraryPaths::Resolve(isolatedDir));
        bool ok = shotApp.CreateAndShow(SW_SHOWNORMAL, false) && shotApp.ExportAllScreenshots(screenshotOutDir);
        if (shotApp.Handle()) ::DestroyWindow(shotApp.Handle());
        while (::PeekMessageW(&drain, nullptr, 0, 0, PM_REMOVE)) {
            ::TranslateMessage(&drain);
            ::DispatchMessageW(&drain);
        }
        std::error_code ec;
        std::filesystem::remove_all(isolatedDir, ec);
        ::CoUninitialize();
        return ok ? 0 : 1;
    }

    if (!cliProfilePath.empty()) {
        app.OpenOrImportFile(cliProfilePath);
    }

    HACCEL hAccel = ::LoadAcceleratorsW(hInstance, MAKEINTRESOURCEW(IDR_STORETRAINER_ACCEL));
    MSG msg{};
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!hAccel || !::TranslateAcceleratorW(app.Handle(), hAccel, &msg)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }

    if (hMutex) ::CloseHandle(hMutex);
    ::CoUninitialize();
    return static_cast<int>(msg.wParam);
}
