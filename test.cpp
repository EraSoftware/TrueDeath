#define NOMINMAX
#include "death_state.h"
#include "game_audio.h"
#include <cassert>
#include <cstdio>
struct Volume : ISimpleAudioVolume {
    BOOL muted=FALSE; int writes=0; bool fail=false;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE SetMasterVolume(float,LPCGUID) override { assert(false); return E_FAIL; }
    HRESULT STDMETHODCALLTYPE GetMasterVolume(float*) override { assert(false); return E_FAIL; }
    HRESULT STDMETHODCALLTYPE SetMute(BOOL value,LPCGUID) override { if (fail) return E_FAIL; muted=value; ++writes; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetMute(BOOL* out) override { *out=muted; return S_OK; }
};
int main() {
    DeathState s;
    assert(!s.update(true,true,false,0));
    assert(s.update(true,true,true,1));
    assert(s.update(true,true,true,12)); // never force a respawn on a timer
    assert(s.update(true,false,false,13)); // player absent during loading
    assert(s.update(true,true,false,14));
    assert(!s.update(true,true,false,14.2));
    assert(s.update(true,true,true,20));
    assert(s.update(true,true,false,20.1));
    assert(s.update(true,true,false,21.9));
    assert(!s.update(true,true,false,22)); // minimum two-second blackout
    assert(s.update(true,true,true,23));
    assert(!s.update(false,false,false,23.1)); // immediate recovery/disable
    assert(!s.update(true,true,false,24));
    Volume v; bool changed=false;
    updateSessionMute(&v,changed,true,nullptr); assert(v.muted && changed && v.writes==1);
    updateSessionMute(&v,changed,true,nullptr); assert(v.writes==1);
    updateSessionMute(&v,changed,false,nullptr); assert(!v.muted && !changed && v.writes==2);
    v.muted=TRUE; v.writes=0;
    updateSessionMute(&v,changed,true,nullptr); updateSessionMute(&v,changed,false,nullptr);
    assert(v.muted && !changed && v.writes==0); // preserve pre-existing mute
    v.muted=FALSE;
    updateSessionMute(&v,changed,true,nullptr); v.muted=FALSE; int before=v.writes;
    updateSessionMute(&v,changed,false,nullptr); assert(!changed && v.writes==before); // user's unmute
    v.fail=true; updateSessionMute(&v,changed,true,nullptr); assert(!changed && !v.muted);
    v.fail=false; updateSessionMute(&v,changed,true,nullptr); assert(changed && v.muted);
    v.fail=true; updateSessionMute(&v,changed,false,nullptr); assert(changed && v.muted);
    v.fail=false; updateSessionMute(&v,changed,false,nullptr); assert(!changed && !v.muted);
    puts("PASS: normal play, death, long native respawn, loading gap, respawn settling, minimum blackout, disable recovery, audio mute/restore, existing mute, user unmute, failed mute");
}
