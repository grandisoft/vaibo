// Vaibo - Scheduled Visit Helper (Win64)
// Visits a URL immediately on start, then waits a random number of seconds
// (configurable, default 1~300) before visiting again. Settings persist to Vaibo.ini.
// UI supports Simplified Chinese and English.

#include <windows.h>
#include <wininet.h>
#include <shellapi.h>
#include <shlobj.h>

#include "resource.h"

#include <string>
#include <queue>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cstring>

#ifndef MAKEINTRESOURCEW
#define MAKEINTRESOURCEW(i) ((LPCWSTR)((ULONG_PTR)((WORD)(i))))
#endif

// ---------- control IDs ----------
#define ID_URL_EDIT         1001
#define ID_MIN_EDIT         1002
#define ID_MAX_EDIT         1003
#define ID_CHK_AUTOVISIT    1004
#define ID_BTN_SAVE         1005
#define ID_BTN_START        1006
#define ID_BTN_STOP         1007
#define ID_BTN_TEST         1008
#define ID_BTN_CLEAR        1009
#define ID_LOG_EDIT         1010
#define ID_STATUS           1011
#define ID_COUNTDOWN        1012
#define ID_CHK_MINTRAY      1013
#define ID_CHK_RUNATBOOT    1014
#define ID_CHK_STARTMIN     1015
#define ID_BTN_ABOUT        1016
#define ID_LBL_URL          1017
#define ID_LBL_INTERVAL     1018
#define ID_TIP_INTERVAL     1019
#define ID_LBL_CONFIG       1020
#define ID_GRP_STATUS       1021
#define ID_LBL_LANG         1022
#define ID_CMB_LANG         1023

#define ID_TIMER            1
#define WM_TRAYICON         (WM_APP + 1)

#define ID_TRAY_SHOW        2001
#define ID_TRAY_START       2002
#define ID_TRAY_STOP        2003
#define ID_TRAY_ABOUT       2004
#define ID_TRAY_EXIT        2005

// ---------- localization ----------
enum StrId {
    S_TITLE, S_LBL_URL, S_LBL_INTERVAL, S_TIP_INTERVAL,
    S_BTN_SAVE, S_BTN_START, S_BTN_STOP, S_BTN_TEST, S_BTN_CLEAR, S_BTN_ABOUT,
    S_CHK_AUTOVISIT, S_CHK_MINTRAY, S_CHK_RUNATBOOT, S_CHK_STARTMIN,
    S_LBL_CONFIG, S_LBL_LANG, S_GRP_STATUS,
    S_STATUS_STOPPED, S_STATUS_RUNNING, S_STATUS_VISITING,
    S_NEXT_NONE, S_NEXT_VISITING, S_NEXT_SOON, S_NEXT_PREFIX, S_NEXT_SUFFIX,
    S_VISITS_PREFIX, S_VISITS_SUFFIX,
    S_LANG_ZH, S_LANG_EN,
    S_STARTED, S_BOOT_LAUNCH, S_AUTOVISIT_ON, S_SAVED, S_REG_WARN,
    S_START_LOG, S_WAIT_LOG, S_WAIT_SUFFIX,
    S_OK_LOG, S_FAIL_LOG, S_TEST_OK, S_TEST_FAIL, S_STOPPED_LOG,
    S_ERR_THREAD, S_ERR_TESTTHREAD, S_ERR_EMPTY_URL, S_ERR_INTERNETOPEN, S_ERR_CODE,
    S_MSG_EMPTY_URL, S_MSG_TITLE_ERR, S_MSG_INTERVAL,
    S_ERR_WNDCLASS, S_ERR_WNDCREATE, S_ERR_TITLE,
    S_TRAY_TIP, S_TRAY_SHOW, S_TRAY_START, S_TRAY_STOP, S_TRAY_ABOUT, S_TRAY_EXIT,
    S_ABOUT_NAME, S_ABOUT_VER, S_ABOUT_DESC, S_ABOUT_CFG, S_LANG_CHANGED,
    S_COUNT
};

struct LocEntry { const wchar_t* zh; const wchar_t* en; };

static const LocEntry g_strings[S_COUNT] = {
    {L"Vaibo - 定时访问助手 (Win64)",                 L"Vaibo - Scheduled Visit Helper (Win64)"},
    {L"网址 (URL)：",                                  L"URL:"},
    {L"随机间隔 (秒)：",                               L"Random Interval (s):"},
    {L"每次访问后随机等待该范围内的秒数（默认 1~300）", L"Wait a random number of seconds in this range after each visit (default 1-300)"},
    {L"保存设置",                                      L"Save Settings"},
    {L"▶ 开始",                                        L"▶ Start"},
    {L"■ 停止",                                        L"■ Stop"},
    {L"测试访问一次",                                  L"Test Once"},
    {L"清空日志",                                      L"Clear Log"},
    {L"关于",                                          L"About"},
    {L"启动时自动开始访问",                            L"Auto-start visiting on launch"},
    {L"关闭/最小化时隐藏到托盘",                       L"Hide to tray on close/minimize"},
    {L"开机自启",                                      L"Run at Windows startup"},
    {L"开机自启时最小化到托盘",                        L"Start minimized to tray at boot"},
    {L"配置文件：",                                    L"Config file:"},
    {L"语言：",                                        L"Language:"},
    {L"运行状态",                                      L"Status"},
    {L"状态：已停止",                                  L"Status: Stopped"},
    {L"状态：运行中",                                  L"Status: Running"},
    {L"状态：运行中（正在访问…）",                     L"Status: Running (visiting...)"},
    {L"下次访问：--",                                  L"Next visit: --"},
    {L"下次访问：正在访问中…",                         L"Next visit: visiting now..."},
    {L"下次访问：即将开始…",                           L"Next visit: starting soon..."},
    {L"下次访问：",                                    L"Next visit: "},
    {L" 秒",                                           L" s"},
    {L"      已访问：",                                L"      Visits: "},
    {L" 次",                                           L""},
    {L"简体中文",                                      L"简体中文"},
    {L"English",                                       L"English"},
    {L"Vaibo 已启动。配置文件：",                       L"Vaibo started. Config file: "},
    {L"检测到开机自启启动。",                          L"Launched at Windows startup."},
    {L"已启用“启动时自动开始访问”。",                  L"Auto-start visiting is enabled."},
    {L"设置已保存到：",                                L"Settings saved to: "},
    {L"警告：无法更新开机自启注册表项，请检查用户权限。", L"Warning: could not update the startup registry entry. Check permissions."},
    {L"开始运行，立即访问一次…",                       L"Started. Visiting once immediately..."},
    {L"等待 ",                                         L"Waiting "},
    {L" 秒后进行下一次访问…",                          L" seconds before the next visit..."},
    {L"[成功] HTTP ",                                  L"[OK] HTTP "},
    {L"[失败] ",                                       L"[Failed] "},
    {L"[测试成功] HTTP ",                              L"[Test OK] HTTP "},
    {L"[测试失败] ",                                   L"[Test failed] "},
    {L"已停止。",                                      L"Stopped."},
    {L"错误：无法创建工作线程。",                      L"Error: could not create worker thread."},
    {L"错误：无法创建测试线程。",                      L"Error: could not create test thread."},
    {L"网址为空",                                      L"URL is empty"},
    {L"InternetOpen 失败，错误码 ",                    L"InternetOpen failed, error code "},
    {L"错误码 ",                                       L"Error code "},
    {L"网址不能为空。",                                L"URL cannot be empty."},
    {L"Vaibo - 设置错误",                              L"Vaibo - Settings error"},
    {L"间隔必须是 1~86400 之间的整数，且最小值不能大于最大值。", L"Interval must be an integer from 1 to 86400, and minimum cannot exceed maximum."},
    {L"窗口类注册失败。",                              L"Failed to register window class."},
    {L"窗口创建失败。",                                L"Failed to create window."},
    {L"Vaibo - 错误",                                  L"Vaibo - Error"},
    {L"Vaibo - 定时访问助手",                          L"Vaibo - Scheduled Visit Helper"},
    {L"显示主窗口",                                    L"Show Main Window"},
    {L"开始访问",                                      L"Start Visiting"},
    {L"停止访问",                                      L"Stop Visiting"},
    {L"关于 Vaibo",                                    L"About Vaibo"},
    {L"退出",                                          L"Exit"},
    {L"Vaibo - 定时访问助手",                          L"Vaibo - Scheduled Visit Helper"},
    {L"版本 2.0  (Win64)",                             L"Version 2.0  (Win64)"},
    {L"启动后立即访问网址，之后按随机间隔持续访问。",  L"Visits the URL immediately on start, then repeats at random intervals."},
    {L"配置文件：",                                    L"Config file: "},
    {L"语言已切换。",                                  L"Language switched."}
};

static_assert(sizeof(g_strings) / sizeof(g_strings[0]) == S_COUNT, "Localization table size mismatch");

// ---------- globals ----------
static HINSTANCE g_hInst = nullptr;
static HWND      g_hWnd = nullptr;
static HFONT     g_font = nullptr;
static bool      g_bootLaunch = false;
static int       g_lang = 0;              // 0 = 中文, 1 = English
static bool      g_langExplicit = false;  // false = 跟随系统，未写入 ini
static std::wstring g_configPath;

static HWND g_hUrl = nullptr, g_hMin = nullptr, g_hMax = nullptr;
static HWND g_hLog = nullptr, g_hStatus = nullptr, g_hCountdown = nullptr, g_hPathText = nullptr;
static HWND g_hChkAutoVisit = nullptr, g_hChkMinTray = nullptr;
static HWND g_hChkRunAtBoot = nullptr, g_hChkStartMin = nullptr;
static HWND g_hBtnStart = nullptr, g_hBtnStop = nullptr, g_hBtnTest = nullptr;
static HWND g_hLangCombo = nullptr;

static std::mutex   g_cfgMutex;
static std::wstring g_url = L"https://www.example.com";
static int          g_minDelay = 1;
static int          g_maxDelay = 300;
static bool         g_autoVisit = false;
static bool         g_minimizeToTray = false;
static bool         g_runAtBoot = false;
static bool         g_startMinAtBoot = false;

static std::atomic<bool> g_running{false};
static std::atomic<bool> g_busy{false};
static std::atomic<bool> g_testRunning{false};
static std::atomic<int>  g_countdown{0};
static std::atomic<int>  g_visitCount{0};
static HANDLE g_stopEvent = nullptr;
static HANDLE g_workerThread = nullptr;

static std::mutex               g_logMutex;
static std::queue<std::wstring> g_logQueue;

static NOTIFYICONDATAW g_nid = {};
static bool g_trayAdded = false;

// ---------- helpers ----------
static const wchar_t* T(StrId id) { return g_lang == 1 ? g_strings[id].en : g_strings[id].zh; }

static std::wstring Trim(const std::wstring& s)
{
    size_t b = s.find_first_not_of(L" \t\r\n");
    if (b == std::wstring::npos) return L"";
    size_t e = s.find_last_not_of(L" \t\r\n");
    return s.substr(b, e - b + 1);
}

static void AddLog(const std::wstring& text)
{
    std::lock_guard<std::mutex> lk(g_logMutex);
    g_logQueue.push(text);
}

static void ClearLogQueue()
{
    std::lock_guard<std::mutex> lk(g_logMutex);
    while (!g_logQueue.empty()) g_logQueue.pop();
}

static HWND CreateCtl(HWND parent, const wchar_t* cls, const wchar_t* text,
                      int x, int y, int w, int h, DWORD style, int id = 0,
                      DWORD ex = 0)
{
    HWND c = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style,
                             x, y, w, h, parent, (HMENU)(INT_PTR)id, g_hInst, nullptr);
    if (c && g_font) SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    return c;
}

static std::wstring GetExePath()
{
    wchar_t buf[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return buf;
}

static std::wstring GetConfigPath()
{
    std::wstring dir = GetExePath();
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) dir.resize(pos);
    else dir = L".";

    std::wstring candidate = dir + L"\\Vaibo.ini";
    HANDLE h = CreateFileW(candidate.c_str(), GENERIC_WRITE, 0, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); return candidate; }

    wchar_t appdata[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appdata)))
    {
        std::wstring folder = std::wstring(appdata) + L"\\Vaibo";
        CreateDirectoryW(folder.c_str(), nullptr);
        return folder + L"\\Vaibo.ini";
    }
    return candidate;
}

// ---------- startup registry ----------
static const wchar_t* RUN_KEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

static bool SetRunAtBoot(bool enable)
{
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS)
        return false;

    bool ok = false;
    if (enable)
    {
        std::wstring cmd = L"\"" + GetExePath() + L"\" /boot";
        ok = RegSetValueExW(hKey, L"Vaibo", 0, REG_SZ,
                            (const BYTE*)cmd.c_str(),
                            (DWORD)((cmd.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    }
    else
    {
        ok = RegDeleteValueW(hKey, L"Vaibo") == ERROR_SUCCESS;
    }
    RegCloseKey(hKey);
    return ok;
}

static bool IsRunAtBootEnabled()
{
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS)
        return false;
    wchar_t buf[2048] = {0};
    DWORD len = sizeof(buf);
    LONG r = RegQueryValueExW(hKey, L"Vaibo", nullptr, nullptr, (BYTE*)buf, &len);
    RegCloseKey(hKey);
    return r == ERROR_SUCCESS;
}

// ---------- config ----------
// No saved choice -> follow the system UI language. Any Chinese locale
// (including Traditional Chinese) maps to the Chinese UI; anything else -> English.
static int DetectSystemLanguage()
{
    LANGID lang = GetUserDefaultUILanguage();
    if (lang == 0) lang = LANGIDFROMLCID(GetUserDefaultLCID());
    return (PRIMARYLANGID(lang) == LANG_CHINESE) ? 0 : 1;
}

static void LoadConfig()
{
    wchar_t buf[2048] = {0};
    GetPrivateProfileStringW(L"Settings", L"Url", L"https://www.example.com",
                             buf, 2048, g_configPath.c_str());
    int mn = GetPrivateProfileIntW(L"Settings", L"MinDelay", 1, g_configPath.c_str());
    int mx = GetPrivateProfileIntW(L"Settings", L"MaxDelay", 300, g_configPath.c_str());
    int av = GetPrivateProfileIntW(L"Settings", L"AutoVisit", 0, g_configPath.c_str());
    int mt = GetPrivateProfileIntW(L"Settings", L"MinimizeToTray", 0, g_configPath.c_str());
    int rb = GetPrivateProfileIntW(L"Settings", L"RunAtBoot", 0, g_configPath.c_str());
    int sm = GetPrivateProfileIntW(L"Settings", L"StartMinAtBoot", 0, g_configPath.c_str());
    wchar_t langBuf[32] = {0};
    GetPrivateProfileStringW(L"Settings", L"Language", L"",
                             langBuf, 32, g_configPath.c_str());
    std::wstring langVal = Trim(langBuf);

    if (mn < 1 || mn > 86400) mn = 1;
    if (mx < 1 || mx > 86400) mx = 300;
    if (mn > mx) std::swap(mn, mx);

    if (langVal == L"0" || langVal == L"1") {
        g_lang = (langVal == L"1") ? 1 : 0;
        g_langExplicit = true;
    } else {
        g_lang = DetectSystemLanguage();
        g_langExplicit = false;
    }

    std::lock_guard<std::mutex> lk(g_cfgMutex);
    g_url = Trim(buf);
    if (g_url.empty()) g_url = L"https://www.example.com";
    g_minDelay = mn;
    g_maxDelay = mx;
    g_autoVisit = (av != 0);
    g_minimizeToTray = (mt != 0);
    g_runAtBoot = (rb != 0) || IsRunAtBootEnabled();
    g_startMinAtBoot = (sm != 0);
}

static bool SaveConfig(bool showMessage)
{
    wchar_t ubuf[2048] = {0};
    GetWindowTextW(g_hUrl, ubuf, 2048);
    std::wstring url = Trim(ubuf);

    BOOL bMin = FALSE, bMax = FALSE;
    UINT mn = GetDlgItemInt(g_hWnd, ID_MIN_EDIT, &bMin, FALSE);
    UINT mx = GetDlgItemInt(g_hWnd, ID_MAX_EDIT, &bMax, FALSE);

    if (url.empty()) {
        MessageBoxW(g_hWnd, T(S_MSG_EMPTY_URL), T(S_MSG_TITLE_ERR), MB_OK | MB_ICONWARNING);
        return false;
    }
    if (!bMin || !bMax || mn < 1 || mn > 86400 || mx < 1 || mx > 86400 || mn > mx) {
        MessageBoxW(g_hWnd, T(S_MSG_INTERVAL), T(S_MSG_TITLE_ERR), MB_OK | MB_ICONWARNING);
        return false;
    }

    bool av = IsDlgButtonChecked(g_hWnd, ID_CHK_AUTOVISIT) == BST_CHECKED;
    bool mt = IsDlgButtonChecked(g_hWnd, ID_CHK_MINTRAY) == BST_CHECKED;
    bool rb = IsDlgButtonChecked(g_hWnd, ID_CHK_RUNATBOOT) == BST_CHECKED;
    bool sm = IsDlgButtonChecked(g_hWnd, ID_CHK_STARTMIN) == BST_CHECKED;
    if (sm && !rb) {
        sm = false;
        CheckDlgButton(g_hWnd, ID_CHK_STARTMIN, BST_UNCHECKED);
    }
    int lang = (int)SendMessageW(g_hLangCombo, CB_GETCURSEL, 0, 0);
    if (lang != 0 && lang != 1) lang = g_lang;
    g_lang = lang;

    bool regOk = SetRunAtBoot(rb);

    WritePrivateProfileStringW(L"Settings", L"Url", url.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"MinDelay", std::to_wstring(mn).c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"MaxDelay", std::to_wstring(mx).c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"AutoVisit", av ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"MinimizeToTray", mt ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"RunAtBoot", rb ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"StartMinAtBoot", sm ? L"1" : L"0", g_configPath.c_str());
    // Auto-detected language is not persisted, so it keeps following the system.
    if (g_langExplicit)
        WritePrivateProfileStringW(L"Settings", L"Language", g_lang == 1 ? L"1" : L"0", g_configPath.c_str());

    {
        std::lock_guard<std::mutex> lk(g_cfgMutex);
        g_url = url;
        g_minDelay = (int)mn;
        g_maxDelay = (int)mx;
        g_autoVisit = av;
        g_minimizeToTray = mt;
        g_runAtBoot = rb;
        g_startMinAtBoot = sm;
    }

    if (showMessage) AddLog(std::wstring(T(S_SAVED)) + g_configPath);
    if (!regOk) AddLog(T(S_REG_WARN));
    return true;
}

// ---------- HTTP ----------
// Chrome-like identity so visited sites see a normal browser request.
static const wchar_t* CHROME_UA_W =
    L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    L"(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

static const wchar_t* CHROME_HEADERS =
    L"User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    L"(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36\r\n"
    L"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,*/*;q=0.8\r\n"
    L"Accept-Language: zh-CN,zh;q=0.9,en;q=0.8\r\n";

static bool DoVisit(std::wstring url, std::wstring& out)
{
    if (url.empty()) { out = T(S_ERR_EMPTY_URL); return false; }
    if (url.find(L"http://") != 0 && url.find(L"https://") != 0)
        url = L"http://" + url;

    HINTERNET hInt = InternetOpenW(CHROME_UA_W,
                                   INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
    if (!hInt) { out = std::wstring(T(S_ERR_INTERNETOPEN)) + std::to_wstring(GetLastError()); return false; }

    DWORD to = 12000;
    InternetSetOptionW(hInt, INTERNET_OPTION_CONNECT_TIMEOUT, &to, sizeof(to));
    InternetSetOptionW(hInt, INTERNET_OPTION_RECEIVE_TIMEOUT, &to, sizeof(to));
    InternetSetOptionW(hInt, INTERNET_OPTION_SEND_TIMEOUT, &to, sizeof(to));

    HINTERNET hUrl = InternetOpenUrlW(hInt, url.c_str(), CHROME_HEADERS,
                                      (DWORD)wcslen(CHROME_HEADERS),
                                      INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE |
                                      INTERNET_FLAG_PRAGMA_NOCACHE, 0);
    if (!hUrl) {
        DWORD err = GetLastError();
        out = std::wstring(T(S_ERR_CODE)) + std::to_wstring(err);
        InternetCloseHandle(hInt);
        return false;
    }

    DWORD status = 0, len = sizeof(status);
    if (!HttpQueryInfoW(hUrl, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
                        &status, &len, nullptr)) status = 0;

    char buf[2048];
    DWORD read = 0;
    InternetReadFile(hUrl, buf, sizeof(buf), &read);

    InternetCloseHandle(hUrl);
    InternetCloseHandle(hInt);

    out = std::to_wstring(status) + L" / " + std::to_wstring(read) + L" bytes";
    return status >= 200 && status < 400;
}

// ---------- worker threads ----------
static DWORD WINAPI WorkerThread(LPVOID)
{
    srand((unsigned)time(nullptr));
    bool first = true;

    while (WaitForSingleObject(g_stopEvent, 0) != WAIT_OBJECT_0)
    {
        std::wstring url;
        int mn, mx;
        {
            std::lock_guard<std::mutex> lk(g_cfgMutex);
            url = g_url; mn = g_minDelay; mx = g_maxDelay;
        }
        if (mn > mx) std::swap(mn, mx);

        if (!first)
        {
            int delay = mn + (rand() % (mx - mn + 1));
            AddLog(std::wstring(T(S_WAIT_LOG)) + std::to_wstring(delay) + T(S_WAIT_SUFFIX));
            for (int i = delay; i > 0; --i)
            {
                g_countdown = i;
                if (WaitForSingleObject(g_stopEvent, 1000) == WAIT_OBJECT_0) break;
            }
            g_countdown = 0;
            if (WaitForSingleObject(g_stopEvent, 0) == WAIT_OBJECT_0) break;
        }
        first = false;

        g_busy = true;
        std::wstring res;
        bool ok = DoVisit(url, res);
        g_busy = false;
        g_visitCount++;
        if (ok) AddLog(std::wstring(T(S_OK_LOG)) + res + L"  " + url);
        else    AddLog(std::wstring(T(S_FAIL_LOG)) + res + L"  " + url);
    }

    g_countdown = 0;
    g_busy = false;
    g_running = false;
    AddLog(T(S_STOPPED_LOG));
    return 0;
}

static DWORD WINAPI TestThread(LPVOID)
{
    std::wstring url;
    {
        std::lock_guard<std::mutex> lk(g_cfgMutex);
        url = g_url;
    }
    g_busy = true;
    std::wstring res;
    bool ok = DoVisit(url, res);
    g_busy = false;
    g_testRunning = false;
    AddLog(ok ? std::wstring(T(S_TEST_OK)) + res + L"  " + url
              : std::wstring(T(S_TEST_FAIL)) + res + L"  " + url);
    return 0;
}

static void StartWorker()
{
    if (g_running.exchange(true)) return;
    SaveConfig(false);
    ResetEvent(g_stopEvent);
    g_visitCount = 0;
    AddLog(T(S_START_LOG));
    g_workerThread = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
    if (!g_workerThread) {
        g_running = false;
        AddLog(T(S_ERR_THREAD));
    }
}

static void StopWorker()
{
    if (!g_running) return;
    SetEvent(g_stopEvent);
    if (g_workerThread) {
        WaitForSingleObject(g_workerThread, 15000);
        CloseHandle(g_workerThread);
        g_workerThread = nullptr;
    }
    g_running = false;
    g_countdown = 0;
}

// ---------- tray ----------
static void AddTrayIcon(HWND hwnd)
{
    memset(&g_nid, 0, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = LoadIconW(g_hInst, MAKEINTRESOURCEW(IDI_VAIBO));
    wcsncpy(g_nid.szTip, T(S_TRAY_TIP),
            sizeof(g_nid.szTip) / sizeof(g_nid.szTip[0]) - 1);
    Shell_NotifyIconW(NIM_ADD, &g_nid);
    g_trayAdded = true;
}

static void UpdateTrayTip()
{
    if (!g_trayAdded) return;
    wcsncpy(g_nid.szTip, T(S_TRAY_TIP),
            sizeof(g_nid.szTip) / sizeof(g_nid.szTip[0]) - 1);
    g_nid.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

static void RemoveTrayIcon()
{
    if (!g_trayAdded) return;
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    g_trayAdded = false;
}

static void ShowTrayMenu(HWND hwnd)
{
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, ID_TRAY_SHOW, T(S_TRAY_SHOW));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_TRAY_START, T(S_TRAY_START));
    AppendMenuW(menu, MF_STRING, ID_TRAY_STOP, T(S_TRAY_STOP));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_TRAY_ABOUT, T(S_TRAY_ABOUT));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, T(S_TRAY_EXIT));

    EnableMenuItem(menu, ID_TRAY_START, MF_BYCOMMAND | (g_running ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, ID_TRAY_STOP, MF_BYCOMMAND | (g_running ? MF_ENABLED : MF_GRAYED));

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

static void RestoreWindow(HWND hwnd)
{
    ShowWindow(hwnd, SW_SHOW);
    ShowWindow(hwnd, SW_RESTORE);
    SetForegroundWindow(hwnd);
}

// ---------- about ----------
static void CenterWindow(HWND hwnd, HWND parent)
{
    RECT r, p;
    GetWindowRect(hwnd, &r);
    GetWindowRect(parent, &p);
    int x = p.left + ((p.right - p.left) - (r.right - r.left)) / 2;
    int y = p.top + ((p.bottom - p.top) - (r.bottom - r.top)) / 2;
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

static INT_PTR CALLBACK AboutProc(HWND dlg, UINT msg, WPARAM wp, LPARAM)
{
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        HICON hIcon = LoadIconW(g_hInst, MAKEINTRESOURCEW(IDI_VAIBO));
        SendMessageW(dlg, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
        SendMessageW(dlg, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
        SetWindowTextW(dlg, T(S_TRAY_ABOUT));

        SYSTEMTIME st;
        GetSystemTime(&st);
        std::wstring year = std::to_wstring(st.wYear);

        SetDlgItemTextW(dlg, IDC_ABOUT_NAME, T(S_ABOUT_NAME));
        SetDlgItemTextW(dlg, IDC_ABOUT_VER, T(S_ABOUT_VER));
        SetDlgItemTextW(dlg, IDC_ABOUT_DESC, T(S_ABOUT_DESC));
        SetDlgItemTextW(dlg, IDC_ABOUT_CFG, (std::wstring(T(S_ABOUT_CFG)) + g_configPath).c_str());
        SetDlgItemTextW(dlg, IDC_ABOUT_COPY, (L"\u00a9" + year + L" Grandisoft").c_str());
        CenterWindow(dlg, g_hWnd);
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) {
            EndDialog(dlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void ShowAbout()
{
    DialogBoxW(g_hInst, MAKEINTRESOURCEW(IDD_ABOUT), g_hWnd, AboutProc);
}

// ---------- UI ----------
static void AppendLogLine(const std::wstring& line)
{
    int len = GetWindowTextLengthW(g_hLog);
    if (len > 60000) {
        SendMessageW(g_hLog, EM_SETSEL, 0, 20000);
        SendMessageW(g_hLog, EM_REPLACESEL, FALSE, (LPARAM)L"");
    }
    SendMessageW(g_hLog, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
    std::wstring text = line + L"\r\n";
    SendMessageW(g_hLog, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
}

static void UpdateAllTexts()
{
    SetWindowTextW(g_hWnd, T(S_TITLE));
    SetDlgItemTextW(g_hWnd, ID_LBL_URL, T(S_LBL_URL));
    SetDlgItemTextW(g_hWnd, ID_LBL_INTERVAL, T(S_LBL_INTERVAL));
    SetDlgItemTextW(g_hWnd, ID_TIP_INTERVAL, T(S_TIP_INTERVAL));
    SetDlgItemTextW(g_hWnd, ID_BTN_SAVE, T(S_BTN_SAVE));
    SetDlgItemTextW(g_hWnd, ID_BTN_START, T(S_BTN_START));
    SetDlgItemTextW(g_hWnd, ID_BTN_STOP, T(S_BTN_STOP));
    SetDlgItemTextW(g_hWnd, ID_BTN_TEST, T(S_BTN_TEST));
    SetDlgItemTextW(g_hWnd, ID_BTN_CLEAR, T(S_BTN_CLEAR));
    SetDlgItemTextW(g_hWnd, ID_BTN_ABOUT, T(S_BTN_ABOUT));
    SetDlgItemTextW(g_hWnd, ID_CHK_AUTOVISIT, T(S_CHK_AUTOVISIT));
    SetDlgItemTextW(g_hWnd, ID_CHK_MINTRAY, T(S_CHK_MINTRAY));
    SetDlgItemTextW(g_hWnd, ID_CHK_RUNATBOOT, T(S_CHK_RUNATBOOT));
    SetDlgItemTextW(g_hWnd, ID_CHK_STARTMIN, T(S_CHK_STARTMIN));
    SetDlgItemTextW(g_hWnd, ID_LBL_CONFIG, T(S_LBL_CONFIG));
    SetDlgItemTextW(g_hWnd, ID_LBL_LANG, T(S_LBL_LANG));
    SetDlgItemTextW(g_hWnd, ID_GRP_STATUS, T(S_GRP_STATUS));
    UpdateTrayTip();
}

static void PollState()
{
    std::queue<std::wstring> local;
    {
        std::lock_guard<std::mutex> lk(g_logMutex);
        local.swap(g_logQueue);
    }
    while (!local.empty()) { AppendLogLine(local.front()); local.pop(); }

    std::wstring status = g_running
        ? (g_busy ? T(S_STATUS_VISITING) : T(S_STATUS_RUNNING))
        : T(S_STATUS_STOPPED);
    SetWindowTextW(g_hStatus, status.c_str());

    std::wstring cd;
    if (g_running) {
        if (g_busy) cd = T(S_NEXT_VISITING);
        else if (g_countdown > 0) cd = std::wstring(T(S_NEXT_PREFIX)) + std::to_wstring(g_countdown) + T(S_NEXT_SUFFIX);
        else cd = T(S_NEXT_SOON);
    } else cd = T(S_NEXT_NONE);
    cd += std::wstring(T(S_VISITS_PREFIX)) + std::to_wstring(g_visitCount.load()) + T(S_VISITS_SUFFIX);
    SetWindowTextW(g_hCountdown, cd.c_str());

    EnableWindow(g_hBtnStart, !g_running);
    EnableWindow(g_hBtnStop, g_running ? TRUE : FALSE);
    EnableWindow(g_hBtnTest, (!g_running && !g_testRunning) ? TRUE : FALSE);
    EnableWindow(g_hChkStartMin,
                 IsDlgButtonChecked(g_hWnd, ID_CHK_RUNATBOOT) == BST_CHECKED);
}

static void ForceExit(HWND hwnd)
{
    StopWorker();
    KillTimer(hwnd, ID_TIMER);
    RemoveTrayIcon();
    DestroyWindow(hwnd);
}

static void ApplyLanguageChange(HWND hwnd)
{
    int lang = (int)SendMessageW(g_hLangCombo, CB_GETCURSEL, 0, 0);
    if (lang != 0 && lang != 1) return;
    g_lang = lang;
    g_langExplicit = true;   // user choice overrides system locale

    UpdateAllTexts();
    ClearLogQueue();
    SetWindowTextW(g_hLog, L"");
    AddLog(T(S_LANG_CHANGED));
    SaveConfig(false);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        g_hWnd = hwnd;   // available before CreateWindowExW returns
        g_hInst = ((LPCREATESTRUCT)lp)->hInstance;
        g_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                             L"Microsoft YaHei UI");

        HICON hIcon = LoadIconW(g_hInst, MAKEINTRESOURCEW(IDI_VAIBO));
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);

        CreateCtl(hwnd, L"Static", T(S_LBL_URL), 18, 21, 100, 24, SS_LEFT, ID_LBL_URL);
        g_hUrl = CreateCtl(hwnd, L"Edit", L"", 120, 18, 890, 26,
                           WS_BORDER | ES_AUTOHSCROLL, ID_URL_EDIT, WS_EX_CLIENTEDGE);

        CreateCtl(hwnd, L"Static", T(S_LBL_INTERVAL), 18, 59, 180, 24, SS_LEFT, ID_LBL_INTERVAL);
        g_hMin = CreateCtl(hwnd, L"Edit", L"1", 205, 56, 70, 24,
                           WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER, ID_MIN_EDIT, WS_EX_CLIENTEDGE);
        CreateCtl(hwnd, L"Static", L"～", 282, 59, 20, 24, SS_CENTER);
        g_hMax = CreateCtl(hwnd, L"Edit", L"300", 308, 56, 70, 24,
                           WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER, ID_MAX_EDIT, WS_EX_CLIENTEDGE);
        CreateCtl(hwnd, L"Static", T(S_TIP_INTERVAL), 390, 59, 620, 24, SS_LEFT, ID_TIP_INTERVAL);

        CreateCtl(hwnd, L"Button", T(S_BTN_SAVE), 18, 96, 120, 30, BS_PUSHBUTTON, ID_BTN_SAVE);
        g_hBtnStart = CreateCtl(hwnd, L"Button", T(S_BTN_START), 148, 96, 100, 30, BS_PUSHBUTTON, ID_BTN_START);
        g_hBtnStop  = CreateCtl(hwnd, L"Button", T(S_BTN_STOP), 258, 96, 100, 30, BS_PUSHBUTTON, ID_BTN_STOP);
        CreateCtl(hwnd, L"Button", T(S_BTN_TEST), 368, 96, 130, 30, BS_PUSHBUTTON, ID_BTN_TEST);
        CreateCtl(hwnd, L"Button", T(S_BTN_CLEAR), 508, 96, 110, 30, BS_PUSHBUTTON, ID_BTN_CLEAR);
        CreateCtl(hwnd, L"Button", T(S_BTN_ABOUT), 628, 96, 100, 30, BS_PUSHBUTTON, ID_BTN_ABOUT);

        // Two rows so long English checkbox labels are never clipped.
        g_hChkAutoVisit = CreateCtl(hwnd, L"Button", T(S_CHK_AUTOVISIT), 20, 138, 380, 24,
                                    BS_AUTOCHECKBOX, ID_CHK_AUTOVISIT);
        g_hChkMinTray   = CreateCtl(hwnd, L"Button", T(S_CHK_MINTRAY), 420, 138, 400, 24,
                                    BS_AUTOCHECKBOX, ID_CHK_MINTRAY);
        g_hChkRunAtBoot = CreateCtl(hwnd, L"Button", T(S_CHK_RUNATBOOT), 20, 168, 380, 24,
                                    BS_AUTOCHECKBOX, ID_CHK_RUNATBOOT);
        g_hChkStartMin  = CreateCtl(hwnd, L"Button", T(S_CHK_STARTMIN), 420, 168, 400, 24,
                                    BS_AUTOCHECKBOX, ID_CHK_STARTMIN);

        CreateCtl(hwnd, L"Static", T(S_LBL_CONFIG), 20, 202, 110, 24, SS_LEFT, ID_LBL_CONFIG);
        g_hPathText = CreateCtl(hwnd, L"Static", L"", 135, 202, 620, 24, SS_LEFT | SS_PATHELLIPSIS);
        CreateCtl(hwnd, L"Static", T(S_LBL_LANG), 780, 202, 80, 24, SS_LEFT, ID_LBL_LANG);
        g_hLangCombo = CreateCtl(hwnd, L"ComboBox", L"", 865, 200, 150, 90,
                                 WS_BORDER | CBS_DROPDOWNLIST | CBS_AUTOHSCROLL | WS_VSCROLL,
                                 ID_CMB_LANG, WS_EX_CLIENTEDGE);
        SendMessageW(g_hLangCombo, CB_ADDSTRING, 0, (LPARAM)T(S_LANG_ZH));
        SendMessageW(g_hLangCombo, CB_ADDSTRING, 0, (LPARAM)T(S_LANG_EN));

        CreateCtl(hwnd, L"Button", T(S_GRP_STATUS), 14, 236, 1000, 440, BS_GROUPBOX, ID_GRP_STATUS);
        g_hStatus    = CreateCtl(hwnd, L"Static", T(S_STATUS_STOPPED), 30, 258, 600, 24, SS_LEFT, ID_STATUS);
        g_hCountdown = CreateCtl(hwnd, L"Static", T(S_NEXT_NONE), 30, 286, 960, 24, SS_LEFT, ID_COUNTDOWN);
        g_hLog = CreateCtl(hwnd, L"Edit", L"", 30, 318, 970, 340,
                           WS_BORDER | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                           WS_VSCROLL | WS_HSCROLL, ID_LOG_EDIT, WS_EX_CLIENTEDGE);
        SendMessageW(g_hLog, EM_LIMITTEXT, 100000, 0);

        g_configPath = GetConfigPath();
        LoadConfig();
        {
            std::lock_guard<std::mutex> lk(g_cfgMutex);
            SetWindowTextW(g_hUrl, g_url.c_str());
            SetWindowTextW(g_hMin, std::to_wstring(g_minDelay).c_str());
            SetWindowTextW(g_hMax, std::to_wstring(g_maxDelay).c_str());
            CheckDlgButton(hwnd, ID_CHK_AUTOVISIT, g_autoVisit ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, ID_CHK_MINTRAY, g_minimizeToTray ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, ID_CHK_RUNATBOOT, g_runAtBoot ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, ID_CHK_STARTMIN, g_startMinAtBoot ? BST_CHECKED : BST_UNCHECKED);
        }
        SendMessageW(g_hLangCombo, CB_SETCURSEL, g_lang, 0);
        EnableWindow(g_hChkStartMin, g_runAtBoot);
        SetWindowTextW(g_hPathText, g_configPath.c_str());
        SetWindowTextW(hwnd, T(S_TITLE));

        g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        AddTrayIcon(hwnd);
        AddLog(std::wstring(T(S_STARTED)) + g_configPath);
        if (g_bootLaunch) AddLog(T(S_BOOT_LAUNCH));
        SetTimer(hwnd, ID_TIMER, 200, nullptr);

        if (g_autoVisit) {
            AddLog(T(S_AUTOVISIT_ON));
            StartWorker();
        }
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case ID_BTN_SAVE:
            SaveConfig(true);
            break;
        case ID_BTN_START:
            StartWorker();
            break;
        case ID_BTN_STOP:
            StopWorker();
            break;
        case ID_BTN_TEST:
            if (!g_running && !g_testRunning.exchange(true)) {
                HANDLE t = CreateThread(nullptr, 0, TestThread, nullptr, 0, nullptr);
                if (t) CloseHandle(t);
                else { g_testRunning = false; AddLog(T(S_ERR_TESTTHREAD)); }
            }
            break;
        case ID_BTN_CLEAR:
            SetWindowTextW(g_hLog, L"");
            break;
        case ID_BTN_ABOUT:
            ShowAbout();
            break;
        case ID_CHK_RUNATBOOT:
            if (HIWORD(wp) == BN_CLICKED)
                EnableWindow(g_hChkStartMin,
                             IsDlgButtonChecked(hwnd, ID_CHK_RUNATBOOT) == BST_CHECKED);
            break;
        case ID_CMB_LANG:
            if (HIWORD(wp) == CBN_SELCHANGE) ApplyLanguageChange(hwnd);
            break;
        }
        return 0;

    case WM_TRAYICON:
        if (LOWORD(lp) == WM_LBUTTONDBLCLK) RestoreWindow(hwnd);
        else if (LOWORD(lp) == WM_RBUTTONUP) ShowTrayMenu(hwnd);
        return 0;

    case WM_SIZE:
        if (wp == SIZE_MINIMIZED && g_minimizeToTray) ShowWindow(hwnd, SW_HIDE);
        return 0;

    case WM_TIMER:
        PollState();
        return 0;

    case WM_CLOSE:
        if (g_minimizeToTray) ShowWindow(hwnd, SW_HIDE);
        else ForceExit(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        if (g_stopEvent) { CloseHandle(g_stopEvent); g_stopEvent = nullptr; }
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
    g_hInst = hInst;
    g_bootLaunch = (std::wstring(GetCommandLineW()).find(L"/boot") != std::wstring::npos);

    const wchar_t* cls = L"VaiboWndClass";
    WNDCLASSW wc = {};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_VAIBO));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = cls;
    if (!RegisterClassW(&wc)) {
        MessageBoxW(nullptr, T(S_ERR_WNDCLASS), T(S_ERR_TITLE), MB_OK | MB_ICONERROR);
        return 1;
    }

    g_hWnd = CreateWindowExW(0, cls, L"Vaibo",
                             WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT, 1040, 740,
                             nullptr, nullptr, hInst, nullptr);
    if (!g_hWnd) {
        MessageBoxW(nullptr, T(S_ERR_WNDCREATE), T(S_ERR_TITLE), MB_OK | MB_ICONERROR);
        return 1;
    }

    if (g_bootLaunch && g_startMinAtBoot)
        ShowWindow(g_hWnd, SW_HIDE);
    else
        ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
