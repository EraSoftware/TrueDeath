#define NOMINMAX
#include "vendor/vise/vise.h"
#include "death_state.h"
#include "game_audio.h"
#include "test_npc.h"
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstring>

// The test build injects a non-threaded audio fake; release builds use WASAPI.
#ifndef TRUEDEATH_AUDIO_BACKEND
#define TRUEDEATH_AUDIO_BACKEND GameAudio
#endif
namespace {
using AudioBackend=TRUEDEATH_AUDIO_BACKEND;
struct Plugin {
    const vise_host_api_v1* host=nullptr;
    vise_handle_t tick{},hud{},key{};
    AudioBackend* audio=nullptr;
    DeathState state;
    TestNpc tester;
    std::atomic<bool> enabled{true},cover{false},reset{false},closing{true};
    bool nativesReady=false,loggedFailure=false;
} mod;

constexpr uint64_t playerPedId=0x6471F11FF69D8A77ull;
constexpr uint64_t entityExists=0xD1F0E9882BD42914ull;
constexpr uint64_t deadOrDying=0x7736AFC7CCE82124ull;
vise_str_view_t view(const char* s) { return {s,std::strlen(s)}; }
void log(vise_log_level_t level,const char* s) {
    if (mod.host && mod.host->log) mod.host->log(mod.host->ctx,level,view(s));
}
bool capability(const char* name) {
    int32_t present=0;
    return mod.host->query_capability(mod.host->ctx,view(name),&present)==VISE_OK && present;
}
double seconds() {
#ifdef TRUEDEATH_TESTING
    extern double testSeconds;
    return testSeconds;
#else
    return GetTickCount64()/1000.0;
#endif
}
// Entity handles span two consecutive 64-bit cells in the game's script ABI.
bool playerState(bool& valid,bool& dead,TestNpc::Handle* player=nullptr) {
    valid=dead=false;
    vise_native_ctx_v1 c{}; c.size=sizeof c;
    if (mod.host->invoke_native(mod.host->ctx,playerPedId,&c)!=VISE_OK || c.return_count<2) return false;
    const uint64_t lo=c.returns[0],hi=c.returns[1];
    if (player) *player={lo,hi};
    if (!lo && !hi) return true;
    c={}; c.size=sizeof c; c.arg_count=2; c.args[0]=lo; c.args[1]=hi;
    if (mod.host->invoke_native(mod.host->ctx,entityExists,&c)!=VISE_OK || c.return_count<1) return false;
    if (!c.returns[0]) return true;
    valid=true;
    c={}; c.size=sizeof c; c.arg_count=3; c.args[0]=lo; c.args[1]=hi; c.args[2]=1;
    if (mod.host->invoke_native(mod.host->ctx,deadOrDying,&c)!=VISE_OK || c.return_count<1) return false;
    dead=c.returns[0]!=0; return true;
}
void VISE_CALL tick(void*,double) {
    try {
        if (mod.closing.load()) return;
        if (mod.reset.exchange(false) || !mod.enabled.load()) {
            mod.state.reset(); mod.cover=false;
            if (mod.audio) mod.audio->setMuted(false);
        }
        if (!mod.enabled.load() && !mod.tester.hasWork()) return;
        if (!mod.nativesReady) {
            if (!capability("natives")) return;
            mod.nativesReady=true;
        }
        bool valid=false,dead=false; TestNpc::Handle player{};
        if (!playerState(valid,dead,&player)) {
            if (!mod.loggedFailure) { log(VISE_LOG_WARN,"TrueDeath: player native unavailable; keeping last blackout state until calls recover."); mod.loggedFailure=true; }
            return;
        }
        mod.loggedFailure=false;
        mod.tester.step(mod.host,player,valid,dead,seconds());
        if (!mod.enabled.load()) return;
        bool cover=mod.state.update(true,valid,dead,seconds());
        // A window-thread disable takes precedence over this script-thread update.
        cover=cover && mod.enabled.load(); mod.cover=cover;
        if (mod.audio) mod.audio->setMuted(cover);
    } catch (...) {
        mod.cover=false; if (mod.audio) mod.audio->setMuted(false);
        log(VISE_LOG_ERROR,"TrueDeath: tick failed; blackout cleared.");
    }
}
// VISE invokes this on its render thread. No game natives or audio calls here.
void VISE_CALL draw(void*,const vise_draw_api_v1* api) {
    if (mod.closing.load() || !mod.enabled.load() || !mod.cover.load()) return;
    if (!api || api->size<offsetof(vise_draw_api_v1,draw_rect)+sizeof(api->draw_rect) || !api->draw_rect) return;
    if (!std::isfinite(api->viewport_width) || !std::isfinite(api->viewport_height) || api->viewport_width<=0 || api->viewport_height<=0) return;
    api->draw_rect(api->ctx,0,0,api->viewport_width,api->viewport_height,0,0,0,1,0);
}
// Window-thread callback: atomics only. Audio's enabled gate also clears mute
// on its next wake (up to 250 ms), even if script updates pause in a menu.
void VISE_CALL key(void*,uint32_t code,int32_t down,uint32_t modifiers) {
    if (mod.closing.load() || !down || (modifiers&VISE_KEY_MOD_REPEAT)) return;
    constexpr uint32_t combo=VISE_KEY_MOD_CTRL|VISE_KEY_MOD_SHIFT;
    if ((modifiers&combo)!=combo) return;
    if (code=='H') { mod.tester.spawnRequested=true; return; }
    if (code=='J') { mod.tester.clearRequested=true; return; }
    if (code!='D') return;
    bool old=mod.enabled.load();
    while (!mod.enabled.compare_exchange_weak(old,!old)) {}
    mod.reset=true; mod.cover=false;
}
void cleanup() {
    mod.closing=true; mod.enabled=false; mod.cover=false;
    if (mod.host) {
        if (vise_handle_valid(mod.key)) mod.host->unregister_key(mod.host->ctx,mod.key);
        if (vise_handle_valid(mod.hud)) mod.host->unregister_hud(mod.host->ctx,mod.hud);
        if (vise_handle_valid(mod.tick)) mod.host->unregister_tick(mod.host->ctx,mod.tick);
    }
    mod.key={}; mod.hud={}; mod.tick={};
    if (mod.host && (mod.tester.attacker.valid() || mod.tester.pending))
        log(VISE_LOG_WARN,"TrueDeath test NPC: unloaded with an active test spawn; use Ctrl+Shift+J before unloading to remove it. Queued game spawns cannot be cancelled.");
    mod.tester.reset();
    if (mod.audio) { mod.audio->setMuted(false); mod.audio->shutdown(); delete mod.audio; mod.audio=nullptr; }
    mod.state.reset(); mod.host=nullptr; mod.nativesReady=mod.loggedFailure=false;
}
}
VISE_PLUGIN_ENTRY(const vise_host_api_v1* host,vise_plugin_info_v1* info) {
    if (!host || !info) return VISE_ERR_INVALID_ARG;
    if (!vise_host_compatible(host)) return VISE_ERR_ABI_MISMATCH;
    if (mod.host) return VISE_ERR_ALREADY_REGISTERED;
    if (!host->query_capability || !host->invoke_native || !host->register_tick || !host->unregister_tick ||
        !host->register_hud || !host->unregister_hud || !host->register_key || !host->unregister_key) return VISE_ERR_NOT_SUPPORTED;
    try {
        mod.host=host;
        if (!capability("script_tick") || !capability("overlay_draw") || !capability("keyboard")) { cleanup(); return VISE_ERR_NOT_SUPPORTED; }
        info->size=sizeof *info; info->abi_major=VISE_ABI_MAJOR; info->abi_minor=VISE_ABI_MINOR;
        info->name=view("TrueDeath: VISE"); info->version=view("0.2.0"); info->author=view("EraSoftware");
        mod.enabled=true; mod.cover=false; mod.reset=false; mod.closing=false;
        mod.tester.reset();
        mod.audio=new AudioBackend(&mod.enabled);
        if (!mod.audio->start()) { cleanup(); return VISE_ERR_INTERNAL; }
        auto status=host->register_key(host->ctx,key,nullptr,&mod.key);
        if (status==VISE_OK) status=host->register_hud(host->ctx,draw,nullptr,&mod.hud);
        if (status==VISE_OK) status=host->register_tick(host->ctx,tick,nullptr,&mod.tick);
        if (status!=VISE_OK) { cleanup(); return status; }
        log(VISE_LOG_INFO,"TrueDeath: VISE 0.2.0 for VISE 0.8.0: Ctrl+Shift+D toggle, Ctrl+Shift+H hostile test NPC, Ctrl+Shift+J clear test NPC. Normal respawn unchanged.");
        return VISE_OK;
    } catch (...) { cleanup(); return VISE_ERR_INTERNAL; }
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (mod.host!=host) return;
    cleanup();
}
