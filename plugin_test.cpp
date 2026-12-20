// Offline VISE host-table tests. No game, real audio session or worker thread is used.
#include <atomic>
struct FakeAudio {
    static inline int starts=0,stops=0;
    const std::atomic<bool>* gate; bool wanted=false;
    explicit FakeAudio(const std::atomic<bool>* enabled):gate(enabled) {}
    bool start() { ++starts; return true; }
    void setMuted(bool v) { wanted=v; }
    bool muted() const { return wanted && gate->load(); }
    void shutdown() { ++stops; wanted=false; }
};
#define TRUEDEATH_AUDIO_BACKEND FakeAudio
#define TRUEDEATH_TESTING
namespace { double testSeconds=0; }
#include "TrueDeath.cpp"
#include <cassert>
#include <string>
namespace fake {
bool nativeCap=true,overlayCap=true,valid=true,alive=true,nativeError=false;
int failRegistration=0,nativeCalls=0,rectangles=0,keyRemovals=0,hudRemovals=0,tickRemovals=0;
bool spawnArrived=false,spawnAccepted=true,spawnNeverArrives=false,ambiguousSpawn=false;
bool deleteRefused=false;
int spawnCalls=0,combatCalls=0,weaponCalls=0,deleteCalls=0;
std::array<uint64_t,11> nearbyList{};
constexpr uint64_t spawnHash=0x5649534550454431ull,giveHash=0x564953454954454Dull;
vise_tick_fn tickFn=nullptr; vise_hud_fn hudFn=nullptr; vise_key_fn keyFn=nullptr;
std::string lastLog;
vise_status_t VISE_CALL invoke(void*,uint64_t hash,vise_native_ctx_v1* c) {
    ++nativeCalls;
    assert(c && c->size==sizeof *c && c->flags==0);
    if (nativeError) return VISE_ERR_UNAVAILABLE;
    if (hash==spawnHash) {
        assert(c->arg_count==4 && c->args[0]==TestNpc::model);
        TestNpc::Vec at{}; std::memcpy(&at,c->args+1,sizeof at);
        assert(at.x==0 && at.y==17 && at.z==0);
        ++spawnCalls; spawnArrived=spawnAccepted && !spawnNeverArrives;
        c->return_count=1; c->returns[0]=spawnAccepted; return VISE_OK;
    }
    if (hash==0x8173B594DC070A03ull) {
        assert(c->arg_count==4 && c->args[3]==uint64_t(-1));
        nearbyList={}; nearbyList[2]=spawnArrived?(ambiguousSpawn?3:2):1;
        nearbyList[5]=0x55; nearbyList[6]=0x66; // pre-existing matching model must never be tasked
        nearbyList[7]=0x99; nearbyList[8]=0xAA;
        nearbyList[9]=0xBB; nearbyList[10]=0xCC;
        *reinterpret_cast<uint64_t*>(c->args[2])=reinterpret_cast<uint64_t>(nearbyList.data());
        return VISE_OK;
    }
    if (hash==0x4F1ED7B7E7660CD7ull || hash==0x6C660BB25792A0F9ull) {
        TestNpc::Vec at{0,17,0,0}; c->return_count=2; std::memcpy(c->returns,&at,sizeof at); return VISE_OK;
    }
    if (hash==0x6DEF2C9A2589560Cull) { c->return_count=1; c->returns[0]=TestNpc::model; return VISE_OK; }
    if (hash==0xF8453B7B0E991B7Bull) {
        assert(c->arg_count==8 && c->args[0]==0x99 && c->args[1]==0xAA);
        assert(c->args[2]==0x1122334455667788ull && c->args[3]==0x8877665544332211ull);
        ++combatCalls; return VISE_OK;
    }
    if (hash==giveHash) { assert(c->arg_count==4 && c->args[0]==0x99 && c->args[2]==0x5875B5DCu); ++weaponCalls; c->return_count=1; c->returns[0]=1; return VISE_OK; }
    if (hash==0x9268240B607556B2ull || hash==0xF043FD1068E2C789ull || hash==0xF7D1A79123E63D77ull) {
        assert(c->args[0]==0x99 && c->args[1]==0xAA); return VISE_OK;
    }
    if (hash==0x42E65B68B32C7387ull) {
        auto* ref=reinterpret_cast<TestNpc::Handle*>(c->args[0]);
        assert(ref->lo==0x99 && ref->hi==0xAA);
        if (deleteRefused) return VISE_OK;
        *ref={}; ++deleteCalls; spawnArrived=false; return VISE_OK;
    }
    if (hash==entityExists && c->args[0]==0x99) { c->return_count=1; c->returns[0]=spawnArrived; return VISE_OK; }
    if (hash==playerPedId) {
        assert(c->arg_count==0); c->return_count=2;
        c->returns[0]=valid?0x1122334455667788ull:0;
        c->returns[1]=valid?0x8877665544332211ull:0;
    } else {
        assert(c->args[0]==0x1122334455667788ull && c->args[1]==0x8877665544332211ull);
        c->return_count=1;
        if (hash==entityExists) { assert(c->arg_count==2); c->returns[0]=valid; }
        else { assert(hash==deadOrDying && c->arg_count==3 && c->args[2]==1); c->returns[0]=!alive; }
    }
    return VISE_OK;
}
vise_host_api_v1 host() {
    vise_host_api_v1 h{}; h.size=sizeof h; h.abi_major=VISE_ABI_MAJOR; h.abi_minor=VISE_ABI_MINOR;
    h.log=[](void*,vise_log_level_t,vise_str_view_t s) { lastLog.assign(s.data,s.len); };
    h.query_capability=[](void*,vise_str_view_t name,int32_t* out)->vise_status_t {
        std::string s(name.data,name.len);
        *out=s=="natives"?nativeCap:s=="overlay_draw"?overlayCap:(s=="keyboard" || s=="script_tick");
        return VISE_OK;
    };
    h.invoke_native=invoke;
    h.resolve_native_name=[](void*,vise_str_view_t name,uint64_t* out)->vise_status_t {
        std::string s(name.data,name.len);
        *out=s=="VISE::_CREATE_PED"?spawnHash:s=="VISE::_GIVE_ITEM_TO_PED"?giveHash:0;
        return *out?VISE_OK:VISE_ERR_NOT_FOUND;
    };
    h.register_key=[](void*,vise_key_fn f,void*,vise_handle_t* out)->vise_status_t {
        if (failRegistration==1) return VISE_ERR_UNAVAILABLE;
        keyFn=f; *out={1,1}; return VISE_OK;
    };
    h.register_hud=[](void*,vise_hud_fn f,void*,vise_handle_t* out)->vise_status_t {
        if (failRegistration==2) return VISE_ERR_UNAVAILABLE;
        hudFn=f; *out={2,1}; return VISE_OK;
    };
    h.register_tick=[](void*,vise_tick_fn f,void*,vise_handle_t* out)->vise_status_t {
        if (failRegistration==3) return VISE_ERR_UNAVAILABLE;
        tickFn=f; *out={3,1}; return VISE_OK;
    };
    h.unregister_key=[](void*,vise_handle_t v)->vise_status_t { assert(v.id==1); ++keyRemovals; keyFn=nullptr; return VISE_OK; };
    h.unregister_hud=[](void*,vise_handle_t v)->vise_status_t { assert(v.id==2); ++hudRemovals; hudFn=nullptr; return VISE_OK; };
    h.unregister_tick=[](void*,vise_handle_t v)->vise_status_t { assert(v.id==3); ++tickRemovals; tickFn=nullptr; return VISE_OK; };
    return h;
}
void frame(double t) { testSeconds=t; tickFn(nullptr,.016); }
void render() {
    vise_draw_api_v1 d{}; d.size=sizeof d; d.viewport_width=1920; d.viewport_height=1080;
    d.draw_rect=[](void*,float x,float y,float w,float h,float r,float g,float b,float a,float rounding) {
        assert(x==0 && y==0 && w==1920 && h==1080 && r==0 && g==0 && b==0 && a==1 && rounding==0); ++rectangles;
    };
    int oldCalls=nativeCalls; hudFn(nullptr,&d); assert(nativeCalls==oldCalls);
}
}
int main() {
    static_assert(VISE_ABI_MAJOR==1 && VISE_ABI_MINOR==8,"TrueDeath targets the pinned VISE 0.8.0 ABI 1.8 SDK");
    using namespace fake;
    auto h=host(); vise_plugin_info_v1 info{};
    assert(vise_plugin_init(nullptr,&info)==VISE_ERR_INVALID_ARG);
    auto bad=h; bad.abi_major=99; assert(vise_plugin_init(&bad,&info)==VISE_ERR_ABI_MISMATCH);
    bad=h; bad.size=16; assert(vise_plugin_init(&bad,&info)==VISE_ERR_ABI_MISMATCH);
    bad=h; bad.abi_minor=7; assert(vise_plugin_init(&bad,&info)==VISE_ERR_ABI_MISMATCH);
    overlayCap=false; assert(vise_plugin_init(&h,&info)==VISE_ERR_NOT_SUPPORTED && !mod.host); overlayCap=true;
    bad=h; bad.unregister_hud=nullptr; assert(vise_plugin_init(&bad,&info)==VISE_ERR_NOT_SUPPORTED);
    for (int fail=1;fail<=3;++fail) {
        failRegistration=fail; int before=FakeAudio::stops;
        assert(vise_plugin_init(&h,&info)==VISE_ERR_UNAVAILABLE && !mod.host && !mod.audio);
        assert(!keyFn && !hudFn && !tickFn && FakeAudio::stops==before+1);
    }
    failRegistration=0; nativeCap=false;
    assert(vise_plugin_init(&h,&info)==VISE_OK);
    assert(info.abi_major==1 && info.abi_minor==8);
    assert(std::string(info.name.data,info.name.len)=="TrueDeath: VISE" && std::string(info.version.data,info.version.len)=="0.2.0");
    assert(vise_plugin_init(&h,&info)==VISE_ERR_ALREADY_REGISTERED);
    frame(0); assert(nativeCalls==0); // native readiness may arrive after plugin loading
    nativeCap=true; frame(1); render(); assert(rectangles==0 && !mod.audio->muted());
    alive=false; int before=nativeCalls; frame(2); render();
    assert(nativeCalls-before==3 && rectangles==1 && mod.audio->muted());
    valid=false; frame(5); render(); assert(rectangles==2 && mod.cover.load());
    valid=true; alive=true; frame(6); assert(mod.cover.load()); frame(6.2); assert(!mod.cover.load() && !mod.audio->muted());
    alive=false; frame(8); assert(mod.cover.load());
    nativeError=true; frame(9); assert(mod.cover.load());
    constexpr uint32_t combo=VISE_KEY_MOD_CTRL|VISE_KEY_MOD_SHIFT;
    before=nativeCalls;
    keyFn(nullptr,'D',1,combo|VISE_KEY_MOD_REPEAT); assert(mod.enabled.load());
    keyFn(nullptr,'D',1,0); assert(mod.enabled.load());
    keyFn(nullptr,'D',1,combo); assert(!mod.enabled.load() && !mod.cover.load() && !mod.audio->muted());
    assert(nativeCalls==before); frame(10); assert(nativeCalls==before);
    nativeError=false; keyFn(nullptr,'D',1,combo); frame(11); assert(mod.cover.load());
    alive=true; frame(12); frame(13.2);
    before=nativeCalls;
    keyFn(nullptr,'H',1,combo|VISE_KEY_MOD_REPEAT); keyFn(nullptr,'H',1,0);
    assert(!mod.tester.hasWork() && nativeCalls==before);
    keyFn(nullptr,'H',1,combo); assert(nativeCalls==before); frame(20);
    assert(spawnCalls==1 && mod.tester.pending && combatCalls==0);
    keyFn(nullptr,'H',1,combo); frame(20.05); assert(spawnCalls==1);
    frame(20.2); assert(!mod.tester.pending && mod.tester.attacker.lo==0x99 && combatCalls==1 && weaponCalls==1);
    keyFn(nullptr,'J',1,combo); frame(20.3); assert(deleteCalls==1 && !mod.tester.hasWork());
    keyFn(nullptr,'H',1,combo); frame(21); assert(spawnCalls==1); // three-second cooldown
    keyFn(nullptr,'H',1,combo); frame(24); frame(24.2); assert(combatCalls==2);
    mod.tester.nextAllowed=0; deleteRefused=true;
    keyFn(nullptr,'H',1,combo); frame(24.25); assert(spawnCalls==2 && mod.tester.attacker.valid());
    deleteRefused=false;
    alive=false; frame(24.3); assert(deleteCalls==2 && !mod.tester.hasWork() && mod.cover.load());
    alive=true; frame(27); frame(27.2);
    spawnNeverArrives=true; keyFn(nullptr,'H',1,combo); frame(30); frame(41);
    assert(!mod.tester.pending && combatCalls==2); spawnNeverArrives=false;
    ambiguousSpawn=true; keyFn(nullptr,'H',1,combo); frame(44); frame(44.2);
    assert(!mod.tester.pending && !mod.tester.attacker.valid() && combatCalls==2); ambiguousSpawn=false; spawnArrived=false;
    before=nativeCalls; frame(45); assert(nativeCalls-before==3); // no idle spawn scans
    alive=false; keyFn(nullptr,'H',1,combo); frame(46); assert(!mod.tester.pending);
    int stops=FakeAudio::stops; vise_plugin_shutdown(&h);
    assert(!mod.host && !mod.audio && !tickFn && !hudFn && !keyFn && FakeAudio::stops==stops+1);
    vise_plugin_shutdown(&h); assert(FakeAudio::stops==stops+1);
    assert(vise_plugin_init(&h,&info)==VISE_OK); vise_plugin_shutdown(&h);
    puts("PASS: VISE ABI/capabilities, registration rollback, delayed natives, handle packing, idle three-call budget, death/respawn, render isolation, recovery, test NPC spawn/pistol/combat, existing-NPC exclusion, cooldown, cleanup, timeout, ambiguous spawn, unload/reload");
}
