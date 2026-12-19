#define NOMINMAX
#include "kerosene_addon.h"
#include "natives.h"
#include <cstdio>
#include "death_state.h"
#include "game_audio.h"
namespace {
const KeroseneApiV1* api=nullptr;
GameAudio* audio=nullptr;
DeathState state;
bool enabled=true;
KeroItem master=0;
void disable() { state.reset(); if (audio) audio->setMuted(false); }
void toggle(void*,int32_t v) { enabled=v!=0; if (!enabled) disable(); }
void off(void*,const KeroEventV1*) {
    enabled=false; disable(); api->item_set_toggle(api->context,master,0);
}
void recovery(void*,KeroHotkey,uint32_t event) {
    if (event!=KEROSENE_HOTKEY_DOWN) return;
    toggle(nullptr,enabled?0:1);
    api->item_set_toggle(api->context,master,enabled?1:0);
}
void info(void*,char* out,uint32_t cap) {
    if (!audio || !audio->ready()) snprintf(out,cap,"Audio initialization unavailable or pending");
    else snprintf(out,cap,"%d game audio session(s); %s",audio->count(),state.covering?"death blackout active":"ready");
}
void tick(void*,double) {
    if (!enabled) return;
    Entity player=PLAYER::PLAYER_PED_ID();
    const bool valid=player.valid() && ENTITY::DOES_ENTITY_EXIST(player);
    const bool dead=valid && PED::IS_PED_DEAD_OR_DYING(player,TRUE);
    bool cover=state.update(true,valid,dead,GetTickCount64()/1000.0);
    if (audio) audio->setMuted(cover);
    if (cover) drawRect(0,0,1,1,0x000000FF);
}
void cleanup() {
    disable();
    if (audio) { audio->shutdown(); delete audio; audio=nullptr; }
    api=nullptr;
}
}
KEROSENE_ADDON_MANIFEST("local.truedeath","TrueDeath","0.1.0",3);
extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out) return KEROSENE_ERROR;
    out->abi_major=KEROSENE_ADDON_ABI_MAJOR; out->abi_minor=3;
    snprintf(out->id,sizeof out->id,"local.truedeath");
    snprintf(out->name,sizeof out->name,"TrueDeath");
    snprintf(out->version,sizeof out->version,"0.1.0"); return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* a) {
    if (!a || a->abi_major!=KEROSENE_ADDON_ABI_MAJOR || !KEROSENE_API_HAS(a,register_hotkey)) return KEROSENE_UNSUPPORTED_ABI;
    if (!nativeExists(0x6471F11FF69D8A77ull) || !nativeExists(0x7736AFC7CCE82124ull) || !nativeExists(0xD1F0E9882BD42914ull)) return KEROSENE_ERROR;
    api=a; enabled=true; state.reset();
    audio=new GameAudio;
    if (!audio->start()) { cleanup(); return KEROSENE_ERROR; }
    void* c=a->context; KeroMenu page=a->menu_create(c,"TrueDeath");
    master=a->add_toggle(c,page,"Enabled","Solid black and muted game audio during death. Normal respawn timing and location.",1,toggle,nullptr);
    a->add_info(c,page,"Status","Audio affects this game process only; original session mute state is restored.",info,nullptr);
    a->subscribe(c,KEROSENE_EVENT_EFFECTS_OFF,off,nullptr);
    KeroHotkeyDescV1 key{}; key.size=sizeof key; key.id="toggle"; key.name="TrueDeath: toggle";
    key.description="Toggle the addon; clears the black screen and restores game audio when disabled.";
    key.key='D'; key.mods=KEROSENE_MOD_CTRL|KEROSENE_MOD_SHIFT;
    key.flags=KEROSENE_HOTKEY_IN_MENU|KEROSENE_HOTKEY_KEEP_FROM_GAME; key.callback=recovery;
    if (!a->register_hotkey(c,&key)) { cleanup(); return KEROSENE_ERROR; }
    if (a->register_tick(c,tick,nullptr)!=KEROSENE_OK) { cleanup(); return KEROSENE_ERROR; }
    a->notify(c,"TrueDeath loaded: normal respawn, black death screen and muted game audio.");
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown() { cleanup(); }
}

