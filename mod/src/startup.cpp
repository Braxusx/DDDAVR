// DDDAVR build 158 - start-up check.
//
// The game reads every value of its config.ini with GetPrivateProfileStringW (Steam 0xD00010, GOG the same code). The first such
// call comes on the game's main thread before its window exists and before anything has been read: the check runs right there,
// so a fix is used by the same start and the player doesn't have to start the game again. (DllMain is no place for a dialog.)
#include "startup.h"
#include <stdio.h>
#include "MinHook.h"
#include "log.h"
#include "../../common/askbox.h"
#include "../../common/vrsetup.h"
#include "../../common/xr_layers.h"

namespace vrstart {
typedef std::wstring W;
static HMODULE s_self; static W s_dir, s_ini, s_cfg, s_marker;
static const wchar_t* kTitle = L"Dragon's Dogma: Dark Arisen VR";
enum { BtnFix = 101, BtnStart = 102, BtnQuit = 103 };
static bool s_done, s_noFile, s_noVr; static volatile LONG s_started, s_boxShown; static int s_waits;

static bool On(const wchar_t* key, int def) { return GetPrivateProfileIntW(L"VR", key, def, s_ini.c_str()) != 0; }
static W Ini(const wchar_t* key) { wchar_t b[512]; GetPrivateProfileStringW(L"VR", key, L"", b, 512, s_ini.c_str()); return b; }
static std::string N(const W& w) { return xrprobe::N(w); }
static void Remember(const wchar_t* key, const wchar_t* v) { BOOL ok = WritePrivateProfileStringW(L"VR", key, v, s_ini.c_str()); Log("start-up check: %ls=%ls %s", key, v, ok ? "saved" : "could not be saved"); }
static void Quit() { Log("start-up check: the player chose Quit"); LogFlush(); TerminateProcess(GetCurrentProcess(), 0); }
static int Box(const wchar_t* head, const W& text, const std::vector<askbox::Button>& b, int def, const wchar_t* checkText = nullptr, bool* checked = nullptr) {
    LogFlush(); askbox::Extra x; x.checkText = checkText; x.checked = checked;
    int a = askbox::Ask(nullptr, s_self, kTitle, head, text, b, def, BtnQuit, x); if (a == BtnQuit) Quit(); return a;
}

// ---- 1. the mod's own files
static void CheckFiles() {
    vrsetup::Files f = vrsetup::CheckFiles(s_dir, On(L"Dlss", 1), Ini(L"D3D9Dll"));
    if (f.Ok()) { Log("start-up check: mod files ok"); return; }
    W list; for (auto* v : { &f.needed, &f.dlss, &f.dxvk }) for (const auto& n : *v) { list += L"\x2022  " + n + L"\n"; Log("start-up check: missing file %s", N(n).c_str()); }
    const bool must = !f.needed.empty(); bool skip = false;
    if (!must && On(L"SkipFileAdvice", 0)) return;
    W t = must ? L"VR can't start without them:\n" : f.dlss.empty() ? L"The game can still start, but without the faster DXVK mode you switched on:\n" : L"The game can still start, but DLSS won't work, so the picture will be less smooth:\n";
    t += list + L"\nHow to put this right:\n\n" + vrsetup::ReinstallSteps(L"Click \"Quit\" below.");
    Box(L"Some of the VR mod's files are missing", t, { { BtnQuit, L"Quit" }, { BtnStart, must ? L"Start without VR" : L"Start anyway" } }, BtnQuit, must ? nullptr : L"Don't show this again", &skip);
    s_noVr |= must; Log("start-up check: the player chose to start without the missing files"); if (skip) Remember(L"SkipFileAdvice", L"1");
}

// ---- 2. the game's settings
static void CheckSettings() {
    const bool dlss = On(L"Dlss", 1); vrsetup::Settings s = vrsetup::CheckSettings(s_cfg, dlss);
    s_noFile = !s.found;
    Log("start-up check: game settings %s: %s", N(s_cfg).c_str(), N(s.summary).c_str());
    if (s.issues.empty()) return;
    if (!s.Required() && On(L"SkipSettingsAdvice", 0)) { Log("start-up check: only recommendations, not shown (SkipSettingsAdvice=1)"); return; }
    W failed;
    for (;;) {
        W t = L"What was found:\n" + vrsetup::Bullets(s);
        if (failed.empty())
            t += L"\nWhat to do:\n\n1.  Click \"Fix and start the game\". The settings are changed for you, and your old ones are kept as a backup.\n\n"
                 L"2.  The game then starts by itself. You don't have to press Play again.\n\n3.  Put your headset on.";
        else t += L"\nThe fix didn't work:\n" + failed;
        bool skip = false;
        int a = Box(L"Dragon's Dogma needs a small change for VR", t, { { BtnFix, failed.empty() ? L"Fix and start the game" : L"Try again" }, { BtnStart, L"Start without fixing" }, { BtnQuit, L"Quit" } },
                    BtnFix, s.Required() ? nullptr : L"Don't ask me about these settings again", &skip);
        if (skip) Remember(L"SkipSettingsAdvice", L"1");
        if (a == BtnStart) { Log("start-up check: the player chose to start without fixing"); return; }
        if (vrsetup::FixSettings(s_cfg, dlss, failed)) { Log("start-up check: fixed and verified; the game reads the new settings in this start"); return; }
        Log("start-up check: fix failed: %s", N(failed).c_str());
        s = vrsetup::CheckSettings(s_cfg, dlss); if (s.issues.empty()) return;
    }
}

// ---- 3. the OpenXR runtime
static bool Elevated() {
    HANDLE t; TOKEN_ELEVATION e = {}; DWORD n = 0; bool r = false;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) { if (GetTokenInformation(t, TokenElevation, &e, sizeof e, &n)) r = e.TokenIsElevated != 0; CloseHandle(t); }
    return r;
}
static void CheckRuntime() {
    for (;;) {
        vrsetup::RuntimeState r = vrsetup::CheckRuntime();
        Log("start-up check: 32-bit OpenXR runtime %s (%s)", r.active.json.empty() ? "(none set)" : N(r.active.json).c_str(), xrprobe::BitsText(r.active.bits));
        if (r.ok) return;
        if (!r.use.json.empty() && Elevated()) {   // the OpenXR loader ignores XR_RUNTIME_JSON in a program run as administrator
            Log("start-up check: the game runs as administrator, so the other runtime (%s) can't be chosen for it", N(r.use.json).c_str());
            int a = Box(L"Please don't run the game as administrator",
                L"The game was started \"as administrator\". That keeps it from finding your VR headset.\n\nWhat to do:\n\n1.  Click \"Quit\" below.\n\n"
                L"2.  Close Steam and the Dragon's Dogma VR launcher if they are open. Then start them again with a normal double-click, not with \"Run as administrator\".\n\n"
                L"3.  Start the game again.\n\nIf this message comes back: right-click DDDA.exe in the game folder, choose Properties, Compatibility, and remove the tick at \"Run this program as an administrator\".",
                { { BtnQuit, L"Quit" }, { BtnStart, L"Start without VR" } }, BtnQuit);
            if (a == BtnStart) { s_noVr = true; return; }
        }
        if (!r.use.json.empty()) { SetEnvironmentVariableW(L"XR_RUNTIME_JSON", r.use.json.c_str()); Log("start-up check: using %s for this game instead", N(r.use.json).c_str()); return; }
        int a = Box(L"This PC isn't ready for VR yet",
            L"The game couldn't find the program that connects your headset to this PC. (It looks for a 32-bit \"OpenXR runtime\".)\n\nWhat to do:\n\n" + vrsetup::RuntimeSteps(),
            { { BtnFix, L"Check again" }, { BtnStart, L"Start without VR" }, { BtnQuit, L"Quit" } }, BtnFix);
        if (a == BtnStart) { s_noVr = true; Log("start-up check: the player chose to start without VR"); return; }
    }
}

// ---- 4. add-ons other programs put into every OpenXR game. ReShade's 32-bit one is known to crash games and is always off here;
// any other is only named when the last start ended inside the OpenXR start with it loaded.
static void CheckLayers() {
    std::string last = xrlayers::bytes(s_marker); if (last.empty()) return;
    DeleteFileW(s_marker.c_str());
    xrlayers::Names was = xrlayers::split(last), now; xrlayers::Choices c(s_ini);
    for (auto& l : xrlayers::scan()) if (l.skip.empty() && l.automatic() && !xrlayers::known(l.name) && was.count(l.name) && !c.off.count(l.name) && !c.kept.count(l.name)) now.insert(l.name);
    Log("start-up check: the last start ended while OpenXR was starting (add-ons: %s)", last.c_str());
    if (now.empty()) return;
    W list; for (auto& n : now) list += L"\x2022  " + xrprobe::W(n) + L"\n";
    int a = Box(L"The game closed last time while VR was starting",
        L"Other programs on this PC add themselves to every VR game. One of these may be the reason:\n" + list +
        L"\nWhat to do:\n\n1.  Click \"Turn them off and start\". They are turned off for Dragon's Dogma only; nothing is uninstalled and your other games don't change.\n\n"
        L"2.  The game then starts by itself. Put your headset on.\n\nIf you closed the game yourself last time, you can click \"Keep them on\".",
        { { BtnFix, L"Turn them off and start" }, { BtnStart, L"Keep them on" }, { BtnQuit, L"Quit" } }, BtnFix);
    for (auto& n : now) (a == BtnFix ? c.off : c.kept).insert(n);
    Remember(L"XrLayersOff", xrprobe::W(xrlayers::join(c.off)).c_str()); Remember(L"XrLayersKept", xrprobe::W(xrlayers::join(c.kept)).c_str());
}

void CheckNow(const wchar_t* cfg) {
    if (s_done) return; s_done = true;
    if (cfg) s_cfg = cfg;
    else { wchar_t b[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", b, MAX_PATH); if (n && n < MAX_PATH) s_cfg = W(b) + L"\\CAPCOM\\DRAGONS DOGMA DARK ARISEN\\config.ini"; }
    if (!On(L"XR", 1)) { Log("start-up check: off, VR is switched off (XR=0)"); return; }
    if (!On(L"StartupCheck", 1)) { Log("start-up check: off (StartupCheck=0)"); return; }
    CheckFiles(); CheckSettings(); CheckRuntime(); CheckLayers();
    LogFlush();
}

// ---- the hook, and the safety net behind it: whatever config.ini says, the game never opens in fullscreen while VR is on, and
// on its very first start (no file yet) it uses VR's values instead of its own 60 fps / short view range defaults.
typedef DWORD(WINAPI* GPPS_t)(LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, DWORD, LPCWSTR); static GPPS_t oGPPS;
static DWORD WINAPI hkGPPS(LPCWSTR sec, LPCWSTR key, LPCWSTR def, LPWSTR out, DWORD n, LPCWSTR file) {
    static __thread int busy;
    bool game = false;
    if (file && !busy) { size_t l = wcslen(file); game = l > 11 && !_wcsicmp(file + l - 11, L"\\config.ini") && wcsstr(file, L"DRAGONS DOGMA"); }
    if (!game) return oGPPS(sec, key, def, out, n, file);
    if (!s_done) { ++busy; CheckNow(file); --busy; }
    DWORD r = oGPPS(sec, key, def, out, n, file);
    static int on = -1; if (on < 0) on = On(L"XR", 1);
    if (!on || !sec || !key || !out || n < 16) return r;
    const wchar_t* v = nullptr;
    if (!_wcsicmp(sec, L"DISPLAY") && !_wcsicmp(key, L"FullScreen")) { if (!_wcsicmp(out, L"ON")) v = L"OFF"; }
    else if (s_noFile && !out[0] && !_wcsicmp(sec, L"DISPLAY") && !_wcsicmp(key, L"VSYNC")) v = L"OFF";
    else if (s_noFile && !out[0] && !_wcsicmp(sec, L"GRAPHICS") && !_wcsicmp(key, L"MaxFPS")) v = L"150.000000";
    else if (s_noFile && !out[0] && !_wcsicmp(sec, L"GRAPHICS") && !_wcsicmp(key, L"ViewRange")) v = L"FARTHEST";
    if (v) { static int k; if (k++ < 8) Log("settings: the game was given %ls=%ls (%s)", key, v, s_noFile ? "no settings file yet" : "VR needs a window"); wcscpy(out, v); r = (DWORD)wcslen(v); }
    return r;
}
void Init(HMODULE self, const wchar_t* dir, const wchar_t* ini) {
    s_self = self; s_dir = dir; s_ini = ini; s_marker = s_dir + L"ddda_vr_starting.txt";
    void* t = (void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetPrivateProfileStringW");
    MH_STATUS a = MH_CreateHook(t, (void*)hkGPPS, (void**)&oGPPS); if (a == MH_OK) a = MH_EnableHook(t);
    Log("start-up check: %s", a == MH_OK ? "armed" : MH_StatusToString(a));
}

// ---- OpenXR start
static std::string s_layers; static bool s_layersTried;
void SwitchOffLayers() {
    xrlayers::Choices c(s_ini); s_layers.clear();
    for (auto& l : xrlayers::scan()) {
        bool off = (xrlayers::known(l.name) && !c.kept.count(l.name)) || c.off.count(l.name) || (s_layersTried && !c.kept.count(l.name));
        if (off && xrlayers::disableForGame(l)) l.skip = "switched off for this game";
        else if (l.skip.empty() && l.automatic()) s_layers += (s_layers.empty() ? "" : ",") + l.name;
        Log("xr: %s", l.describe(c).c_str());
    }
}
void InstanceStarting() {
    if (s_layers.empty()) return;
    HANDLE h = CreateFileW(s_marker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, s_layers.data(), (DWORD)s_layers.size(), &w, nullptr); CloseHandle(h); }
}
void InstanceDone() { if (!s_layers.empty()) DeleteFileW(s_marker.c_str()); }

// ---- the headset isn't there (yet): a box on its own thread, so the game keeps running and trying. It closes itself when VR starts.
static bool Started() { return s_started != 0; }
static DWORD WINAPI WaitBox(void* failed) {
    askbox::Extra x; x.closeWhen = failed ? nullptr : Started; x.info = !failed;
    std::string rt = vrsetup::CheckRuntime().active.name, l = N(xrprobe::Active32().json); for (auto& ch : l) ch = (char)tolower(ch);
    const wchar_t* prog = l.find("virtualdesktop") != std::string::npos ? L"Virtual Desktop" : l.find("steam") != std::string::npos ? L"SteamVR" : l.find("oculus") != std::string::npos || l.find("meta") != std::string::npos ? L"Meta Quest Link" : nullptr;
    int a;
    if (failed) a = askbox::Ask(nullptr, s_self, kTitle, L"VR couldn't start",
        L"What to do:\n\n1.  Click \"Quit the game\".\n\n2.  Restart the program that connects your headset" + (prog ? W(L" (") + prog + L")" : W()) + L" and connect the headset to this PC.\n\n"
        L"3.  When you can see your PC in the headset, start the game again.\n\nIf this message comes back, open the Dragon's Dogma VR launcher, go to About and click \"Collect logs\". Send that file with your report.",
        { { BtnQuit, L"Quit the game" }, { BtnStart, L"Play without VR" } }, BtnQuit, BtnStart, x);
    else a = askbox::Ask(nullptr, s_self, kTitle, L"Waiting for your headset",
        L"The game is running, but it can't find your headset yet.\n\nWhat to do:\n\n1.  Turn your headset on and put it on.\n\n2.  " +
        (prog ? W(L"In the headset, open ") + prog + L" and connect to this PC." : W(L"Connect it to this PC with Virtual Desktop, SteamVR or Meta Quest Link.")) +
        L" Wait until you can see your PC in the headset.\n\nThat's all. The game goes into VR by itself within a few seconds, and this message closes. You don't have to start the game again.",
        { { BtnStart, L"Hide this message" }, { BtnQuit, L"Quit the game" } }, BtnStart, BtnStart, x);
    Log("start-up check: %s", a == 0 ? "headset found, message closed" : a == BtnQuit ? "the player chose to quit" : "message hidden by the player");
    LogFlush(); if (a == BtnQuit) TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}
static void Show(bool failed) {
    if (!On(L"StartupCheck", 1) || s_started || s_noVr || InterlockedExchange(&s_boxShown, 1)) return;
    HANDLE t = CreateThread(nullptr, 0, WaitBox, failed ? (void*)1 : nullptr, 0, nullptr); if (t) CloseHandle(t);
}
void VrWaiting(int result) {
    if (result == -36 && !s_layersTried) {   // XR_ERROR_API_LAYER_NOT_PRESENT: one of the add-ons is broken - without them on the next try
        s_layersTried = true; Log("start-up check: an OpenXR add-on of another program is broken (%s); trying again without them", s_layers.c_str());
        return;
    } if (++s_waits == 2) { Log("start-up check: no headset after two tries (result %d), telling the player", result); Show(false); } }
void VrFailed(const char* what) { Log("start-up check: VR given up for this start: %s", what); Show(true); }
void VrStarted() { InterlockedExchange(&s_started, 1); }
}
