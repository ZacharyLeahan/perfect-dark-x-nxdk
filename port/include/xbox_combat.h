#ifndef PDX_XBOX_COMBAT_H
#define PDX_XBOX_COMBAT_H
#include <PR/ultratypes.h>
s32 inputXboxHoldSprint(void);
s32 inputXboxStickClicks(s32 pad);
bool xboxCombatInput(s32 pad, bool allowed, bool trigger);
bool xboxCombatBusy(void);
void xboxCombatMove(bool allowed, bool aiming, bool firing, f32 forward);
#endif
