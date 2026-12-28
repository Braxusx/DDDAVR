// startup.h - build 158: what keeps VR from starting is told to the player, in plain words, with a button that puts it right.
#pragma once
#include <windows.h>
namespace vrstart {
void Init(HMODULE self, const wchar_t* dir, const wchar_t* ini);   // DllMain, after MinHook is up: only sets the hook
void CheckNow(const wchar_t* gameConfig);                         // on the game's main thread, outside DllMain; runs once
void SwitchOffLayers();                                            // before the OpenXR loader is loaded
void InstanceStarting();                                           // around xrCreateInstance: a crash in there is remembered
void InstanceDone();
void VrWaiting(int result);                                        // no headset / runtime not ready; tried again every 5 s
void VrFailed(const char* what);                                   // given up for this start
void VrStarted();
}
