/* Xbox stick-click actions. Native gun switching, attack animation/hit handling,
 * ammo accounting and movement collision stay in charge. */
#include "bss.h"
#include "constants.h"
#include "data.h"
#include "game/bondgun.h"
#include "game/inv.h"
#include "system.h"
#include "types.h"
#include "xbox_combat.h"
#include <math.h>
#include <string.h>
#include <ultra64.h>

struct combatstate {
    struct player *owner;
    s32 stage, frame, held, phase, weapon, dual, prevweapon, prevdual, invert;
    s32 clips[2][2];
    bool sprint;
    f32 blend, elapsed, cooldown;
};
static struct combatstate states[4];
static struct combatstate *current(void) { return &states[g_Vars.currentplayernum]; }

static void restore(struct combatstate *s)
{
    if (!invHasSingleWeaponIncAllGuns(s->weapon))
        s->weapon = WEAPON_UNARMED;
    if (s->weapon == WEAPON_UNARMED || !invHasDoubleWeaponIncAllGuns(s->weapon, s->weapon))
        s->dual = false;
    g_Vars.currentplayer->gunctrl.dualwielding = s->dual;
    bgunEquipWeapon(s->weapon);
    s->phase = 3;
    s->elapsed = 0;
}

bool xboxCombatInput(s32 pad, bool allowed, bool trigger)
{
    struct player *p = g_Vars.currentplayer;
    struct combatstate *s = current();
    s32 held = inputXboxStickClicks(pad), pressed = held & ~s->held;
    if (s->owner != p || s->stage != g_Vars.stagenum || g_Vars.lvframenum < s->frame || p->isdead) {
        memset(s, 0, sizeof(*s));
        s->owner = p;
        s->stage = g_Vars.stagenum;
        pressed = 0; // Never synthesize a fresh click across a life/level boundary.
    }
    s->frame = g_Vars.lvframenum;
    s->held = held;
    if (!allowed) {
        s->sprint = false;
        s->blend = 0;
        return s->phase ? false : trigger;
    }
    f32 dt = g_Vars.lvupdate60freal / 60.f;
    s->cooldown = fmaxf(0, s->cooldown - dt);
    if (pressed & 1)
        s->sprint = inputXboxHoldSprint() || !s->sprint;
    if (!(held & 1) && inputXboxHoldSprint())
        s->sprint = false;
    if ((pressed & 2) && !s->phase && !s->cooldown && bgunIsLoaded() && p->gunctrl.switchtoweaponnum == -1 &&
        p->hands[HAND_RIGHT].state == HANDSTATE_IDLE &&
        (!p->hands[HAND_LEFT].inuse || p->hands[HAND_LEFT].state == HANDSTATE_IDLE) &&
        p->gunctrl.weaponnum >= WEAPON_UNARMED && p->gunctrl.weaponnum <= WEAPON_PSYCHOSISGUN) {
        s->weapon = p->gunctrl.weaponnum;
        s->dual = p->gunctrl.dualwielding;
        s->prevweapon = p->gunctrl.prevweaponnum;
        s->prevdual = p->gunctrl.prevwasdualwielding;
        s->invert = p->gunctrl.invertgunfunc;
        for (s32 h = 0; h < 2; h++)
            for (s32 a = 0; a < 2; a++)
                s->clips[h][a] = p->hands[h].loadedammo[a];
        p->gunctrl.dualwielding = false;
        bgunEquipWeapon(WEAPON_UNARMED);
        s->phase = 1;
        s->elapsed = 0;
        s->sprint = false;
        s->blend = 0;
        sysLogPrintf(LOG_NOTE, "quick slap: begin weapon=%d dual=%d", s->weapon, s->dual);
    }
    if (!s->phase)
        return trigger;
    s->elapsed += dt;
    if (s->phase <= 2 && p->gunctrl.weaponnum == WEAPON_UNARMED) {
        /* Select unarmed primary (punch) without changing the saved function choice. */
        p->gunctrl.invertgunfunc =
            (g_PlayerConfigsArray[g_Vars.currentplayerstats->mpindex].gunfuncs[0] & 1) != 0;
    }
    if (s->phase == 1 && p->gunctrl.weaponnum == WEAPON_UNARMED && bgunIsLoaded() &&
        p->gunctrl.switchtoweaponnum == -1 && p->hands[HAND_RIGHT].state == HANDSTATE_IDLE) {
        p->hands[HAND_RIGHT].gset.weaponfunc = FUNC_PRIMARY;
        if (bgunSetState(HAND_RIGHT, HANDSTATE_ATTACK)) {
            s->phase = 2;
            s->elapsed = 0;
        }
    } else if (s->phase == 2 && p->hands[HAND_RIGHT].state == HANDSTATE_IDLE) {
        restore(s);
    } else if (s->phase == 3 && p->gunctrl.weaponnum == s->weapon && bgunIsLoaded() &&
               p->gunctrl.switchtoweaponnum == -1 && p->hands[HAND_RIGHT].state == HANDSTATE_IDLE &&
               (!s->dual || p->hands[HAND_LEFT].state == HANDSTATE_IDLE)) {
        /* Native switches unload/reload clips through reserve ammo. Reconcile the
         * clips against reserve rather than writing an old total over pickups. */
        if (s->weapon != WEAPON_UNARMED)
            for (s32 h = 0; h < 2; h++)
                if (p->hands[h].inuse) {
                    for (s32 a = 0; a < 2; a++) {
                        s32 type = p->gunctrl.ammotypes[a];
                        if (type > 0 && type < 33) {
                            s32 want = s->clips[h][a], have = p->hands[h].loadedammo[a];
                            if (want > have + p->ammoheldarr[type])
                                want = have + p->ammoheldarr[type];
                            p->ammoheldarr[type] -= want - have;
                            p->hands[h].loadedammo[a] = want;
                        }
                    }
                }
        p->gunctrl.prevweaponnum = s->prevweapon;
        p->gunctrl.prevwasdualwielding = s->prevdual;
        p->gunctrl.invertgunfunc = s->invert;
        sysLogPrintf(LOG_NOTE, "quick slap: restored weapon=%d clips=%d,%d", s->weapon,
                     p->hands[0].loadedammo[0], p->hands[1].loadedammo[0]);
        s->phase = 0;
        s->cooldown = .25f;
    }
    if (s->elapsed > 5.f) {
        if (s->phase != 3)
            restore(s);
        else {
            s->phase = 0;
            s->cooldown = .5f;
            sysLogPrintf(LOG_WARNING, "quick slap: switch timeout");
        }
    }
    return false; // One native attack, never a held-trigger stream or gun shot.
}

bool xboxCombatBusy(void) { return current()->phase != 0; }
void xboxCombatMove(bool allowed, bool aiming, bool firing, f32 forward)
{
    struct combatstate *s = current();
    struct player *p = g_Vars.currentplayer;
    if (!allowed || aiming || firing || s->phase || forward <= 15.f || p->crouchpos != CROUCHPOS_STAND) {
        s->sprint = false;
        s->blend = 0;
    }
    if (!s->sprint)
        s->blend = 0;
    if (s->sprint)
        s->blend = fminf(1.f, s->blend + g_Vars.lvupdate60freal / 9.f);
    f32 factor = 1.f + .35f * s->blend;
    p->speedforwards *= factor;
    p->speedsideways *= factor;
}
