// ================================================================================
// FILE: src/StoreTrainerDialogs.hpp
// PROJECT: RaggieSoft StoreTrainer 2.0 (Zero-Dependency Static /MT Win32 C++20)
// WEBSITE: https://storetrainer.raggiesoft.com
// LICENSE: MIT License (Copyright (c) 2026 Michael P. Ragsdale / RaggieSoft)
//
// PLAIN-ENGLISH OVERVIEW FOR 100-LEVEL READERS:
//   What does `StoreTrainerDialogs.hpp` do?
//     This header implements StoreTrainer 2.0's adaptive Dark/Light/High-Contrast
//     visual theme palette, standard Windows File & Folder pickers, and all five
//     companion tool windows:
//       1. Floating Always-On-Top Hotkey Cheat Card (`CheatCardController`):
//          Keeps your game's trainer shortcut keys pinned in a compact card on a
//          second monitor or beside a windowed game—updating live whenever you
//          switch games!
//       2. Classic `.NFO` & Readme Viewer (`ShowNfoViewerDialog`):
//          Renders classic IBM PC box-drawing ASCII art cleanly in a fixed-width
//          font and lets you import detected shortcut keys into your game profile
//          with a single click.
//       3. StoreScript Save-Game Patcher (`ShowStoreScriptDialog`):
//          Lets you load, edit, check, self-test, and apply `use storescript;`
//          save-game boosters with automatic backup copies before modifying a save.
//       4. Classic `.stf` StoreFile Upgrade Wizard (`ShowUpgradeWizardDialog`):
//          Finds classic StoreTrainer 1.0 & 1.1 `.stf` files inside `My StoreFiles`
//          and imports them into modern `.stfx` profiles without altering a single
//          byte of your original `.stf` files!
//       5. Save-Game Backup Manager (`ShowSaveBackupsDialog`) & About Window
//          (`ShowAboutDialog` — telling the 1998 origin story and displaying our
//          mandatory Fictitious Persons & Entities Disclaimer).
// ================================================================================

#pragma once

#include "StoreTrainerEngine.hpp"

#include <commdlg.h>
#include <dwmapi.h>
#include <uxtheme.h>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

namespace storetrainer {

// ================================================================================
// SECTION 1: Adaptive Theme Palette, Contrast Theme Detection & High-DPI Scaling
// ================================================================================

enum class AppThemeChoice : int {
    FollowSystem = 0,
    ForceLight   = 1,
    ForceDark    = 2
};

struct UiPalette {
    bool     isDark         = false;
    bool     isHighContrast = false;
    COLORREF windowBg       = RGB(243, 245, 248);
    COLORREF cardBg         = RGB(255, 255, 255);
    COLORREF headerBg       = RGB(17, 94, 89);   // Signature StoreTrainer nostalgic deep teal!
    COLORREF headerText     = RGB(255, 255, 255);
    COLORREF textPrimary    = RGB(17, 24, 39);
    COLORREF textMuted      = RGB(75, 85, 99);
    COLORREF inputBg        = RGB(255, 255, 255);
    COLORREF inputText      = RGB(17, 24, 39);
    COLORREF accentTeal     = RGB(15, 118, 110);
    COLORREF accentGold     = RGB(180, 83, 9);
    COLORREF borderSubtle   = RGB(203, 213, 225);

    HBRUSH hWindowBrush = nullptr;
    HBRUSH hCardBrush   = nullptr;
    HBRUSH hHeaderBrush = nullptr;
    HBRUSH hInputBrush  = nullptr;

    void DestroyBrushes() noexcept {
        if (hWindowBrush) { ::DeleteObject(hWindowBrush); hWindowBrush = nullptr; }
        if (hCardBrush)   { ::DeleteObject(hCardBrush);   hCardBrush   = nullptr; }
        if (hHeaderBrush) { ::DeleteObject(hHeaderBrush); hHeaderBrush = nullptr; }
        if (hInputBrush)  { ::DeleteObject(hInputBrush);  hInputBrush  = nullptr; }
    }

    void Rebuild(AppThemeChoice choice) noexcept {
        DestroyBrushes();

        // 1. Honor Windows Accessibility Contrast Themes (`SPI_GETHIGHCONTRAST`) first!
        HIGHCONTRASTW hc{};
        hc.cbSize = sizeof(hc);
        if (::SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON)) {
            isHighContrast = true;
            windowBg       = ::GetSysColor(COLOR_WINDOW);
            cardBg         = ::GetSysColor(COLOR_WINDOW);
            headerBg       = ::GetSysColor(COLOR_HIGHLIGHT);
            headerText     = ::GetSysColor(COLOR_HIGHLIGHTTEXT);
            textPrimary    = ::GetSysColor(COLOR_WINDOWTEXT);
            textMuted      = ::GetSysColor(COLOR_WINDOWTEXT);
            inputBg        = ::GetSysColor(COLOR_WINDOW);
            inputText      = ::GetSysColor(COLOR_WINDOWTEXT);
            accentTeal     = ::GetSysColor(COLOR_HIGHLIGHT);
            accentGold     = ::GetSysColor(COLOR_HIGHLIGHT);
            borderSubtle   = ::GetSysColor(COLOR_WINDOWFRAME);
            isDark         = (GetRValue(windowBg) + GetGValue(windowBg) + GetBValue(windowBg)) < 384;
        } else {
            isHighContrast = false;
            bool systemPrefersDark = false;
            DWORD lightVal = 1, cb = sizeof(lightVal);
            if (::RegGetValueW(
                    HKEY_CURRENT_USER,
                    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                    L"AppsUseLightTheme",
                    RRF_RT_REG_DWORD,
                    nullptr,
                    &lightVal,
                    &cb) == ERROR_SUCCESS) {
                systemPrefersDark = (lightVal == 0);
            }

            isDark = (choice == AppThemeChoice::ForceDark) ||
                     (choice == AppThemeChoice::FollowSystem && systemPrefersDark);

            if (isDark) {
                // Crisp Midnight Teal & Slate Dark Palette (>= 7:1 WCAG AAA text contrast)
                windowBg     = RGB(15, 23, 34);
                cardBg       = RGB(24, 35, 52);
                headerBg     = RGB(13, 79, 75);
                headerText   = RGB(248, 250, 252);
                textPrimary  = RGB(241, 245, 249);
                textMuted    = RGB(182, 194, 210);
                inputBg      = RGB(17, 26, 40);
                inputText    = RGB(248, 250, 252);
                accentTeal   = RGB(45, 212, 191);
                accentGold   = RGB(251, 191, 36);
                borderSubtle = RGB(51, 65, 85);
            } else {
                // Warm Daylight Silver & Classic Teal Palette (>= 7:1 text contrast)
                windowBg     = RGB(238, 242, 246);
                cardBg       = RGB(255, 255, 255);
                headerBg     = RGB(15, 102, 96);
                headerText   = RGB(255, 255, 255);
                textPrimary  = RGB(15, 23, 42);
                textMuted    = RGB(71, 85, 105);
                inputBg      = RGB(255, 255, 255);
                inputText    = RGB(15, 23, 42);
                accentTeal   = RGB(15, 118, 110);
                accentGold   = RGB(180, 83, 9);
                borderSubtle = RGB(203, 213, 225);
            }
        }

        hWindowBrush = ::CreateSolidBrush(windowBg);
        hCardBrush   = ::CreateSolidBrush(cardBg);
        hHeaderBrush = ::CreateSolidBrush(headerBg);
        hInputBrush  = ::CreateSolidBrush(inputBg);
    }
};

/// Scales a 96-DPI logical pixel dimension to the target window's live monitor DPI.
inline int DpiScale(HWND hwnd, int logicalPx) noexcept {
    UINT dpi = 96;
    if (hwnd && ::IsWindow(hwnd)) {
        dpi = ::GetDpiForWindow(hwnd);
    } else {
        HDC hdc = ::GetDC(nullptr);
        if (hdc) {
            dpi = static_cast<UINT>(::GetDeviceCaps(hdc, LOGPIXELSX));
            ::ReleaseDC(nullptr, hdc);
        }
    }
    return ::MulDiv(logicalPx, static_cast<int>(dpi), 96);
}

/// Applies DWM dark/light title bar chrome and dark/light scrollbar theming recursively.
inline void ApplyWindowDarkChrome(HWND hwnd, const UiPalette& pal) noexcept {
    if (!hwnd || !::IsWindow(hwnd)) return;
    const BOOL darkFlag = pal.isDark ? TRUE : FALSE;
    // Attribute `20` = `DWMWA_USE_IMMERSIVE_DARK_MODE` on modern Windows builds.
    ::DwmSetWindowAttribute(hwnd, 20, &darkFlag, sizeof(darkFlag));

    if (!pal.isHighContrast) {
        const wchar_t* themeName = pal.isDark ? L"DarkMode_Explorer" : L"Explorer";
        ::SetWindowTheme(hwnd, themeName, nullptr);
        ::EnumChildWindows(hwnd, [](HWND child, LPARAM lParam) -> BOOL {
            const bool dark = (lParam != 0);
            wchar_t cls[64]{};
            ::GetClassNameW(child, cls, 63);
            // Note: Keep standard themed Win32 `BUTTON` look on checkboxes/radios so checkmarks
            // stay crisp in both themes while styling list/edit/combo scrollbars natively!
            if (::_wcsicmp(cls, L"Button") == 0) {
                const LONG_PTR style = ::GetWindowLongPtrW(child, GWL_STYLE) & BS_TYPEMASK;
                if (style == BS_PUSHBUTTON || style == BS_DEFPUSHBUTTON) {
                    ::SetWindowTheme(child, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
                } else {
                    // For GroupBoxes, CheckBoxes, and RadioButtons in Dark Mode, disable uxtheme's
                    // hardcoded black caption ink so `WM_CTLCOLORSTATIC` paints high-contrast `#F1F5F9`!
                    ::SetWindowTheme(child, dark ? L"" : nullptr, dark ? L"" : nullptr);
                }
            } else {
                ::SetWindowTheme(child, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
            }
            return TRUE;
        }, pal.isDark ? 1 : 0);
    }
}

/// Reads UTF-16 text from any Win32 child control (`EDIT`, `COMBOBOX`, etc.) into a UTF-8 `std::string`.
inline std::string ReadControlUtf8(HWND hwndCtrl) {
    if (!hwndCtrl || !::IsWindow(hwndCtrl)) return {};
    const int len = ::GetWindowTextLengthW(hwndCtrl);
    if (len <= 0) return {};
    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    ::GetWindowTextW(hwndCtrl, buf.data(), len + 1);
    buf.resize(static_cast<std::size_t>(len));
    return rsw::rssc::plat::WideToUtf8(buf);
}

inline void SetControlUtf8(HWND hwndCtrl, std::string_view utf8Text) {
    if (!hwndCtrl || !::IsWindow(hwndCtrl)) return;
    ::SetWindowTextW(hwndCtrl, rsw::rssc::plat::Utf8ToWide(utf8Text).c_str());
}

// ================================================================================
// SECTION 2: Native File & Folder Picker Helpers (`GetOpenFileNameW` / `IFileOpenDialog`)
// ================================================================================

inline bool BrowseForExistingFile(
    HWND owner,
    const wchar_t* dialogTitle,
    const wchar_t* filterPairs, // e.g. `L"Game Executables (*.exe)\0*.exe\0All Files (*.*)\0*.*\0"`
    std::filesystem::path& outSelected)
{
    wchar_t fileBuf[MAX_PATH + 1]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = owner;
    ofn.lpstrFilter = filterPairs;
    ofn.lpstrFile   = fileBuf;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrTitle  = dialogTitle;
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!::GetOpenFileNameW(&ofn)) return false;
    outSelected = fileBuf;
    return true;
}

inline bool BrowseForDirectory(
    HWND owner,
    const wchar_t* dialogTitle,
    std::filesystem::path& outFolder)
{
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(::CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))) || !dlg) {
        return false;
    }
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(dialogTitle);

    bool ok = false;
    if (SUCCEEDED(dlg->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)) && item) {
            PWSTR rawPath = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &rawPath)) && rawPath) {
                outFolder = rawPath;
                ::CoTaskMemFree(rawPath);
                ok = true;
            }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

// ================================================================================
// SECTION 3: Floating Always-On-Top Hotkey Cheat Card (`CheatCardWindow`)
// ================================================================================

class CheatCardWindow {
public:
    void ShowOrUpdate(HWND ownerHwnd, const StoreFileProfile& profile, const UiPalette& pal) {
        palette_ = &pal;
        EnsureClassRegistered();

        if (!hwnd_ || !::IsWindow(hwnd_)) {
            const int w = DpiScale(ownerHwnd, 370);
            const int h = DpiScale(ownerHwnd, 300);
            RECT ownerRc{120, 120, 900, 640};
            if (ownerHwnd && ::IsWindow(ownerHwnd)) ::GetWindowRect(ownerHwnd, &ownerRc);

            hwnd_ = ::CreateWindowExW(
                WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
                kClassName,
                L"Pinned Shortcut Cheat Card — RaggieSoft StoreTrainer",
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
                ownerRc.right - w - DpiScale(ownerHwnd, 24),
                ownerRc.top + DpiScale(ownerHwnd, 56),
                w,
                h,
                ownerHwnd,
                nullptr,
                ::GetModuleHandleW(nullptr),
                this);
        }

        RefreshContent(profile);
        ApplyWindowDarkChrome(hwnd_, pal);
        ::ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
        ::InvalidateRect(hwnd_, nullptr, TRUE);
    }

    [[nodiscard]] HWND Handle() const noexcept { return hwnd_; }

    void RefreshIfOpen(const StoreFileProfile& profile, const UiPalette& pal) {
        if (hwnd_ && ::IsWindow(hwnd_)) {
            palette_ = &pal;
            RefreshContent(profile);
            ApplyWindowDarkChrome(hwnd_, pal);
            ::InvalidateRect(hwnd_, nullptr, TRUE);
        }
    }

    void CloseIfOpen() noexcept {
        if (hwnd_ && ::IsWindow(hwnd_)) {
            ::DestroyWindow(hwnd_);
            hwnd_ = nullptr;
        }
    }

private:
    static constexpr const wchar_t* kClassName = L"RaggieSoftStoreTrainerCheatCardWnd";
    HWND             hwnd_      = nullptr;
    HWND             lblHeader_ = nullptr;
    HWND             listView_  = nullptr;
    HFONT            fontTitle_ = nullptr;
    HFONT            fontBody_  = nullptr;
    const UiPalette* palette_   = nullptr;

    static void EnsureClassRegistered() {
        static bool sReg = false;
        if (sReg) return;
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = &CheatCardWindow::WndProc;
        wc.hInstance     = ::GetModuleHandleW(nullptr);
        wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = ::LoadIconW(wc.hInstance, MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        wc.lpszClassName = kClassName;
        ::RegisterClassExW(&wc);
        sReg = true;
    }

    void RebuildFonts() {
        if (fontTitle_) { ::DeleteObject(fontTitle_); fontTitle_ = nullptr; }
        if (fontBody_)  { ::DeleteObject(fontBody_);  fontBody_  = nullptr; }
        fontTitle_ = ::CreateFontW(-DpiScale(hwnd_, 14), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        fontBody_  = ::CreateFontW(-DpiScale(hwnd_, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        if (lblHeader_) ::SendMessageW(lblHeader_, WM_SETFONT, reinterpret_cast<WPARAM>(fontTitle_), TRUE);
        if (listView_)  ::SendMessageW(listView_,  WM_SETFONT, reinterpret_cast<WPARAM>(fontBody_),  TRUE);
    }

    void LayoutChildren() {
        if (!hwnd_) return;
        RECT rc{};
        ::GetClientRect(hwnd_, &rc);
        const int pad = DpiScale(hwnd_, 10);
        const int hdr = DpiScale(hwnd_, 26);
        if (lblHeader_) ::MoveWindow(lblHeader_, pad, pad, std::max(40L, rc.right - pad * 2), hdr, TRUE);
        if (listView_) {
            const int lvTop = pad + hdr + DpiScale(hwnd_, 6);
            const int lvW   = std::max(40L, rc.right - pad * 2);
            const int lvH   = std::max(40L, rc.bottom - lvTop - pad);
            ::MoveWindow(listView_, pad, lvTop, lvW, lvH, TRUE);
            ListView_SetColumnWidth(listView_, 0, DpiScale(hwnd_, 115));
            ListView_SetColumnWidth(listView_, 1, std::max(100, lvW - DpiScale(hwnd_, 135)));
        }
    }

    void RefreshContent(const StoreFileProfile& p) {
        if (!lblHeader_ || !listView_) return;
        const std::wstring title = L"★ " + p.DisplayTitleWide() + L" — Always-On-Top Cheat Card";
        ::SetWindowTextW(lblHeader_, title.c_str());

        if (palette_) {
            ListView_SetBkColor(listView_, palette_->inputBg);
            ListView_SetTextBkColor(listView_, palette_->inputBg);
            ListView_SetTextColor(listView_, palette_->inputText);
        }

        ListView_DeleteAllItems(listView_);
        if (p.hotkeys.empty()) {
            LVITEMW item{};
            item.mask    = LVIF_TEXT;
            item.iItem   = 0;
            wchar_t k0[] = L"(No keys yet)";
            item.pszText = k0;
            ListView_InsertItem(listView_, &item);
            wchar_t e0[] = L"Add shortcut rows or import from a trainer .NFO file";
            ListView_SetItemText(listView_, 0, 1, e0);
            return;
        }

        for (std::size_t i = 0; i < p.hotkeys.size(); ++i) {
            std::wstring wKeys   = rsw::rssc::plat::Utf8ToWide(p.hotkeys[i].keys);
            std::wstring wEffect = rsw::rssc::plat::Utf8ToWide(p.hotkeys[i].effect);
            LVITEMW item{};
            item.mask    = LVIF_TEXT;
            item.iItem   = static_cast<int>(i);
            item.pszText = wKeys.data();
            ListView_InsertItem(listView_, &item);
            ListView_SetItemText(listView_, static_cast<int>(i), 1, wEffect.data());
        }
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        auto* self = reinterpret_cast<CheatCardWindow*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<CheatCardWindow*>(cs->lpCreateParams);
            ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->hwnd_ = hwnd;
        }
        if (!self) return ::DefWindowProcW(hwnd, msg, wParam, lParam);

        switch (msg) {
            case WM_CREATE: {
                self->lblHeader_ = ::CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS | SS_NOPREFIX,
                                                     0, 0, 100, 24, hwnd, nullptr, ::GetModuleHandleW(nullptr), nullptr);
                self->listView_  = ::CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_NOSORTHEADER,
                                                     0, 0, 100, 100, hwnd, nullptr, ::GetModuleHandleW(nullptr), nullptr);
                ListView_SetExtendedListViewStyle(self->listView_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

                LVCOLUMNW col{};
                col.mask    = LVCF_TEXT | LVCF_WIDTH;
                col.cx      = 115;
                wchar_t c0[] = L"Shortcut Key";
                col.pszText = c0;
                ListView_InsertColumn(self->listView_, 0, &col);
                col.cx      = 210;
                wchar_t c1[] = L"Trainer Effect";
                col.pszText = c1;
                ListView_InsertColumn(self->listView_, 1, &col);

                self->RebuildFonts();
                self->LayoutChildren();
                return 0;
            }
            case WM_SIZE:
                self->LayoutChildren();
                return 0;
            case WM_DPICHANGED: {
                const auto* suggested = reinterpret_cast<const RECT*>(lParam);
                ::SetWindowPos(hwnd, nullptr, suggested->left, suggested->top,
                               suggested->right - suggested->left, suggested->bottom - suggested->top,
                               SWP_NOZORDER | SWP_NOACTIVATE);
                self->RebuildFonts();
                self->LayoutChildren();
                return 0;
            }
            case WM_ERASEBKGND: {
                if (self->palette_ && self->palette_->hCardBrush) {
                    RECT rc{};
                    ::GetClientRect(hwnd, &rc);
                    ::FillRect(reinterpret_cast<HDC>(wParam), &rc, self->palette_->hCardBrush);
                    return 1;
                }
                break;
            }
            case WM_CTLCOLORSTATIC: {
                if (self->palette_) {
                    HDC hdc = reinterpret_cast<HDC>(wParam);
                    ::SetTextColor(hdc, self->palette_->accentTeal);
                    ::SetBkMode(hdc, TRANSPARENT);
                    return reinterpret_cast<LRESULT>(self->palette_->hCardBrush);
                }
                break;
            }
            case WM_HELP:
                OpenStoreTrainerHelpTopic(hwnd, IDH_NFO_CHEATCARD);
                return TRUE;
            case WM_DESTROY:
                if (self->fontTitle_) { ::DeleteObject(self->fontTitle_); self->fontTitle_ = nullptr; }
                if (self->fontBody_)  { ::DeleteObject(self->fontBody_);  self->fontBody_  = nullptr; }
                self->hwnd_ = nullptr;
                return 0;
        }
        return ::DefWindowProcW(hwnd, msg, wParam, lParam);
    }
};

// ================================================================================
// SECTION 4: Classic `.NFO` ASCII Art Viewer & 1-Click Shortcut Importer Window
// ================================================================================

struct NfoDialogContext {
    StoreFileProfile*     profile         = nullptr;
    const UiPalette*      palette         = nullptr;
    std::filesystem::path nfoPath;
    std::wstring          decodedArt;
    bool                  importedHotkeys = false;
    bool                  done            = false;
    HWND                  hwnd            = nullptr;
    HWND                  lblBanner       = nullptr;
    HWND                  editArt         = nullptr;
    HWND                  btnBrowse       = nullptr;
    HWND                  btnImportKeys   = nullptr;
    HWND                  btnClose        = nullptr;
    HFONT                 fontUi          = nullptr;
    HFONT                 fontMono        = nullptr;
};

inline LRESULT CALLBACK NfoDialogWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* ctx = reinterpret_cast<NfoDialogContext*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        ctx = static_cast<NfoDialogContext*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        ctx->hwnd = hwnd;
    }
    if (!ctx) return ::DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg) {
        case WM_CREATE: {
            ctx->fontUi   = ::CreateFontW(-DpiScale(hwnd, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            ctx->fontMono = ::CreateFontW(-DpiScale(hwnd, 14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");

            const int pad = DpiScale(hwnd, 14);
            RECT rc{};
            ::GetClientRect(hwnd, &rc);
            const int w = rc.right - pad * 2;

            ctx->lblBanner = ::CreateWindowExW(
                0, L"STATIC",
                L"Classic Trainer Info & ASCII Art Reader — Displays classic IBM PC box-drawing files cleanly and spots shortcut keys automatically.",
                WS_CHILD | WS_VISIBLE, pad, pad, w, DpiScale(hwnd, 24), hwnd, nullptr, ::GetModuleHandleW(nullptr), nullptr);

            ctx->editArt = ::CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT", ctx->decodedArt.c_str(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                pad, pad + DpiScale(hwnd, 30), w, rc.bottom - DpiScale(hwnd, 94),
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4001)), ::GetModuleHandleW(nullptr), nullptr);

            const int btnY = rc.bottom - DpiScale(hwnd, 46);
            ctx->btnBrowse = ::CreateWindowExW(
                0, L"BUTTON", L"&Browse .NFO / Readme...", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                pad, btnY, DpiScale(hwnd, 185), DpiScale(hwnd, 32),
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4002)), ::GetModuleHandleW(nullptr), nullptr);

            ctx->btnImportKeys = ::CreateWindowExW(
                0, L"BUTTON", L"&Import Detected Shortcut Keys into Profile", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                pad + DpiScale(hwnd, 195), btnY, DpiScale(hwnd, 285), DpiScale(hwnd, 32),
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4003)), ::GetModuleHandleW(nullptr), nullptr);

            ctx->btnClose = ::CreateWindowExW(
                0, L"BUTTON", L"&Close", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                rc.right - pad - DpiScale(hwnd, 100), btnY, DpiScale(hwnd, 100), DpiScale(hwnd, 32),
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDCANCEL)), ::GetModuleHandleW(nullptr), nullptr);

            ::SendMessageW(ctx->lblBanner,     WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi),   TRUE);
            ::SendMessageW(ctx->editArt,       WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontMono), TRUE);
            ::SendMessageW(ctx->btnBrowse,     WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi),   TRUE);
            ::SendMessageW(ctx->btnImportKeys, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi),   TRUE);
            ::SendMessageW(ctx->btnClose,      WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi),   TRUE);
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == 4002) {
                std::filesystem::path chosen;
                if (BrowseForExistingFile(
                        hwnd,
                        L"Open Trainer Info (.NFO, FILE_ID.DIZ, or README)",
                        L"Trainer Info Files (*.nfo;*.diz;*.txt)\0*.nfo;*.diz;*.txt\0All Files (*.*)\0*.*\0",
                        chosen)) {
                    std::string err;
                    if (LoadCp437FileToWide(chosen, ctx->decodedArt, err)) {
                        ctx->nfoPath = chosen;
                        ::SetWindowTextW(ctx->editArt, ctx->decodedArt.c_str());
                        if (ctx->profile) {
                            ctx->profile->GetOrCreateActiveTrainer().nfoPath = rsw::rssc::plat::WideToUtf8(chosen.wstring());
                        }
                    }
                }
                return 0;
            }
            if (id == 4003) {
                const auto detected = ExtractHotkeysFromNfoText(ctx->decodedArt);
                if (detected.empty()) {
                    ::MessageBoxW(hwnd, L"No shortcut key rows (such as 'Numpad 1 - Unlimited Credits' or 'F1 : Shield') were spotted in this file.",
                                  L"Shortcut Key Scan", MB_ICONINFORMATION | MB_OK);
                } else if (ctx->profile) {
                    int added = 0;
                    for (const auto& hk : detected) {
                        bool exists = false;
                        for (const auto& cur : ctx->profile->hotkeys) {
                            if (rsw::rssc::plat::EqualsIgnoreCase(cur.keys, hk.keys)) { exists = true; break; }
                        }
                        if (!exists) {
                            ctx->profile->hotkeys.push_back(hk);
                            ++added;
                        }
                    }
                    ctx->importedHotkeys = (added > 0);
                    const std::wstring infoMsg = L"Imported " + std::to_wstring(added) + L" shortcut key row(s) into " +
                                                 ctx->profile->DisplayTitleWide() + L"!";
                    ::MessageBoxW(hwnd, infoMsg.c_str(), L"Shortcuts Imported", MB_ICONINFORMATION | MB_OK);
                }
                return 0;
            }
            if (id == IDCANCEL) {
                ctx->done = true;
                ::DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_ERASEBKGND:
            if (ctx->palette && ctx->palette->hWindowBrush) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                ::FillRect(reinterpret_cast<HDC>(wParam), &rc, ctx->palette->hWindowBrush);
                return 1;
            }
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT: {
            if (ctx->palette) {
                HDC hdc   = reinterpret_cast<HDC>(wParam);
                HWND ctrl = reinterpret_cast<HWND>(lParam);
                if (ctrl == ctx->editArt) {
                    ::SetTextColor(hdc, ctx->palette->isDark ? RGB(110, 231, 183) : RGB(15, 23, 42));
                    ::SetBkColor(hdc, ctx->palette->inputBg);
                    return reinterpret_cast<LRESULT>(ctx->palette->hInputBrush);
                }
                ::SetTextColor(hdc, ctx->palette->textPrimary);
                ::SetBkMode(hdc, TRANSPARENT);
                return reinterpret_cast<LRESULT>(ctx->palette->hWindowBrush);
            }
            break;
        }
        case WM_HELP:
            OpenStoreTrainerHelpTopic(hwnd, IDH_NFO_CHEATCARD);
            return TRUE;
        case WM_CLOSE:
            ctx->done = true;
            ::DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (ctx->fontUi)   { ::DeleteObject(ctx->fontUi);   ctx->fontUi   = nullptr; }
            if (ctx->fontMono) { ::DeleteObject(ctx->fontMono); ctx->fontMono = nullptr; }
            ctx->done = true;
            return 0;
    }
    return ::DefWindowProcW(hwnd, msg, wParam, lParam);
}

inline bool ShowNfoViewerDialog(
    HWND owner,
    StoreFileProfile& profile,
    const UiPalette& pal,
    const std::filesystem::path* optionalScreenshotOut = nullptr)
{
    static bool sReg = false;
    if (!sReg) {
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = &NfoDialogWndProc;
        wc.hInstance     = ::GetModuleHandleW(nullptr);
        wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = ::LoadIconW(wc.hInstance, MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        wc.lpszClassName = L"RaggieSoftStoreTrainerNfoDlg";
        ::RegisterClassExW(&wc);
        sReg = true;
    }

    NfoDialogContext ctx{};
    ctx.profile = &profile;
    ctx.palette = &pal;

    const std::string& nfoUtf8 = profile.GetOrCreateActiveTrainer().nfoPath;
    std::string err;
    if (!nfoUtf8.empty()) {
        ctx.nfoPath = std::filesystem::path(rsw::rssc::plat::Utf8ToWide(nfoUtf8));
        (void)LoadCp437FileToWide(ctx.nfoPath, ctx.decodedArt, err);
    }
    if (ctx.decodedArt.empty()) {
        ctx.decodedArt =
            L"╔══════════════════════════════════════════════════════════════════════╗\r\n"
            L"║     ★  RAGGIESOFT STORETRAINER — CLASSIC .NFO & README VIEWER  ★    ║\r\n"
            L"╠══════════════════════════════════════════════════════════════════════╣\r\n"
            L"║  Game Title : " + profile.DisplayTitleWide() + L"\r\n"
            L"║                                                                      ║\r\n"
            L"║  [Numpad 1]  -  Unlimited Campaign Credits                           ║\r\n"
            L"║  [Numpad 2]  -  Instant Reactor Recharge                             ║\r\n"
            L"║  [Numpad 3]  -  Full Squadron Hull Integrity                         ║\r\n"
            L"║  [F5]        -  Save Position Bookmark                               ║\r\n"
            L"║                                                                      ║\r\n"
            L"║  Tip: Click 'Browse .NFO / Readme...' to load any trainer info file  ║\r\n"
            L"║  or click 'Import Detected Shortcut Keys' to copy them right into    ║\r\n"
            L"║  your game profile and Floating Cheat Card!                          ║\r\n"
            L"╚══════════════════════════════════════════════════════════════════════╝\r\n";
    }

    RECT ownerRc{100, 100, 960, 700};
    if (owner && ::IsWindow(owner)) ::GetWindowRect(owner, &ownerRc);
    const int w = DpiScale(owner, 720);
    const int h = DpiScale(owner, 480);
    const int x = ownerRc.left + ((ownerRc.right - ownerRc.left) - w) / 2;
    const int y = ownerRc.top + ((ownerRc.bottom - ownerRc.top) - h) / 2;

    HWND dlg = ::CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"RaggieSoftStoreTrainerNfoDlg",
        L"Classic Trainer .NFO & Readme Viewer — RaggieSoft StoreTrainer",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h,
        owner, nullptr, ::GetModuleHandleW(nullptr), &ctx);

    ApplyWindowDarkChrome(dlg, pal);
    ::ShowWindow(dlg, SW_SHOWNORMAL);
    ::UpdateWindow(dlg);

    if (optionalScreenshotOut) {
        MSG msg{};
        while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
        CaptureWindowToPngFile(dlg, *optionalScreenshotOut);
        ::DestroyWindow(dlg);
        return false;
    }

    if (owner) ::EnableWindow(owner, FALSE);
    MSG msg{};
    while (!ctx.done && ::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!::IsDialogMessageW(dlg, &msg)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }
    if (owner) {
        ::EnableWindow(owner, TRUE);
        ::SetForegroundWindow(owner);
    }
    return ctx.importedHotkeys;
}

// ================================================================================
// SECTION 5: Built-In `StoreScript` Save-Game Patcher & Script Runner Dialog
// ================================================================================

struct StoreScriptDialogContext {
    StoreFileProfile*     profile    = nullptr;
    const UiPalette*      palette    = nullptr;
    bool                  modified   = false;
    bool                  done       = false;
    HWND                  hwnd       = nullptr;
    HWND                  editScriptPath = nullptr;
    HWND                  editSavePath   = nullptr;
    HWND                  editCode       = nullptr;
    HWND                  editOutput     = nullptr;
    HFONT                 fontUi         = nullptr;
    HFONT                 fontMono       = nullptr;
};

inline LRESULT CALLBACK StoreScriptDialogWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* ctx = reinterpret_cast<StoreScriptDialogContext*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        ctx = static_cast<StoreScriptDialogContext*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        ctx->hwnd = hwnd;
    }
    if (!ctx) return ::DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg) {
        case WM_CREATE: {
            ctx->fontUi   = ::CreateFontW(-DpiScale(hwnd, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            ctx->fontMono = ::CreateFontW(-DpiScale(hwnd, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");

            RECT rc{};
            ::GetClientRect(hwnd, &rc);
            const int pad = DpiScale(hwnd, 14);
            const int w   = rc.right - pad * 2;
            HINSTANCE hi  = ::GetModuleHandleW(nullptr);

            auto mkLabel = [&](const wchar_t* txt, int x, int y, int lw, int lh) {
                HWND h = ::CreateWindowExW(0, L"STATIC", txt, WS_CHILD | WS_VISIBLE | SS_NOPREFIX, x, y, lw, lh, hwnd, nullptr, hi, nullptr);
                ::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
                return h;
            };
            auto mkBtn = [&](const wchar_t* txt, int id, int x, int y, int bw, int bh, bool def = false) {
                HWND h = ::CreateWindowExW(0, L"BUTTON", txt, WS_CHILD | WS_VISIBLE | WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
                                           x, y, bw, bh, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hi, nullptr);
                ::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
                return h;
            };

            mkLabel(L"StoreScript Save-Game Patcher — Safely boost saved games with automatic backup copies before any change.",
                    pad, pad, w, DpiScale(hwnd, 20));

            int y = pad + DpiScale(hwnd, 26);
            mkLabel(L"Save Script (.rssc):", pad, y + DpiScale(hwnd, 4), DpiScale(hwnd, 125), DpiScale(hwnd, 20));
            ctx->editScriptPath = ::CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                                    pad + DpiScale(hwnd, 130), y, w - DpiScale(hwnd, 250), DpiScale(hwnd, 26),
                                                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4101)), hi, nullptr);
            ::SendMessageW(ctx->editScriptPath, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
            mkBtn(L"&Browse Script...", 4102, rc.right - pad - DpiScale(hwnd, 112), y, DpiScale(hwnd, 112), DpiScale(hwnd, 26));

            y += DpiScale(hwnd, 34);
            mkLabel(L"Target Save File:", pad, y + DpiScale(hwnd, 4), DpiScale(hwnd, 125), DpiScale(hwnd, 20));
            ctx->editSavePath = ::CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                                  pad + DpiScale(hwnd, 130), y, w - DpiScale(hwnd, 250), DpiScale(hwnd, 26),
                                                  hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4103)), hi, nullptr);
            ::SendMessageW(ctx->editSavePath, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
            mkBtn(L"Pick &Save File...", 4104, rc.right - pad - DpiScale(hwnd, 112), y, DpiScale(hwnd, 112), DpiScale(hwnd, 26));

            y += DpiScale(hwnd, 34);
            mkLabel(L"StoreScript Source (Runs inside the Save-File Safety Sandbox):", pad, y, w, DpiScale(hwnd, 20));
            y += DpiScale(hwnd, 20);

            const int codeH = DpiScale(hwnd, 215);
            ctx->editCode = ::CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                pad, y, w, codeH, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4105)), hi, nullptr);
            ::SendMessageW(ctx->editCode, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontMono), TRUE);

            y += codeH + DpiScale(hwnd, 8);
            mkLabel(L"Safety Check & Patch Log:", pad, y, w, DpiScale(hwnd, 18));
            y += DpiScale(hwnd, 20);

            const int outH = rc.bottom - y - DpiScale(hwnd, 54);
            ctx->editOutput = ::CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT",
                L"Ready. Click 'Check & Run Self-Tests' to verify this StoreScript, or 'Apply Save Patch' to back up and update your save file.",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                pad, y, w, std::max(DpiScale(hwnd, 56), outH),
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4106)), hi, nullptr);
            ::SendMessageW(ctx->editOutput, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontMono), TRUE);

            const int btnY = rc.bottom - DpiScale(hwnd, 42);
            mkBtn(L"&Check && Run Self-Tests", 4107, pad, btnY, DpiScale(hwnd, 185), DpiScale(hwnd, 30));
            mkBtn(L"&Save Script File",        4108, pad + DpiScale(hwnd, 195), btnY, DpiScale(hwnd, 135), DpiScale(hwnd, 30));
            mkBtn(L"&Apply Save Patch (Auto-Backup)", 4109, pad + DpiScale(hwnd, 340), btnY, DpiScale(hwnd, 235), DpiScale(hwnd, 30), true);
            mkBtn(L"C&lose", IDCANCEL, rc.right - pad - DpiScale(hwnd, 95), btnY, DpiScale(hwnd, 95), DpiScale(hwnd, 30));

            // Populate initial script & save paths from the active trainer slot.
            if (ctx->profile) {
                const TrainerEntry& trn = ctx->profile->GetOrCreateActiveTrainer();
                SetControlUtf8(ctx->editScriptPath, trn.storeScriptPath);
                SetControlUtf8(ctx->editSavePath,   trn.targetSavePath);

                std::string loadedCode;
                if (!trn.storeScriptPath.empty()) {
                    (void)rsw::rssc::plat::ReadUtf8File(
                        std::filesystem::path(rsw::rssc::plat::Utf8ToWide(trn.storeScriptPath)), loadedCode);
                }
                if (loadedCode.empty()) {
                    loadedCode =
                        "use storescript;\n\n"
                        "// Sample StoreScript Save-Game Booster for " +
                        (ctx->profile->displayName.empty() ? std::string("Your Game") : ctx->profile->displayName) + "\n"
                        "storescript.profile(\n"
                        "    id: \"sample-save-boost\",\n"
                        "    title: \"Campaign Gold & Supplies Booster\",\n"
                        "    saveGlob: \"*.json\"\n"
                        ");\n\n"
                        "fn applyPatch(bonusGold: int = 50000) -> bool {\n"
                        "    let currentGold = storescript.getJson(\"party.gold\", 0);\n"
                        "    storescript.setJson(\"party.gold\", math.clamp(currentGold + bonusGold, 0, 999999));\n"
                        "    return true;\n"
                        "}\n\n"
                        "test \"Campaign gold increases safely\" {\n"
                        "    storescript.setJson(\"party.gold\", 1500);\n"
                        "    assert(applyPatch(10000), \"Expected applyPatch to succeed\");\n"
                        "    assert(storescript.getJson(\"party.gold\", 0) == 11500, \"Gold should equal 11,500\");\n"
                        "}\n";
                }
                // Normalize `\n` -> `\r\n` for Win32 multiline `EDIT`
                std::string crlf;
                for (std::size_t i = 0; i < loadedCode.size(); ++i) {
                    if (loadedCode[i] == '\n' && (i == 0 || loadedCode[i - 1] != '\r')) crlf.push_back('\r');
                    crlf.push_back(loadedCode[i]);
                }
                SetControlUtf8(ctx->editCode, crlf);
            }
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == 4102) {
                std::filesystem::path chosen;
                if (BrowseForExistingFile(
                        hwnd,
                        L"Select StoreScript Save-Patcher (.rssc)",
                        L"StoreScript Files (*.rssc)\0*.rssc\0All Files (*.*)\0*.*\0",
                        chosen)) {
                    std::string raw;
                    if (rsw::rssc::plat::ReadUtf8File(chosen, raw)) {
                        std::string crlf;
                        for (std::size_t i = 0; i < raw.size(); ++i) {
                            if (raw[i] == '\n' && (i == 0 || raw[i - 1] != '\r')) crlf.push_back('\r');
                            crlf.push_back(raw[i]);
                        }
                        ::SetWindowTextW(ctx->editScriptPath, chosen.wstring().c_str());
                        SetControlUtf8(ctx->editCode, crlf);
                        if (ctx->profile) {
                            ctx->profile->GetOrCreateActiveTrainer().storeScriptPath = rsw::rssc::plat::WideToUtf8(chosen.wstring());
                            ctx->modified = true;
                        }
                    }
                }
                return 0;
            }
            if (id == 4104) {
                std::filesystem::path chosen;
                if (BrowseForExistingFile(
                        hwnd,
                        L"Select Saved Game File to Patch",
                        L"Saved Game Files (*.sav;*.json;*.dat;*.slot)\0*.sav;*.json;*.dat;*.slot\0All Files (*.*)\0*.*\0",
                        chosen)) {
                    ::SetWindowTextW(ctx->editSavePath, chosen.wstring().c_str());
                    if (ctx->profile) {
                        ctx->profile->GetOrCreateActiveTrainer().targetSavePath = rsw::rssc::plat::WideToUtf8(chosen.wstring());
                        ctx->modified = true;
                    }
                }
                return 0;
            }
            if (id == 4107) {
                const std::string src  = ReadControlUtf8(ctx->editCode);
                const std::string sp   = ReadControlUtf8(ctx->editScriptPath);
                const auto res = ValidateAndTestStoreScript(
                    src, sp.empty() ? std::filesystem::path{} : std::filesystem::path(rsw::rssc::plat::Utf8ToWide(sp)));
                SetControlUtf8(ctx->editOutput, res.reportLog);
                return 0;
            }
            if (id == 4108) {
                std::string sp = ReadControlUtf8(ctx->editScriptPath);
                std::filesystem::path dest;
                if (sp.empty()) {
                    wchar_t fileBuf[MAX_PATH + 1] = L"save-booster.rssc";
                    OPENFILENAMEW ofn{};
                    ofn.lStructSize = sizeof(ofn);
                    ofn.hwndOwner   = hwnd;
                    ofn.lpstrFilter = L"StoreScript Files (*.rssc)\0*.rssc\0";
                    ofn.lpstrFile   = fileBuf;
                    ofn.nMaxFile    = MAX_PATH;
                    ofn.lpstrDefExt = L"rssc";
                    ofn.Flags       = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                    if (!::GetSaveFileNameW(&ofn)) return 0;
                    dest = fileBuf;
                    ::SetWindowTextW(ctx->editScriptPath, dest.wstring().c_str());
                } else {
                    dest = std::filesystem::path(rsw::rssc::plat::Utf8ToWide(sp));
                }
                if (rsw::rssc::plat::WriteUtf8File(dest, ReadControlUtf8(ctx->editCode))) {
                    if (ctx->profile) {
                        ctx->profile->GetOrCreateActiveTrainer().storeScriptPath = rsw::rssc::plat::WideToUtf8(dest.wstring());
                        ctx->modified = true;
                    }
                    SetControlUtf8(ctx->editOutput, "Saved StoreScript file cleanly:\r\n  " + rsw::rssc::plat::WideToUtf8(dest.wstring()) + "\r\n");
                }
                return 0;
            }
            if (id == 4109) {
                const std::string src  = ReadControlUtf8(ctx->editCode);
                const std::string sp   = ReadControlUtf8(ctx->editScriptPath);
                const std::string sav  = ReadControlUtf8(ctx->editSavePath);
                if (ctx->profile) {
                    ctx->profile->GetOrCreateActiveTrainer().storeScriptPath = sp;
                    ctx->profile->GetOrCreateActiveTrainer().targetSavePath  = sav;
                    ctx->modified = true;
                }
                const auto res = ApplyStoreScriptToSaveFile(
                    src,
                    sp.empty() ? std::filesystem::path{} : std::filesystem::path(rsw::rssc::plat::Utf8ToWide(sp)),
                    std::filesystem::path(rsw::rssc::plat::Utf8ToWide(sav)));
                SetControlUtf8(ctx->editOutput, res.reportLog);
                return 0;
            }
            if (id == IDCANCEL) {
                if (ctx->profile) {
                    ctx->profile->GetOrCreateActiveTrainer().storeScriptPath = ReadControlUtf8(ctx->editScriptPath);
                    ctx->profile->GetOrCreateActiveTrainer().targetSavePath  = ReadControlUtf8(ctx->editSavePath);
                }
                ctx->done = true;
                ::DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_ERASEBKGND:
            if (ctx->palette && ctx->palette->hWindowBrush) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                ::FillRect(reinterpret_cast<HDC>(wParam), &rc, ctx->palette->hWindowBrush);
                return 1;
            }
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT: {
            if (ctx->palette) {
                HDC hdc   = reinterpret_cast<HDC>(wParam);
                HWND ctrl = reinterpret_cast<HWND>(lParam);
                if (ctrl == ctx->editCode || ctrl == ctx->editOutput || ctrl == ctx->editScriptPath || ctrl == ctx->editSavePath) {
                    ::SetTextColor(hdc, ctx->palette->inputText);
                    ::SetBkColor(hdc, ctx->palette->inputBg);
                    return reinterpret_cast<LRESULT>(ctx->palette->hInputBrush);
                }
                ::SetTextColor(hdc, ctx->palette->textPrimary);
                ::SetBkMode(hdc, TRANSPARENT);
                return reinterpret_cast<LRESULT>(ctx->palette->hWindowBrush);
            }
            break;
        }
        case WM_HELP:
            OpenStoreTrainerHelpTopic(hwnd, IDH_STORESCRIPT);
            return TRUE;
        case WM_CLOSE:
            ctx->done = true;
            ::DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (ctx->fontUi)   { ::DeleteObject(ctx->fontUi);   ctx->fontUi   = nullptr; }
            if (ctx->fontMono) { ::DeleteObject(ctx->fontMono); ctx->fontMono = nullptr; }
            ctx->done = true;
            return 0;
    }
    return ::DefWindowProcW(hwnd, msg, wParam, lParam);
}

inline bool ShowStoreScriptDialog(
    HWND owner,
    StoreFileProfile& profile,
    const UiPalette& pal,
    const std::filesystem::path* optionalScreenshotOut = nullptr)
{
    static bool sReg = false;
    if (!sReg) {
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = &StoreScriptDialogWndProc;
        wc.hInstance     = ::GetModuleHandleW(nullptr);
        wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = ::LoadIconW(wc.hInstance, MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        wc.lpszClassName = L"RaggieSoftStoreTrainerScriptDlg";
        ::RegisterClassExW(&wc);
        sReg = true;
    }

    StoreScriptDialogContext ctx{};
    ctx.profile = &profile;
    ctx.palette = &pal;

    RECT ownerRc{100, 80, 980, 720};
    if (owner && ::IsWindow(owner)) ::GetWindowRect(owner, &ownerRc);
    const int w = DpiScale(owner, 780);
    const int h = DpiScale(owner, 560);
    const int x = ownerRc.left + ((ownerRc.right - ownerRc.left) - w) / 2;
    const int y = ownerRc.top + ((ownerRc.bottom - ownerRc.top) - h) / 2;

    HWND dlg = ::CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"RaggieSoftStoreTrainerScriptDlg",
        L"StoreScript Save-Game Patcher — RaggieSoft StoreTrainer",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h,
        owner, nullptr, ::GetModuleHandleW(nullptr), &ctx);

    ApplyWindowDarkChrome(dlg, pal);
    ::ShowWindow(dlg, SW_SHOWNORMAL);
    ::UpdateWindow(dlg);

    if (optionalScreenshotOut) {
        // Trigger a live self-test run first so the screenshot shows real `[PASS]` output!
        ::SendMessageW(dlg, WM_COMMAND, MAKEWPARAM(4107, BN_CLICKED), 0);
        MSG msg{};
        while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
        CaptureWindowToPngFile(dlg, *optionalScreenshotOut);
        ::DestroyWindow(dlg);
        return false;
    }

    if (owner) ::EnableWindow(owner, FALSE);
    MSG msg{};
    while (!ctx.done && ::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!::IsDialogMessageW(dlg, &msg)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }
    if (owner) {
        ::EnableWindow(owner, TRUE);
        ::SetForegroundWindow(owner);
    }
    return ctx.modified;
}

// ================================================================================
// SECTION 6: 3-Step Classic `.stf` StoreFile Upgrade Wizard (`1.0 / 1.1 -> 2.0`)
// ================================================================================

struct UpgradeWizardContext {
    const StoreTrainerLibraryPaths* paths   = nullptr;
    const UiPalette*                palette = nullptr;
    std::filesystem::path           sourceFolder;
    std::vector<std::filesystem::path> discoveredStf;
    int                             importedCount = 0;
    bool                            done          = false;
    HWND                            hwnd          = nullptr;
    HWND                            editSrcDir    = nullptr;
    HWND                            listFiles     = nullptr;
    HWND                            lblReport     = nullptr;
    HFONT                           fontUi        = nullptr;
};

inline void RefreshUpgradeDiscovery(UpgradeWizardContext* ctx) {
    ctx->discoveredStf.clear();
    ::SendMessageW(ctx->listFiles, LB_RESETCONTENT, 0, 0);
    std::error_code ec;
    if (std::filesystem::is_directory(ctx->sourceFolder, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(ctx->sourceFolder, ec)) {
            if (!entry.is_regular_file(ec)) continue;
            if (rsw::rssc::plat::EqualsIgnoreCase(rsw::rssc::plat::WideToUtf8(entry.path().extension().wstring()), ".stf")) {
                ctx->discoveredStf.push_back(entry.path());
                ::SendMessageW(ctx->listFiles, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(entry.path().filename().wstring().c_str()));
            }
        }
    }
    const std::wstring status = ctx->discoveredStf.empty()
        ? L"Step 2: No classic .stf profiles found in this folder yet. Click 'Browse Classic Folder...' if you stored them elsewhere."
        : (L"Step 2: Found " + std::to_wstring(ctx->discoveredStf.size()) +
           L" classic .stf profile(s). Your original .stf files will remain 100% untouched!");
    ::SetWindowTextW(ctx->lblReport, status.c_str());
}

inline LRESULT CALLBACK UpgradeWizardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* ctx = reinterpret_cast<UpgradeWizardContext*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        ctx = static_cast<UpgradeWizardContext*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        ctx->hwnd = hwnd;
    }
    if (!ctx) return ::DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg) {
        case WM_CREATE: {
            ctx->fontUi = ::CreateFontW(-DpiScale(hwnd, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            RECT rc{};
            ::GetClientRect(hwnd, &rc);
            const int pad = DpiScale(hwnd, 14);
            const int w   = rc.right - pad * 2;
            HINSTANCE hi  = ::GetModuleHandleW(nullptr);

            auto mkLabel = [&](const wchar_t* t, int x, int y, int lw, int lh) {
                HWND h = ::CreateWindowExW(0, L"STATIC", t, WS_CHILD | WS_VISIBLE | SS_NOPREFIX, x, y, lw, lh, hwnd, nullptr, hi, nullptr);
                ::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
                return h;
            };
            auto mkBtn = [&](const wchar_t* t, int id, int x, int y, int bw, int bh, bool def = false) {
                HWND h = ::CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
                                           x, y, bw, bh, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hi, nullptr);
                ::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
                return h;
            };

            mkLabel(L"Step 1 — Choose Classic 'My StoreFiles' Folder (StoreTrainer 1.0 & 1.1):",
                    pad, pad, w, DpiScale(hwnd, 20));

            int y = pad + DpiScale(hwnd, 24);
            ctx->editSrcDir = ::CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", ctx->sourceFolder.wstring().c_str(),
                                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                                pad, y, w - DpiScale(hwnd, 190), DpiScale(hwnd, 26),
                                                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4201)), hi, nullptr);
            ::SendMessageW(ctx->editSrcDir, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
            mkBtn(L"&Browse Classic Folder...", 4202, rc.right - pad - DpiScale(hwnd, 180), y, DpiScale(hwnd, 180), DpiScale(hwnd, 26));

            y += DpiScale(hwnd, 36);
            ctx->lblReport = mkLabel(L"", pad, y, w, DpiScale(hwnd, 22));

            y += DpiScale(hwnd, 26);
            ctx->listFiles = ::CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                                               pad, y, w, rc.bottom - y - DpiScale(hwnd, 60),
                                               hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4203)), hi, nullptr);
            ::SendMessageW(ctx->listFiles, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);

            const int btnY = rc.bottom - DpiScale(hwnd, 44);
            mkBtn(L"Step 3 — &Upgrade All into Modern Library (Keeps .STF Intact)", 4204,
                  pad, btnY, DpiScale(hwnd, 390), DpiScale(hwnd, 32), true);
            mkBtn(L"&Close", IDCANCEL, rc.right - pad - DpiScale(hwnd, 96), btnY, DpiScale(hwnd, 96), DpiScale(hwnd, 32));

            RefreshUpgradeDiscovery(ctx);
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == 4202) {
                std::filesystem::path dir;
                if (BrowseForDirectory(hwnd, L"Select Classic My StoreFiles Folder", dir)) {
                    ctx->sourceFolder = dir;
                    ::SetWindowTextW(ctx->editSrcDir, dir.wstring().c_str());
                    RefreshUpgradeDiscovery(ctx);
                }
                return 0;
            }
            if (id == 4204) {
                ctx->sourceFolder = std::filesystem::path(rsw::rssc::plat::Utf8ToWide(ReadControlUtf8(ctx->editSrcDir)));
                RefreshUpgradeDiscovery(ctx);
                if (ctx->discoveredStf.empty()) {
                    ::MessageBoxW(hwnd, L"No classic .stf files were found in the selected folder.",
                                  L"StoreFile Upgrade Wizard", MB_ICONINFORMATION | MB_OK);
                    return 0;
                }
                int okCount = 0;
                for (const auto& stf : ctx->discoveredStf) {
                    StoreFileProfile converted{};
                    std::string err;
                    if (ImportClassicStfFile(stf, converted, err)) {
                        const auto outPath = ctx->paths->storeFilesDir / (SanitizeFileStemWide(converted.DisplayTitleWide()) + L".stfx");
                        if (SaveStfxFile(converted, outPath, err)) {
                            ++okCount;
                        }
                    }
                }
                ctx->importedCount += okCount;
                const std::wstring summary =
                    L"Upgrade Complete!\n\n"
                    L"Imported " + std::to_wstring(okCount) + L" classic StoreFile(s) into Documents\\StoreFiles.\n"
                    L"All original classic .stf files were left 100% untouched.";
                ::MessageBoxW(hwnd, summary.c_str(), L"StoreFile Upgrade Summary", MB_ICONINFORMATION | MB_OK);
                ctx->done = true;
                ::DestroyWindow(hwnd);
                return 0;
            }
            if (id == IDCANCEL) {
                ctx->done = true;
                ::DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_ERASEBKGND:
            if (ctx->palette && ctx->palette->hWindowBrush) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                ::FillRect(reinterpret_cast<HDC>(wParam), &rc, ctx->palette->hWindowBrush);
                return 1;
            }
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            if (ctx->palette) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                if (msg == WM_CTLCOLORSTATIC) {
                    ::SetTextColor(hdc, ctx->palette->textPrimary);
                    ::SetBkMode(hdc, TRANSPARENT);
                    return reinterpret_cast<LRESULT>(ctx->palette->hWindowBrush);
                }
                ::SetTextColor(hdc, ctx->palette->inputText);
                ::SetBkColor(hdc, ctx->palette->inputBg);
                return reinterpret_cast<LRESULT>(ctx->palette->hInputBrush);
            }
            break;
        }
        case WM_HELP:
            OpenStoreTrainerHelpTopic(hwnd, IDH_UPGRADE_WIZARD);
            return TRUE;
        case WM_CLOSE:
            ctx->done = true;
            ::DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (ctx->fontUi) { ::DeleteObject(ctx->fontUi); ctx->fontUi = nullptr; }
            ctx->done = true;
            return 0;
    }
    return ::DefWindowProcW(hwnd, msg, wParam, lParam);
}

inline int ShowUpgradeWizardDialog(
    HWND owner,
    const StoreTrainerLibraryPaths& paths,
    const UiPalette& pal)
{
    static bool sReg = false;
    if (!sReg) {
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = &UpgradeWizardWndProc;
        wc.hInstance     = ::GetModuleHandleW(nullptr);
        wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = ::LoadIconW(wc.hInstance, MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        wc.lpszClassName = L"RaggieSoftStoreTrainerUpgradeDlg";
        ::RegisterClassExW(&wc);
        sReg = true;
    }

    UpgradeWizardContext ctx{};
    ctx.paths        = &paths;
    ctx.palette      = &pal;
    ctx.sourceFolder = paths.classicStoreDir;

    RECT ownerRc{120, 120, 920, 640};
    if (owner && ::IsWindow(owner)) ::GetWindowRect(owner, &ownerRc);
    const int w = DpiScale(owner, 640);
    const int h = DpiScale(owner, 400);
    const int x = ownerRc.left + ((ownerRc.right - ownerRc.left) - w) / 2;
    const int y = ownerRc.top + ((ownerRc.bottom - ownerRc.top) - h) / 2;

    HWND dlg = ::CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"RaggieSoftStoreTrainerUpgradeDlg",
        L"Classic StoreFile (.STF) Upgrade Wizard — RaggieSoft StoreTrainer",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h,
        owner, nullptr, ::GetModuleHandleW(nullptr), &ctx);

    ApplyWindowDarkChrome(dlg, pal);
    ::ShowWindow(dlg, SW_SHOWNORMAL);
    ::UpdateWindow(dlg);

    if (owner) ::EnableWindow(owner, FALSE);
    MSG msg{};
    while (!ctx.done && ::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!::IsDialogMessageW(dlg, &msg)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }
    if (owner) {
        ::EnableWindow(owner, TRUE);
        ::SetForegroundWindow(owner);
    }
    return ctx.importedCount;
}

// ================================================================================
// SECTION 7: Save-Game Backup ("Trainer Insurance") Manager & About Dialog
// ================================================================================

struct SaveBackupsDialogContext {
    const StoreTrainerLibraryPaths* paths     = nullptr;
    StoreFileProfile*               profile   = nullptr;
    const UiPalette*                palette   = nullptr;
    std::vector<SaveBackupSnapshot> snapshots;
    bool                            done      = false;
    HWND                            hwnd      = nullptr;
    HWND                            listSnaps = nullptr;
    HWND                            lblStatus = nullptr;
    HFONT                           fontUi    = nullptr;
};

inline void ReloadSnapshotsList(SaveBackupsDialogContext* ctx) {
    ctx->snapshots = ListSaveBackupsForProfile(*ctx->paths, *ctx->profile);
    ::SendMessageW(ctx->listSnaps, LB_RESETCONTENT, 0, 0);
    for (const auto& s : ctx->snapshots) {
        ::SendMessageW(ctx->listSnaps, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.displayLabel.c_str()));
    }
    if (!ctx->snapshots.empty()) ::SendMessageW(ctx->listSnaps, LB_SETCURSEL, 0, 0);
}

inline LRESULT CALLBACK SaveBackupsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* ctx = reinterpret_cast<SaveBackupsDialogContext*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        ctx = static_cast<SaveBackupsDialogContext*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        ctx->hwnd = hwnd;
    }
    if (!ctx) return ::DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg) {
        case WM_CREATE: {
            ctx->fontUi = ::CreateFontW(-DpiScale(hwnd, 13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            RECT rc{};
            ::GetClientRect(hwnd, &rc);
            const int pad = DpiScale(hwnd, 14);
            const int w   = rc.right - pad * 2;
            HINSTANCE hi  = ::GetModuleHandleW(nullptr);

            const std::wstring hdr = L"Save-Game Protection (Trainer Insurance) for " + ctx->profile->DisplayTitleWide();
            HWND lbl = ::CreateWindowExW(0, L"STATIC", hdr.c_str(), WS_CHILD | WS_VISIBLE | SS_NOPREFIX, pad, pad, w, DpiScale(hwnd, 22), hwnd, nullptr, hi, nullptr);
            ::SendMessageW(lbl, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);

            ctx->listSnaps = ::CreateWindowExW(
                WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                pad, pad + DpiScale(hwnd, 28), w, rc.bottom - DpiScale(hwnd, 118),
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(4301)), hi, nullptr);
            ::SendMessageW(ctx->listSnaps, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);

            ctx->lblStatus = ::CreateWindowExW(
                0, L"STATIC", L"Select any dated backup above to restore your saved games in one click.",
                WS_CHILD | WS_VISIBLE, pad, rc.bottom - DpiScale(hwnd, 76), w, DpiScale(hwnd, 22), hwnd, nullptr, hi, nullptr);
            ::SendMessageW(ctx->lblStatus, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);

            const int btnY = rc.bottom - DpiScale(hwnd, 44);
            auto mkBtn = [&](const wchar_t* t, int id, int x, int bw, bool def = false) {
                HWND h = ::CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
                                           x, btnY, bw, DpiScale(hwnd, 32), hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hi, nullptr);
                ::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->fontUi), TRUE);
            };
            mkBtn(L"&Create Backup Now", 4302, pad, DpiScale(hwnd, 165), true);
            mkBtn(L"&Restore Selected Backup", 4303, pad + DpiScale(hwnd, 175), DpiScale(hwnd, 195));
            mkBtn(L"&Close", IDCANCEL, rc.right - pad - DpiScale(hwnd, 96), DpiScale(hwnd, 96));

            ReloadSnapshotsList(ctx);
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == 4302) {
                std::filesystem::path created;
                std::string err;
                if (!CreateSaveGameBackupZip(*ctx->paths, *ctx->profile, created, err)) {
                    ::SetWindowTextW(ctx->lblStatus, rsw::rssc::plat::Utf8ToWide(err).c_str());
                } else {
                    ReloadSnapshotsList(ctx);
                    ::SetWindowTextW(ctx->lblStatus, (L"Created snapshot: " + created.filename().wstring()).c_str());
                }
                return 0;
            }
            if (id == 4303) {
                const LRESULT sel = ::SendMessageW(ctx->listSnaps, LB_GETCURSEL, 0, 0);
                if (sel == LB_ERR || static_cast<std::size_t>(sel) >= ctx->snapshots.size()) return 0;
                if (ctx->profile->saveFolderPath.empty()) {
                    ::SetWindowTextW(ctx->lblStatus, L"Set the game's Save-Game Folder on the profile before restoring.");
                    return 0;
                }
                if (::MessageBoxW(hwnd,
                                  L"Restore the selected backup into your game's Save-Game Folder now?",
                                  L"Confirm Save Restore", MB_ICONQUESTION | MB_YESNO) == IDYES) {
                    std::string err;
                    const std::filesystem::path dst(rsw::rssc::plat::Utf8ToWide(ctx->profile->saveFolderPath));
                    if (RestoreSaveGameBackupZip(ctx->snapshots[static_cast<std::size_t>(sel)].zipPath, dst, err)) {
                        ::SetWindowTextW(ctx->lblStatus, L"Saved games restored cleanly from backup!");
                    } else {
                        ::SetWindowTextW(ctx->lblStatus, rsw::rssc::plat::Utf8ToWide(err).c_str());
                    }
                }
                return 0;
            }
            if (id == IDCANCEL) {
                ctx->done = true;
                ::DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_ERASEBKGND:
            if (ctx->palette && ctx->palette->hWindowBrush) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                ::FillRect(reinterpret_cast<HDC>(wParam), &rc, ctx->palette->hWindowBrush);
                return 1;
            }
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORLISTBOX: {
            if (ctx->palette) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                if (msg == WM_CTLCOLORSTATIC) {
                    ::SetTextColor(hdc, ctx->palette->textPrimary);
                    ::SetBkMode(hdc, TRANSPARENT);
                    return reinterpret_cast<LRESULT>(ctx->palette->hWindowBrush);
                }
                ::SetTextColor(hdc, ctx->palette->inputText);
                ::SetBkColor(hdc, ctx->palette->inputBg);
                return reinterpret_cast<LRESULT>(ctx->palette->hInputBrush);
            }
            break;
        }
        case WM_HELP:
            OpenStoreTrainerHelpTopic(hwnd, IDH_SAVE_BACKUPS);
            return TRUE;
        case WM_CLOSE:
            ctx->done = true;
            ::DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (ctx->fontUi) { ::DeleteObject(ctx->fontUi); ctx->fontUi = nullptr; }
            ctx->done = true;
            return 0;
    }
    return ::DefWindowProcW(hwnd, msg, wParam, lParam);
}

inline void ShowSaveBackupsDialog(
    HWND owner,
    const StoreTrainerLibraryPaths& paths,
    StoreFileProfile& profile,
    const UiPalette& pal)
{
    static bool sReg = false;
    if (!sReg) {
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = &SaveBackupsWndProc;
        wc.hInstance     = ::GetModuleHandleW(nullptr);
        wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon         = ::LoadIconW(wc.hInstance, MAKEINTRESOURCEW(IDI_STORETRAINER_APP));
        wc.lpszClassName = L"RaggieSoftStoreTrainerBackupsDlg";
        ::RegisterClassExW(&wc);
        sReg = true;
    }

    SaveBackupsDialogContext ctx{};
    ctx.paths   = &paths;
    ctx.profile = &profile;
    ctx.palette = &pal;

    RECT ownerRc{120, 120, 900, 620};
    if (owner && ::IsWindow(owner)) ::GetWindowRect(owner, &ownerRc);
    const int w = DpiScale(owner, 580);
    const int h = DpiScale(owner, 360);
    const int x = ownerRc.left + ((ownerRc.right - ownerRc.left) - w) / 2;
    const int y = ownerRc.top + ((ownerRc.bottom - ownerRc.top) - h) / 2;

    HWND dlg = ::CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"RaggieSoftStoreTrainerBackupsDlg",
        L"Save-Game Backup Manager — RaggieSoft StoreTrainer",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h,
        owner, nullptr, ::GetModuleHandleW(nullptr), &ctx);

    ApplyWindowDarkChrome(dlg, pal);
    ::ShowWindow(dlg, SW_SHOWNORMAL);
    ::UpdateWindow(dlg);

    if (owner) ::EnableWindow(owner, FALSE);
    MSG msg{};
    while (!ctx.done && ::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!::IsDialogMessageW(dlg, &msg)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }
    if (owner) {
        ::EnableWindow(owner, TRUE);
        ::SetForegroundWindow(owner);
    }
}

/// Displays the About RaggieSoft StoreTrainer & 1998 Origin Story dialog (including
/// the mandatory Fictitious Persons & Entities Disclaimer).
inline void ShowAboutDialog(HWND owner, bool focusOriginStory = false) {
    std::wstring body =
        L"RaggieSoft StoreTrainer — Version 2.0.0\n"
        L"Created by Michael P. Ragsdale (https://storetrainer.raggiesoft.com)\n\n"
        L"Why StoreTrainer Means So Much (1998 -> Today):\n"
        L"All the way back in 1998, StoreTrainer was the very first desktop program "
        L"Michael P. Ragsdale ever started building in Visual Basic 6.0. Although the "
        L"original 1998 source files were lost years ago, StoreTrainer 1.0 (hand-written "
        L"between 2018 and 2020 before AI tools existed) faithfully reconstructed what he "
        L"remembered from memory—and remains preserved byte-for-byte untouched forever.\n\n"
        L"Today, StoreTrainer spans three living generations: the untouched 1.0 Archive, "
        L"Classic Retro Edition 1.1 for vintage 1995–2000 gaming PCs, and this fast, "
        L"zero-runtime StoreTrainer 2.0 edition with StoreScript save boosters, save-game "
        L"backups, .NFO ASCII art viewing, and Classic 1998 Compact Mode.\n\n"
        L"Licenses: MIT License (Source Code) • CC BY-SA 4.0 (Documentation & Artwork)\n\n";
    body += kFictitiousDisclaimer;

    ::MessageBoxW(
        owner,
        body.c_str(),
        focusOriginStory
            ? L"The 1998 Story of StoreTrainer — RaggieSoft"
            : L"About RaggieSoft StoreTrainer 2.0",
        MB_ICONINFORMATION | MB_OK);
}

} // namespace storetrainer
