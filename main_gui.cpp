#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>

#include "j1_core.hpp"

#include <filesystem>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

enum ControlId {
    IDC_INPUT_EDIT = 101,
    IDC_INPUT_BROWSE,
    IDC_OUTPUT_EDIT,
    IDC_OUTPUT_BROWSE,
    IDC_REFERENCE_EDIT,
    IDC_REFERENCE_BROWSE,
    IDC_PATCH_BUTTON,
    IDC_LOG_EDIT,
};

struct AppState {
    HWND input_edit = nullptr;
    HWND output_edit = nullptr;
    HWND reference_edit = nullptr;
    HWND log_edit = nullptr;
    HWND patch_button = nullptr;
    HFONT font = nullptr;
    HFONT bold_font = nullptr;
};

int g_dpi = 96;

int S(int value) {
    return MulDiv(value, g_dpi, 96);
}

AppState* state_of(HWND hwnd) {
    return reinterpret_cast<AppState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

UINT system_dpi() {
    HDC dc = GetDC(nullptr);
    const int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(nullptr, dc);
    return dpi > 0 ? static_cast<UINT>(dpi) : 96;
}

HWND make_static(HWND parent, const wchar_t* text, int x, int y, int w, int h) {
    return CreateWindowExW(
        0, L"STATIC", text,
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        S(x), S(y), S(w), S(h), parent, nullptr,
        GetModuleHandleW(nullptr), nullptr);
}

HWND make_edit(HWND parent, int id, int x, int y, int w, int h,
               DWORD extra_style = 0) {
    return CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | extra_style,
        S(x), S(y), S(w), S(h), parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
}

HWND make_button(HWND parent, int id, const wchar_t* text, int x, int y,
                 int w, int h, bool default_button = false) {
    return CreateWindowExW(
        0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
            (default_button ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
        S(x), S(y), S(w), S(h), parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
}

void set_font(HWND control, HFONT font) {
    if (control && font) {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
}

std::wstring get_text(HWND control) {
    const int len = GetWindowTextLengthW(control);
    if (len <= 0) return {};
    std::wstring text(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(control, text.data(), len + 1);
    text.resize(wcslen(text.c_str()));
    return text;
}

std::wstring trim_path_text(std::wstring text) {
    auto is_space = [](wchar_t c) {
        return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
    };
    while (!text.empty() && is_space(text.front())) text.erase(text.begin());
    while (!text.empty() && is_space(text.back())) text.pop_back();
    if (text.size() >= 2 && text.front() == L'"' && text.back() == L'"') {
        text = text.substr(1, text.size() - 2);
        while (!text.empty() && is_space(text.front())) text.erase(text.begin());
        while (!text.empty() && is_space(text.back())) text.pop_back();
    }
    return text;
}

void set_log_message(HWND log_edit, const std::wstring& text) {
    SetWindowTextW(log_edit, text.c_str());
    const int len = GetWindowTextLengthW(log_edit);
    SendMessageW(log_edit, EM_SETSEL, static_cast<WPARAM>(len), static_cast<LPARAM>(len));
    SendMessageW(log_edit, EM_SCROLLCARET, 0, 0);
}

bool browse_open(HWND owner, std::wstring& path, const wchar_t* title) {
    wchar_t buffer[32768] = {0};
    if (!path.empty()) {
        wcsncpy_s(buffer, path.c_str(), _TRUNCATE);
    }
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Nikon firmware (*.bin;*.BIN)\0*.bin;*.BIN\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = static_cast<DWORD>(std::size(buffer));
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return false;
    path = buffer;
    return true;
}

bool browse_save(HWND owner, std::wstring& path, const wchar_t* title,
                 const std::wstring& default_name) {
    wchar_t buffer[32768] = {0};
    if (!path.empty()) {
        wcsncpy_s(buffer, path.c_str(), _TRUNCATE);
    } else if (!default_name.empty()) {
        wcsncpy_s(buffer, default_name.c_str(), _TRUNCATE);
    }
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Nikon firmware (*.bin;*.BIN)\0*.bin;*.BIN\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = static_cast<DWORD>(std::size(buffer));
    ofn.lpstrTitle = title;
    ofn.lpstrDefExt = L"BIN";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn)) return false;
    path = buffer;
    return true;
}

void set_controls_enabled(AppState* state, bool enabled) {
    EnableWindow(state->input_edit, enabled);
    EnableWindow(state->output_edit, enabled);
    EnableWindow(state->reference_edit, enabled);
    EnableWindow(state->patch_button, enabled);
    for (int id : {IDC_INPUT_BROWSE, IDC_OUTPUT_BROWSE, IDC_REFERENCE_BROWSE}) {
        EnableWindow(GetDlgItem(GetParent(state->input_edit), id), enabled);
    }
}

void run_patch(HWND hwnd, AppState* state) {
    const std::wstring input_text = trim_path_text(get_text(state->input_edit));
    const std::wstring output_text = trim_path_text(get_text(state->output_edit));
    const std::wstring reference_text = trim_path_text(get_text(state->reference_edit));

    if (input_text.empty() || output_text.empty()) {
        MessageBoxW(hwnd,
                    L"Please choose both an input firmware file and an output file.",
                    L"Nikon 1 J1 Firmware Patcher", MB_OK | MB_ICONWARNING);
        return;
    }

    std::optional<std::filesystem::path> reference;
    if (!reference_text.empty()) {
        reference = std::filesystem::path(reference_text);
    }

    set_controls_enabled(state, false);
    set_log_message(state->log_edit, L"Processing...");
    const HCURSOR old_cursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));

    const j1::PatchResult result = j1::patch_firmware(
        std::filesystem::path(input_text),
        std::filesystem::path(output_text),
        reference);

    SetCursor(old_cursor);
    set_controls_enabled(state, true);

    std::wostringstream log_text;
    for (size_t i = 0; i < result.log.size(); ++i) {
        if (i) log_text << L"\r\n";
        log_text << result.log[i];
    }
    if (!result.ok) {
        if (!result.log.empty()) log_text << L"\r\n\r\n";
        log_text << L"ERROR: " << result.error;
        set_log_message(state->log_edit, log_text.str());
        MessageBoxW(hwnd, result.error.c_str(),
                    L"Firmware patching failed", MB_OK | MB_ICONERROR);
        return;
    }

    if (!result.log.empty()) log_text << L"\r\n";
    log_text << L"Success.";
    set_log_message(state->log_edit, log_text.str());

    std::wostringstream msg;
    msg << L"Firmware patched successfully.\n\n"
        << L"Output: " << output_text << L"\n"
        << L"Size: " << result.output_size << L" bytes\n"
        << L"SHA-256: " << j1::from_utf8(result.output_sha256) << L"\n";
    if (result.matched_reference) {
        msg << L"Reference: byte-identical match\n";
    } else {
        msg << L"Self-check: matches known-good J1_0145 build\n";
    }
    msg << L"\nExperimental firmware. Flash at your own risk.";
    MessageBoxW(hwnd, msg.str().c_str(),
                L"Nikon 1 J1 Firmware Patcher", MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        auto* state = new AppState();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(state));

        HDC dc = GetDC(hwnd);
        const int dpi_y = dc ? GetDeviceCaps(dc, LOGPIXELSY) : g_dpi;
        if (dc) ReleaseDC(hwnd, dc);

        LOGFONTW lf{};
        lf.lfHeight = -MulDiv(9, dpi_y > 0 ? dpi_y : g_dpi, 72);
        lf.lfWeight = FW_NORMAL;
        lf.lfCharSet = DEFAULT_CHARSET;
        wcscpy_s(lf.lfFaceName, L"Segoe UI");
        state->font = CreateFontIndirectW(&lf);
        lf.lfWeight = FW_SEMIBOLD;
        state->bold_font = CreateFontIndirectW(&lf);

        HWND label_input = make_static(hwnd, L"Official Nikon 1 J1 v1.40 firmware (J1_0140.bin):", 16, 14, 720, 18);
        state->input_edit = make_edit(hwnd, IDC_INPUT_EDIT, 16, 34, 632, 24);
        HWND browse_input = make_button(hwnd, IDC_INPUT_BROWSE, L"Browse...", 656, 34, 88, 24);

        HWND label_output = make_static(hwnd, L"Output patched firmware (v1.45.00):", 16, 68, 720, 18);
        state->output_edit = make_edit(hwnd, IDC_OUTPUT_EDIT, 16, 88, 632, 24);
        HWND browse_output = make_button(hwnd, IDC_OUTPUT_BROWSE, L"Browse...", 656, 88, 88, 24);

        HWND label_ref = make_static(hwnd, L"Optional reference firmware for byte-for-byte comparison:", 16, 122, 720, 18);
        state->reference_edit = make_edit(hwnd, IDC_REFERENCE_EDIT, 16, 142, 632, 24);
        HWND browse_ref = make_button(hwnd, IDC_REFERENCE_BROWSE, L"Browse...", 656, 142, 88, 24);

        HWND note1 = make_static(hwnd, L"The input must be the exact official J1 v1.40 J1_0140.bin.", 16, 180, 728, 18);
        HWND note2 = make_static(hwnd, L"SHA-256: ec9720657ae05313fea5adc887cd7f2de4376ee1e7813f8d239eb3dbf357d009", 16, 198, 728, 18);
        HWND note3 = make_static(hwnd, L"All checks run before output is written. Experimental firmware - flash at your own risk.", 16, 216, 728, 18);

        state->patch_button = make_button(hwnd, IDC_PATCH_BUTTON, L"Patch Firmware", 16, 246, 170, 32, true);
        HWND log_label = make_static(hwnd, L"Log:", 16, 288, 728, 18);
        state->log_edit = make_edit(hwnd, IDC_LOG_EDIT, 16, 308, 728, 276,
                                    ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL);

        for (HWND control : {label_input, state->input_edit, browse_input,
                             label_output, state->output_edit, browse_output,
                             label_ref, state->reference_edit, browse_ref,
                             note1, note2, note3, log_label, state->log_edit}) {
            set_font(control, state->font);
        }
        set_font(state->patch_button, state->bold_font);
        return 0;
    }
    case WM_COMMAND: {
        AppState* state = state_of(hwnd);
        if (!state) return 0;
        const int id = LOWORD(wParam);
        if (HIWORD(wParam) == BN_CLICKED) {
            if (id == IDC_INPUT_BROWSE) {
                std::wstring path = trim_path_text(get_text(state->input_edit));
                if (browse_open(hwnd, path, L"Select official Nikon 1 J1 v1.40 firmware")) {
                    SetWindowTextW(state->input_edit, path.c_str());
                    if (trim_path_text(get_text(state->output_edit)).empty()) {
                        std::error_code ec;
                        auto parent = std::filesystem::path(path).parent_path();
                        auto suggested = parent / L"J1_0145_patched.BIN";
                        (void)ec;
                        SetWindowTextW(state->output_edit, suggested.c_str());
                    }
                }
                return 0;
            }
            if (id == IDC_OUTPUT_BROWSE) {
                std::wstring path = trim_path_text(get_text(state->output_edit));
                std::wstring default_name = L"J1_0145_patched.BIN";
                const std::wstring input_text = trim_path_text(get_text(state->input_edit));
                if (!input_text.empty()) {
                    default_name = (std::filesystem::path(input_text).parent_path() /
                                    L"J1_0145_patched.BIN").wstring();
                }
                if (browse_save(hwnd, path, L"Save patched firmware as", default_name)) {
                    SetWindowTextW(state->output_edit, path.c_str());
                }
                return 0;
            }
            if (id == IDC_REFERENCE_BROWSE) {
                std::wstring path = trim_path_text(get_text(state->reference_edit));
                if (browse_open(hwnd, path, L"Select reference firmware")) {
                    SetWindowTextW(state->reference_edit, path.c_str());
                }
                return 0;
            }
            if (id == IDC_PATCH_BUTTON) {
                run_patch(hwnd, state);
                return 0;
            }
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        AppState* state = state_of(hwnd);
        HWND control = reinterpret_cast<HWND>(lParam);
        if (state && control == state->log_edit) {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
            SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
            return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
        }
        break;
    }
    case WM_NCDESTROY: {
        AppState* state = state_of(hwnd);
        if (state) {
            if (state->font) DeleteObject(state->font);
            if (state->bold_font) DeleteObject(state->bold_font);
            delete state;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    g_dpi = static_cast<int>(system_dpi());

    InitCommonControls();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"NikonJ1FirmwarePatcher";
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(nullptr, L"Failed to register application window class.",
                    L"Nikon 1 J1 Firmware Patcher", MB_OK | MB_ICONERROR);
        return 1;
    }

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{0, 0, S(760), S(600)};
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName,
        L"Nikon 1 J1 Firmware Patcher - v1.45.00",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        MessageBoxW(nullptr, L"Failed to create application window.",
                    L"Nikon 1 J1 Firmware Patcher", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
