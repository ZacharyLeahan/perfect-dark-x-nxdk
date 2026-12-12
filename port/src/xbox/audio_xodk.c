// SDL3 mixes the game's stereo PCM into XODK's Xbox APU playback device.
#ifdef XODK
#include <SDL3/SDL.h>
#include "audio.h"
#include "system.h"
#include "serial_xbox.h"

static SDL_AudioStream *stream;
static bool transitioning;
enum { bytesPerFrame = 4, queueLimit = 8192 * bytesPerFrame };

s32 audioInit(void)
{
    const SDL_AudioSpec format = { SDL_AUDIO_S16, 2, 22020 };
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, NULL, NULL);
    if (!stream || !SDL_ResumeAudioStreamDevice(stream)) {
        sysLogPrintf(LOG_ERROR, "XODK audio open failed: %s", SDL_GetError());
        if (stream) SDL_DestroyAudioStream(stream);
        stream = NULL;
        return -1;
    }
    serialPuts("PD-X: XODK APU audio stream open\n");
    return 0;
}

s32 audioGetBytesBuffered(void)
{
    int queued = stream ? SDL_GetAudioStreamQueued(stream) : 0;
    return queued > 0 ? queued : 0;
}

s32 audioGetSamplesBuffered(void)
{
    return audioGetBytesBuffered() / bytesPerFrame;
}

void audioSetNextBuffer(const s16 *samples, u32 bytes)
{
    if (!stream || !samples || !bytes || bytes > queueLimit) return;
    SDL_LockAudioStream(stream);
    if (!transitioning && audioGetBytesBuffered() <= queueLimit - (int)bytes) {
        SDL_PutAudioStreamData(stream, samples, (int)bytes);
    }
    SDL_UnlockAudioStream(stream);
}

void audioEndFrame(void)
{
    // SDL copies the completed mixer buffer when it is submitted.
}

void audioBeginStageTransition(s32 fromStage, s32 toStage)
{
    (void)fromStage;
    (void)toStage;
    if (!stream) return;
    SDL_LockAudioStream(stream);
    transitioning = true;
    SDL_ClearAudioStream(stream);
    SDL_UnlockAudioStream(stream);
}

void audioEndStageTransition(s32 stage)
{
    (void)stage;
    if (!stream) return;
    SDL_LockAudioStream(stream);
    transitioning = false;
    SDL_UnlockAudioStream(stream);
}

void audioStopForDashboard(void)
{
    if (!stream) return;
    audioBeginStageTransition(0, 0);
    SDL_PauseAudioStreamDevice(stream);
}
#endif
