#pragma once
#include "vendor/vise/vise.h"
#include <windows.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <initializer_list>

// On-demand testing only. All methods except request flags run on VISE's script thread.
struct TestNpc {
    struct Handle {
        uint64_t lo=0,hi=0;
        bool valid() const { return lo || hi; }
        bool operator==(Handle b) const { return lo==b.lo && hi==b.hi; }
    };
    struct Vec { float x=0,y=0,z=0,pad=0; };
    static constexpr uint64_t model=0x708B2157705DF8BCull; // g_m_m_cmp_ccart_grd_00; VISE 0.8.0 ped catalog
    std::atomic<bool> spawnRequested{false},clearRequested{false};
    Handle attacker{},owner{};
    std::array<Handle,512> before{},scan{};
    size_t beforeCount=0;
    Vec point{};
    bool pending=false;
    double nextAllowed=0,deadline=0,nextPoll=0,nextCombat=0;
    bool hasWork() const { return pending || attacker.valid() || spawnRequested.load() || clearRequested.load(); }
    void reset() { spawnRequested=false; clearRequested=false; attacker={}; owner={}; pending=false; beforeCount=0; nextAllowed=deadline=nextPoll=nextCombat=0; }
    static void message(const vise_host_api_v1* h,const char* s) {
        if (h->log) h->log(h->ctx,VISE_LOG_INFO,{s,std::strlen(s)});
    }
    static bool call(const vise_host_api_v1* h,uint64_t id,std::initializer_list<uint64_t> args,vise_native_ctx_v1& c) {
        c={}; c.size=sizeof c; c.arg_count=static_cast<uint32_t>(args.size());
        size_t n=0; for (auto v:args) c.args[n++]=v;
        return h->invoke_native(h->ctx,id,&c)==VISE_OK;
    }
    static uint64_t number(float f) { uint32_t u=0; std::memcpy(&u,&f,4); return u; }
    static std::array<uint64_t,2> pack(Vec v) { std::array<uint64_t,2> r{}; std::memcpy(r.data(),&v,sizeof v); return r; }
    static Vec unpack(const vise_native_ctx_v1& c) { Vec v{}; if (c.return_count>=2) std::memcpy(&v,c.returns,sizeof v); return v; }
    static bool finite(Vec v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
    template<class T> static bool read(uint64_t p,T& value) {
        if (p<0x10000 || p>UINT64_MAX-sizeof value) return false;
        SIZE_T n=0; return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),&value,sizeof value,&n) && n==sizeof value;
    }
    bool nearby(const vise_host_api_v1* h,Handle player,std::array<Handle,512>& out,size_t& count) {
        alignas(16) uint64_t buffer[8]{}; vise_native_ctx_v1 c{};
        if (!call(h,0x8173B594DC070A03ull,{player.lo,player.hi,reinterpret_cast<uint64_t>(buffer),uint64_t(-1)},c)) return false;
        // Kerosene's verified the game managed-array layout; reads are bounds checked.
        uint64_t n=0;
        if (!buffer[0] || !read(buffer[0]+16,n) || n>out.size()) return false;
        if (n) {
            SIZE_T got=0; size_t bytes=size_t(n)*sizeof(Handle);
            if (!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(buffer[0]+40),out.data(),bytes,&got) || got!=bytes) return false;
        }
        count=size_t(n); return true;
    }
    static bool exists(const vise_host_api_v1* h,Handle p) {
        vise_native_ctx_v1 c{}; return p.valid() && call(h,0xD1F0E9882BD42914ull,{p.lo,p.hi},c) && c.return_count && c.returns[0];
    }
    bool remove(const vise_host_api_v1* h) {
        pending=false;
        if (attacker.valid() && !(attacker==owner) && exists(h,attacker)) {
            vise_native_ctx_v1 c{};
            call(h,0xF7D1A79123E63D77ull,{attacker.lo,attacker.hi,1,1},c);
            alignas(16) Handle ref=attacker;
            call(h,0x42E65B68B32C7387ull,{reinterpret_cast<uint64_t>(&ref)},c);
            if (exists(h,attacker)) return false;
        }
        attacker={}; owner={};
        return true;
    }
    void attack(const vise_host_api_v1* h,Handle player) {
        vise_native_ctx_v1 c{};
        call(h,0x9268240B607556B2ull,{attacker.lo,attacker.hi,1},c);
        call(h,0xF043FD1068E2C789ull,{attacker.lo,attacker.hi,1},c);
        // the game TASK_COMBAT_PED takes two 16-byte handles followed by four flags.
        if (!call(h,0xF8453B7B0E991B7Bull,{attacker.lo,attacker.hi,player.lo,player.hi,0,0,0,0},c))
            message(h,"TrueDeath test NPC: combat task failed; Ctrl+Shift+J removes the test NPC.");
    }
    void step(const vise_host_api_v1* h,Handle player,bool valid,bool dead,double now) {
        const bool spawn=spawnRequested.exchange(false);
        if (clearRequested.exchange(false)) {
            bool removed=remove(h);
            message(h,removed?"TrueDeath test NPC: cleared tracked attacker; an already queued spawn cannot be cancelled.":"TrueDeath test NPC: deletion failed; press Ctrl+Shift+J to retry.");
            return;
        }
        if (!valid || dead || (owner.valid() && !(owner==player))) {
            if (pending || attacker.valid()) remove(h);
            if (spawn) message(h,"TrueDeath test NPC: requires a living player.");
            return;
        }
        if (spawn && !pending && now>=nextAllowed) {
            nextAllowed=now+3;
            int32_t menu=0;
            if (h->is_menu_open && h->is_menu_open(h->ctx,&menu)==VISE_OK && menu) { message(h,"TrueDeath test NPC: close the VISE menu first."); return; }
            uint64_t create=0;
            const char* name="VISE::_CREATE_PED";
            if (!h->resolve_native_name || h->resolve_native_name(h->ctx,{name,std::strlen(name)},&create)!=VISE_OK || !create) {
                message(h,"TrueDeath test NPC: VISE 0.8.0 ped-spawn native is unavailable."); return;
            }
            if (!nearby(h,player,before,beforeCount)) { message(h,"TrueDeath test NPC: cannot snapshot nearby NPCs; spawn cancelled."); return; }
            if (!remove(h)) { message(h,"TrueDeath test NPC: old attacker could not be removed; no additional NPC was requested."); return; }
            owner=player;
            vise_native_ctx_v1 c{}; auto offset=pack(Vec{0,7,0,0});
            if (!call(h,0x4F1ED7B7E7660CD7ull,{player.lo,player.hi,offset[0],offset[1]},c) || c.return_count<2 || !finite(point=unpack(c))) {
                message(h,"TrueDeath test NPC: cannot determine spawn point."); return;
            }
            auto pos=pack(point);
            if (!call(h,create,{model,pos[0],pos[1],number(0)},c) || !c.return_count || !c.returns[0]) {
                message(h,"TrueDeath test NPC: VISE refused the spawn request; try again after model streaming settles."); return;
            }
            pending=true; deadline=now+10; nextPoll=now+.1;
            message(h,"TrueDeath test NPC: one attacker requested about seven metres ahead.");
        }
        if (pending && now>=nextPoll) {
            nextPoll=now+.1;
            if (now>deadline) { pending=false; message(h,"TrueDeath test NPC: spawn timed out; a late ambient spawn may still appear."); return; }
            size_t count=0; if (!nearby(h,player,scan,count)) return;
            Handle candidate{}; unsigned matches=0;
            for (size_t i=0;i<count;++i) {
                auto p=scan[i]; if (!p.valid() || p==player) continue;
                bool old=false; for (size_t j=0;j<beforeCount;++j) if (p==before[j]) { old=true; break; }
                if (old) continue;
                vise_native_ctx_v1 c{};
                if (!call(h,0x6DEF2C9A2589560Cull,{p.lo,p.hi},c) || !c.return_count || c.returns[0]!=model) continue;
                if (!call(h,0x6C660BB25792A0F9ull,{p.lo,p.hi,0},c) || c.return_count<2) continue;
                Vec at=unpack(c); if (!finite(at)) continue;
                float dx=at.x-point.x,dy=at.y-point.y,dz=at.z-point.z;
                if (dx*dx+dy*dy+dz*dz>36) continue;
                candidate=p; ++matches;
            }
            if (matches>1) { pending=false; message(h,"TrueDeath test NPC: multiple new matching NPCs; refusing to select an attacker."); return; }
            if (matches==1) {
                attacker=candidate; pending=false;
                uint64_t give=0; const char* name="VISE::_GIVE_ITEM_TO_PED";
                vise_native_ctx_v1 c{};
                bool armed=false;
                if (h->resolve_native_name(h->ctx,{name,std::strlen(name)},&give)==VISE_OK && give)
                    armed=call(h,give,{attacker.lo,attacker.hi,0x5875B5DCu,1},c) && c.return_count && c.returns[0]; // Klose K17 pistol
                if (!armed) message(h,"TrueDeath test NPC: pistol grant unavailable/refused; attacker may fight unarmed.");
                attack(h,player); nextCombat=now+1;
                message(h,"TrueDeath test NPC: new matching NPC assigned to attack the player.");
            }
        } else if (attacker.valid() && now>=nextCombat) {
            nextCombat=now+1;
            if (exists(h,attacker)) attack(h,player); else attacker={};
        }
    }
};
