#pragma once
#include <windows.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <atomic>
#include <string>
#include <vector>

inline void updateSessionMute(ISimpleAudioVolume* volume,bool& changed,bool mute,const GUID* context) {
    BOOL current=FALSE;
    if (FAILED(volume->GetMute(&current))) return;
    if (mute && !changed && !current) {
        if (SUCCEEDED(volume->SetMute(TRUE,context))) changed=true;
    } else if (!mute && changed) {
        if (!current || SUCCEEDED(volume->SetMute(FALSE,context))) changed=false;
    }
}

// WASAPI session mute for this process only. Does not change endpoint/master volume.
// COM discovery and session calls run on a worker thread inside the addon, never a companion process.
class GameAudio {
    struct Session { std::wstring id; ISimpleAudioVolume* volume=nullptr; bool changed=false; };
    std::vector<Session> sessions;
    HANDLE stop=nullptr,changed=nullptr,thread=nullptr;
    std::atomic<bool> desired{false};
    const std::atomic<bool>* enabledGate=nullptr;
    std::atomic<int> sessionCount{0};
    std::atomic<bool> comOK{false};
    // Unique event context for this addon's mute changes.
    const GUID context={0x399f1b21,0x66e2,0x438b,{0xae,0x47,0xa5,0x16,0x4d,0x19,0x11,0x09}};
    static DWORD WINAPI entry(void* p) { static_cast<GameAudio*>(p)->run(); return 0; }
    void apply(Session& s,bool mute) {
        updateSessionMute(s.volume,s.changed,mute,&context);
    }
    void discover(IMMDeviceEnumerator* devices) {
        IMMDeviceCollection* outputs=nullptr;
        if (FAILED(devices->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&outputs))) return;
        UINT n=0; outputs->GetCount(&n);
        for (UINT i=0;i<n;++i) {
            IMMDevice* output=nullptr;
            if (FAILED(outputs->Item(i,&output))) continue;
            IAudioSessionManager2* manager=nullptr;
            HRESULT hr=output->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(&manager));
            output->Release(); if (FAILED(hr)) continue;
            IAudioSessionEnumerator* list=nullptr;
            hr=manager->GetSessionEnumerator(&list); manager->Release(); if (FAILED(hr)) continue;
            int count=0; list->GetCount(&count);
            for (int j=0;j<count;++j) {
                IAudioSessionControl* control=nullptr; IAudioSessionControl2* detail=nullptr;
                if (FAILED(list->GetSession(j,&control))) continue;
                hr=control->QueryInterface(__uuidof(IAudioSessionControl2),reinterpret_cast<void**>(&detail));
                if (FAILED(hr)) { control->Release(); continue; }
                DWORD pid=0; detail->GetProcessId(&pid);
                if (pid==GetCurrentProcessId()) {
                    LPWSTR id=nullptr;
                    if (SUCCEEDED(detail->GetSessionInstanceIdentifier(&id)) && id) {
                        bool found=false;
                        for (auto& s:sessions) if (s.id==id) { found=true; break; }
                        if (!found) {
                            ISimpleAudioVolume* volume=nullptr;
                            if (SUCCEEDED(control->QueryInterface(__uuidof(ISimpleAudioVolume),reinterpret_cast<void**>(&volume))))
                                sessions.push_back(Session{id,volume,false});
                        }
                        CoTaskMemFree(id);
                    }
                }
                detail->Release(); control->Release();
            }
            list->Release();
        }
        outputs->Release(); sessionCount=int(sessions.size());
    }
    void run() {
        HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        if (FAILED(hr)) return;
        IMMDeviceEnumerator* devices=nullptr;
        hr=CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(&devices));
        if (SUCCEEDED(hr)) {
            comOK=true; ULONGLONG nextScan=0;
            HANDLE events[]={stop,changed};
            for (;;) {
                ULONGLONG now=GetTickCount64();
                if (now>=nextScan) { discover(devices); nextScan=now+2000; }
                const bool mute=desired.load() && (!enabledGate || enabledGate->load());
                for (auto& s:sessions) apply(s,mute);
                DWORD result=WaitForMultipleObjects(2,events,FALSE,250);
                if (result==WAIT_OBJECT_0 || result==WAIT_FAILED) break;
            }
            for (auto& s:sessions) { apply(s,false); s.volume->Release(); }
            sessions.clear(); devices->Release();
        }
        sessionCount=0; comOK=false; CoUninitialize();
    }
public:
    explicit GameAudio(const std::atomic<bool>* enabled=nullptr):enabledGate(enabled) {}
    bool start() {
        stop=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        changed=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if (!stop || !changed) { shutdown(); return false; }
        thread=CreateThread(nullptr,0,entry,this,0,nullptr);
        if (!thread) { shutdown(); return false; }
        return true;
    }
    void setMuted(bool mute) {
        if (desired.exchange(mute)!=mute && changed) SetEvent(changed);
    }
    int count() const { return sessionCount.load(); }
    bool ready() const { return comOK.load(); }
    void shutdown() {
        if (stop) SetEvent(stop);
        if (thread) { WaitForSingleObject(thread,INFINITE); CloseHandle(thread); thread=nullptr; }
        if (stop) { CloseHandle(stop); stop=nullptr; }
        if (changed) { CloseHandle(changed); changed=nullptr; }
    }
};
