#pragma once
struct DeathState {
    bool covering = false, sawRespawn = false;
    double minimumUntil = 0, clearAt = 0;
    void reset() { covering=sawRespawn=false; minimumUntil=clearAt=0; }
    bool update(bool enabled,bool valid,bool dead,double now) {
        if (!enabled) { reset(); return false; }
        if (valid && dead) {
            if (!covering) { covering=true; minimumUntil=now+2.0; }
            sawRespawn=false;
        } else if (covering && valid) {
            if (!sawRespawn) { sawRespawn=true; clearAt=now+.15; }
            if (now>=minimumUntil && now>=clearAt) reset();
        }
        // An absent player during loading is not a confirmed respawn.
        return covering;
    }
};
