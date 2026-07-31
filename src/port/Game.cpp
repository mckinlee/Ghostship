#include <libultraship.h>

#if !defined(__SWITCH__) && !defined(__WIIU__)
#include <SDL3/SDL_main.h>
#endif
#include <fast/interpreter.h>
#include "Engine.h"
#ifdef __EMSCRIPTEN__
#include <SDL3/SDL.h>
#include "port/web/WebUtils.h"
#endif

extern "C" {
#include "audio/external.h"
#include "game/game_init.h"
#include "sm64.h"
}

void alloc_pool() {
    static u64 pool[1024 * 1024 * 4];
    main_pool_init(pool, pool + sizeof(pool) / sizeof(pool[0]));
    gEffectsMemoryPool = mem_pool_init(0x4000, MEMORY_POOL_LEFT);
}

extern "C" void exec_display_list(SPTask* spTask) {
    GameEngine::ProcessGfxCommands((Gfx*)spTask->task.t.data_ptr);
}

void push_frame() {
    GameEngine::StartAudioFrame();
    GameEngine::Instance->StartFrame();
    thread5_iteration();
    GameEngine::EndAudioFrame();
#ifdef __EMSCRIPTEN__
    static uint64_t lastSync = 0;
    const uint64_t now = SDL_GetTicks();
    if (now - lastSync > 5000) {
        lastSync = now;
        WebCache_Save();
    }
#endif
}

#if defined(__APPLE__) && !defined(__IOS__)
#include <execinfo.h>
#include <csignal>
static void GhostshipCrashTrace(int sig) {
    void* frames[64];
    int n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, 2);
    _exit(128 + sig);
}
#endif

int main(int argc, char* argv[]) {
#if defined(__APPLE__) && !defined(__IOS__)
    signal(SIGSEGV, GhostshipCrashTrace);
    signal(SIGBUS, GhostshipCrashTrace);
#endif
#ifdef __EMSCRIPTEN__
    WebCache_Mount("/storage");
    WebCache_Load();
#endif
    GameEngine::Create(argc, argv);
    alloc_pool();
    audio_init();
    sound_init();
    thread5_game_loop();
    while (WindowIsRunning()) {
        push_frame();
    }
    GameEngine::Instance->Destroy();
    return 0;
}
