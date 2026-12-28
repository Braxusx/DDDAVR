// vrsetup.h - what Dragon's Dogma needs before VR can work: the game's own config.ini, the mod's files and the OpenXR runtime
// (0.8.7 / mod build 158). One copy for the launcher and the mod, so the two never disagree. Checking changes nothing.
//
// How the game uses config.ini (static reading of the Steam exe): every value is read by itself with GetPrivateProfileStringW
// (0xD00010) and has a built-in default when it is missing (FullScreen off, MaxFPS 60, ViewRange NORMAL, 1280x720). The mod
// must NOT create the file: key bindings missing from an existing file would be read as 0. Without a file the game makes its own.
#pragma once
#include <windows.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../mod/src/xr_runtime_probe.h"

namespace vrsetup {
typedef std::wstring W;

inline bool FileThere(const W& p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
inline W ErrorText(DWORD e) {
    wchar_t* m = nullptr; FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, e, 0, (LPWSTR)&m, 0, nullptr);
    W s = m ? m : L""; if (m) LocalFree(m);
    while (!s.empty() && wcschr(L"\r\n. ", s.back())) s.pop_back();
    return s.empty() ? L"Windows error " + std::to_wstring(e) : s;
}

// ---------------------------------------------------------------- the game's settings
struct Issue { bool required; const wchar_t *section, *key, *want; W text; };
struct Settings {
    bool found = false;
    std::vector<Issue> issues;
    W summary;   // for the logs: "FullScreen ON, MaxFPS 60"
    bool Required() const { for (const auto& i : issues) if (i.required) return true; return false; }
};
inline W CfgGet(const W& path, const wchar_t* sec, const wchar_t* key) { wchar_t b[128] = L""; GetPrivateProfileStringW(sec, key, L"", b, 128, path.c_str()); return b; }
inline Settings CheckSettings(const W& path, bool dlssOn) {
    Settings s; if (path.empty() || !FileThere(path)) { s.summary = L"not there yet (the game makes it on its first start)"; return s; }
    s.found = true;
    auto bad = [&](bool req, const wchar_t* sec, const wchar_t* key, const wchar_t* want, const W& have, const W& text) {
        s.issues.push_back({ req, sec, key, want, text }); s.summary += (s.summary.empty() ? L"" : L", ") + W(key) + L" " + (have.empty() ? L"(not set)" : have); };
    W v = CfgGet(path, L"DISPLAY", L"FullScreen");
    if (!v.empty() && _wcsicmp(v.c_str(), L"OFF")) bad(true, L"DISPLAY", L"FullScreen", L"OFF", v, L"The game is set to fullscreen. VR needs it in a window.");
    v = CfgGet(path, L"DISPLAY", L"VSYNC");
    if (_wcsicmp(v.c_str(), L"OFF")) bad(false, L"DISPLAY", L"VSYNC", L"OFF", v, L"V-Sync is on. VR runs best with it off.");
    v = CfgGet(path, L"GRAPHICS", L"MaxFPS"); double f = v.empty() ? 60 : _wtof(v.c_str());
    if (f > 0 && f < 61) { wchar_t t[128]; _snwprintf(t, 128, L"The frame rate is limited to %.0f. That makes VR stutter.", f); t[127] = 0; bad(false, L"GRAPHICS", L"MaxFPS", L"150.000000", v, t); }
    v = CfgGet(path, L"GRAPHICS", L"ViewRange");
    if (!v.empty() && _wcsicmp(v.c_str(), L"FARTHEST")) bad(false, L"GRAPHICS", L"ViewRange", L"FARTHEST", v, L"The view range is turned down. VR looks best with Farthest.");
    v = CfgGet(path, L"GRAPHICS", L"AntiAlias");
    if (dlssOn && !v.empty() && _wcsicmp(v.c_str(), L"NONE")) bad(false, L"GRAPHICS", L"AntiAlias", L"NONE", v, L"The game's own anti-aliasing is on. DLSS needs it off.");
    if (s.summary.empty()) s.summary = L"ok";
    return s;
}
// Changes only the values listed as issues and keeps one backup of the player's own file. True only after reading them back.
inline bool FixSettings(const W& path, bool dlssOn, W& err) {
    Settings s = CheckSettings(path, dlssOn); if (s.issues.empty()) return true;
    DWORD a = GetFileAttributesW(path.c_str());
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY)) {   // the player's (or a tool's) choice: reported, never overwritten
        err = L"The game's settings file is write-protected.\n\nRight-click the file, choose Properties, remove the tick at \"Read-only\" and click OK. Then try again:\n" + path; return false; }
    W bak = path.substr(0, path.size() - 4) + L"_before_vr_mod.ini";
    if (!FileThere(bak) && !CopyFileW(path.c_str(), bak.c_str(), TRUE)) { err = L"A backup of the game's settings couldn't be made: " + ErrorText(GetLastError()) + L"\n" + path; return false; }
    for (const auto& i : s.issues) if (!WritePrivateProfileStringW(i.section, i.key, i.want, path.c_str())) { err = L"The game's settings couldn't be saved: " + ErrorText(GetLastError()) + L"\n" + path; return false; }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    Settings r = CheckSettings(path, dlssOn);
    if (!r.issues.empty()) { err = L"The game's settings didn't stay changed (" + r.summary + L"). Another program may be changing them back.\n" + path; return false; }
    return true;
}
inline W Bullets(const Settings& s) { W t; for (const auto& i : s.issues) t += L"\x2022  " + i.text + L"\n"; return t; }

// ---------------------------------------------------------------- the mod's own files (dir ends with a backslash)
struct Files { std::vector<W> needed, dlss, dxvk; bool Ok() const { return needed.empty() && dlss.empty() && dxvk.empty(); } };
inline Files CheckFiles(const W& dir, bool dlssOn, const W& d3d9) {
    Files f;
    if (!FileThere(dir + L"openxr_loader.dll")) f.needed.push_back(L"openxr_loader.dll");
    if (dlssOn) for (const wchar_t* n : { L"ddda_vr_dlss\\ddda_vr_dlss64.exe", L"ddda_vr_dlss\\nvngx_dlss.dll" }) if (!FileThere(dir + n)) f.dlss.push_back(n);
    if (!d3d9.empty() && !FileThere(dir + d3d9)) f.dxvk.push_back(d3d9);
    return f;
}

// ---------------------------------------------------------------- the OpenXR runtime a 32-bit game gets
// Empty when all is well. Many PCs have the 64-bit half set and the 32-bit half not (or pointing nowhere): then the matching
// 32-bit one next to it, or another installed one, is offered in "use" - setting XR_RUNTIME_JSON for this game cures it.
struct RuntimeState { bool ok = false; xrprobe::Runtime active, use; };
inline RuntimeState CheckRuntime() {
    RuntimeState r; r.active = xrprobe::Active32();
    auto good = [](const xrprobe::Runtime& x) { return x.bits == xrprobe::Bits32; };
    if (good(r.active) || r.active.bits == xrprobe::BitsUnknown) { r.ok = true; return r; }
    std::vector<W> tries; W j = xrprobe::Active64().json;
    auto swap = [&](const wchar_t* a, const wchar_t* b) { size_t s = j.find_last_of(L"\\/"), p = j.rfind(a); if (p != W::npos && (s == W::npos || p > s)) tries.push_back(j.substr(0, p) + b + j.substr(p + wcslen(a))); };
    if (!j.empty()) { swap(L"64", L"32"); swap(L".json", L"-32.json"); swap(L".json", L"_32.json"); }
    for (const auto& t : tries) { xrprobe::Runtime x = xrprobe::Inspect(t); if (good(x)) { r.use = x; return r; } }
    for (const auto& x : xrprobe::Installed()) if (good(x)) { r.use = x; return r; }
    return r;
}

// ---------------------------------------------------------------- words (written for someone who has never used a VR mod)
inline W RuntimeSteps() {
    return L"1.  On this PC, open the program that connects your headset: Virtual Desktop Streamer, SteamVR or Meta Quest Link.\n\n"
           L"2.  In that program's settings, find \"OpenXR runtime\" and choose that program:\n"
           L"      \x2022  Virtual Desktop Streamer: Options, OpenXR Runtime, VDXR\n"
           L"      \x2022  SteamVR: Settings, OpenXR, Set SteamVR as OpenXR runtime\n"
           L"      \x2022  Meta Quest Link: Settings, General, OpenXR Runtime, Set as active\n\n"
           L"3.  Come back to this message and click \"Check again\".";
}
inline W ReinstallSteps(const wchar_t* first) {
    return W(L"1.  ") + first + L"\n\n2.  Open the Dragon's Dogma VR launcher (the program you installed the mod with).\n\n"
           L"3.  Click \"Reinstall / update\" and wait until it says it is installed. Your settings are kept.\n\n"
           L"4.  Click the green PLAY button.\n\n"
           L"If a file is missing again afterwards, your antivirus program may have removed it.";
}
} // namespace vrsetup
