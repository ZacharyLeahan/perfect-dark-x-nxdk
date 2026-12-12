// Keep SDL2 spellings shared with the desktop and nxdk backends.
#pragma once
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL.h>

// SDL3 identifies joysticks by instance ID. Perfect Dark stores an ordinal
// while walking the connected devices. Enumerations only occur on discovery.
static inline int SDL_NumJoysticks(void)
{
    int count = 0;
    SDL_free(SDL_GetJoysticks(&count));
    return count;
}
static inline SDL_JoystickID SDL_JoystickGetDeviceInstanceID(int index)
{
    int count = 0;
    SDL_JoystickID *ids = SDL_GetJoysticks(&count);
    SDL_JoystickID id = ids && index >= 0 && index < count ? ids[index] : 0;
    SDL_free(ids);
    return id;
}
#undef SDL_GameControllerOpen
#define SDL_GameControllerOpen(index) SDL_OpenGamepad(SDL_JoystickGetDeviceInstanceID(index))
#undef SDL_IsGameController
#define SDL_IsGameController(index) SDL_IsGamepad(SDL_JoystickGetDeviceInstanceID(index))
#define SDL_GameControllerNameForIndex(index) SDL_GetGamepadNameForID(SDL_JoystickGetDeviceInstanceID(index))
#define SDL_JoystickGetGUIDString SDL_GUIDToString
#define SDL_GameControllerHasRumble(pad) SDL_GetBooleanProperty(SDL_GetGamepadProperties(pad), SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false)
