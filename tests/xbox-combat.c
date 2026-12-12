/* Native API boundary tests: no emulator or ROM needed. */
#include "bss.h"
#include "game/bondgun.h"
#include "game/inv.h"
#include "system.h"
#include "types.h"
#include "xbox_combat.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

struct g_vars g_Vars;
struct mpplayerconfig g_PlayerConfigsArray[MAX_MPPLAYERCONFIGS];
static struct player player;
static struct playerstats stats;
static s32 clicks, attacks, holdSprint;
s32 inputXboxHoldSprint(void) { return holdSprint; }
static bool ownsweapon = true, ownsdual = true;

s32 inputXboxStickClicks(s32 pad)
{
    (void)pad;
    return clicks;
}
bool bgunIsLoaded(void) { return true; }
bool invHasSingleWeaponIncAllGuns(s32 weapon) { return weapon == WEAPON_UNARMED || ownsweapon; }
bool invHasDoubleWeaponIncAllGuns(s32 a, s32 b)
{
    (void)a;
    (void)b;
    return ownsdual;
}
void sysLogPrintf(s32 level, const char *fmt, ...)
{
    (void)level;
    (void)fmt;
}
void bgunEquipWeapon(s32 weapon) { player.gunctrl.switchtoweaponnum = weapon; }
bool bgunSetState(s32 hand, s32 state)
{
    assert(hand == HAND_RIGHT && state == HANDSTATE_ATTACK);
    assert(player.gunctrl.weaponnum == WEAPON_UNARMED);
    assert(player.hands[hand].gset.weaponfunc == FUNC_PRIMARY);
    player.hands[hand].state = state;
    attacks++;
    return true;
}

static bool tick(s32 held, bool allowed, bool trigger)
{
    clicks = held;
    g_Vars.lvframenum++;
    return xboxCombatInput(0, allowed, trigger);
}

/* Model the native switch's clip -> reserve -> clip accounting. */
static void finishSwitch(void)
{
    s32 weapon = player.gunctrl.switchtoweaponnum;
    assert(weapon >= 0);
    for (s32 h = 0; h < 2; h++) {
        player.ammoheldarr[1] += player.hands[h].loadedammo[0];
        player.hands[h].loadedammo[0] = 0;
        player.hands[h].state = HANDSTATE_IDLE;
        player.hands[h].inuse = h == 0 || player.gunctrl.dualwielding;
    }
    player.gunctrl.weaponnum = weapon;
    player.gunctrl.switchtoweaponnum = -1;
    if (weapon != WEAPON_UNARMED)
        for (s32 h = 0; h < 2; h++) {
            if (player.hands[h].inuse) {
                s32 count = player.ammoheldarr[1] < 8 ? player.ammoheldarr[1] : 8;
                player.hands[h].loadedammo[0] = count;
                player.ammoheldarr[1] -= count;
            }
        }
}

static void setup(void)
{
    memset(&player, 0, sizeof(player));
    memset(&stats, 0, sizeof(stats));
    g_Vars.currentplayer = &player;
    g_Vars.currentplayerstats = &stats;
    g_Vars.currentplayernum = 0;
    g_Vars.stagenum++;
    g_Vars.lvupdate60freal = 1;
    player.gunctrl.weaponnum = WEAPON_FALCON2;
    player.gunctrl.switchtoweaponnum = -1;
    player.gunctrl.prevweaponnum = WEAPON_UNARMED;
    player.gunctrl.ammotypes[0] = 1;
    player.hands[0].inuse = true;
    player.hands[0].state = player.hands[1].state = HANDSTATE_IDLE;
    player.hands[0].loadedammo[0] = 5;
    player.ammoheldarr[1] = 50;
    player.crouchpos = CROUCHPOS_STAND;
    ownsweapon = ownsdual = true;
    attacks = 0;
    tick(0, true, false);
}

static void finishSlap(s32 held)
{
    finishSwitch();
    assert(!tick(held, true, true));
    assert(attacks == 1);
    player.hands[0].state = HANDSTATE_IDLE; // native animation completed
    tick(held, true, false);
    finishSwitch();
    tick(held, true, false);
    assert(!xboxCombatBusy());
}

int main(void)
{
    setup();
    assert(!tick(2, true, true));
    assert(xboxCombatBusy());
    finishSlap(2);
    assert(player.gunctrl.weaponnum == WEAPON_FALCON2);
    assert(player.hands[0].loadedammo[0] == 5 && player.ammoheldarr[1] == 50);
    for (s32 i = 0; i < 120; i++)
        tick(2, true, false);
    assert(attacks == 1 && !xboxCombatBusy()); // holding does not repeat

    setup();
    player.gunctrl.dualwielding = true;
    player.hands[1].inuse = true;
    player.hands[1].loadedammo[0] = 3;
    tick(2, true, false);
    player.ammoheldarr[1] += 10; // pickup during slap must survive
    finishSlap(0);
    assert(player.gunctrl.dualwielding);
    assert(player.hands[0].loadedammo[0] == 5 && player.hands[1].loadedammo[0] == 3);
    assert(player.ammoheldarr[1] == 60);

    setup();
    tick(2, true, false);
    finishSwitch();
    tick(0, true, false);
    ownsweapon = ownsdual = false; // disarm must not resurrect inventory
    player.hands[0].state = HANDSTATE_IDLE;
    tick(0, true, false);
    finishSwitch();
    tick(0, true, false);
    assert(player.gunctrl.weaponnum == WEAPON_UNARMED && !player.gunctrl.dualwielding);
    assert(!xboxCombatBusy());

    setup();
    tick(2, false, false);
    tick(2, true, false);
    assert(!xboxCombatBusy()); // a click in a menu is consumed
    tick(0, true, false);
    tick(2, true, false);
    assert(xboxCombatBusy());
    player.isdead = true;
    tick(2, false, false);
    assert(!xboxCombatBusy());

    setup();
    tick(1, true, false);
    for (s32 i = 0; i < 20; i++) {
        player.speedforwards = 1;
        player.speedsideways = .5f;
        xboxCombatMove(true, false, false, 70);
    }
    assert(fabsf(player.speedforwards - 1.35f) < .0001f);
    assert(fabsf(player.speedsideways - .675f) < .0001f);
    player.speedforwards = 1;
    xboxCombatMove(true, true, false, 70);
    assert(player.speedforwards == 1); // aiming cancels
    tick(0, true, false);
    tick(1, true, false);
    player.speedforwards = 1;
    xboxCombatMove(true, false, true, 70);
    assert(player.speedforwards == 1); // firing cancels
    tick(0, true, false);
    tick(1, true, false);
    player.speedforwards = 1;
    xboxCombatMove(true, false, false, 0);
    assert(player.speedforwards == 1); // stopping cancels
    setup();
    holdSprint = true;
    tick(1, true, false);
    player.speedforwards = 1;
    xboxCombatMove(true, false, false, 70);
    assert(player.speedforwards > 1);
    tick(0, true, false);
    player.speedforwards = 1;
    xboxCombatMove(true, false, false, 70);
    assert(player.speedforwards == 1); // releasing the stick cancels immediately
    tick(1, false, false);
    tick(1, true, false);
    player.speedforwards = 1;
    xboxCombatMove(true, false, false, 70);
    assert(player.speedforwards == 1); // leaving a menu requires a fresh press
    puts("Combat invariants passed: one slap, clip/reserve conservation, pickups, dual wield, disarm, "
         "lifecycle, toggle and hold sprint, cancellation.");
    return 0;
}
