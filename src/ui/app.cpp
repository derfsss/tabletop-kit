// The window and the frame loop. No system headers here: the AmigaOS ones
// (needed by single_copy.cpp) break ordinary C++ after them.
#include "tabletop/ui/app.hpp"

#include <cstdio>
#include <string>

namespace tabletop {

bool openWindow(const AppInfo& info, int argc, char** argv, SDL_Window** window, SDL_Renderer** renderer) {
#ifdef __amigaos4__
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengles2,opengl,software");
#endif
    for (int i = 1; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--renderer") SDL_SetHint(SDL_HINT_RENDER_DRIVER, argv[i + 1]);
    if (!SDL_CreateWindowAndRenderer(info.title.c_str(), info.width, info.height, SDL_WINDOW_RESIZABLE, window,
                                     renderer)) {
        SDL_Log("Could not open a window: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderLogicalPresentation(*renderer, info.width, info.height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(*renderer, 1);
    return true;
}

void runLoop(SDL_Window* window, SDL_Renderer* renderer, SingleCopy* single, Screen& screen, int argc, char** argv) {
    bool perf = false;
    for (int i = 1; i < argc; ++i) perf = perf || std::string(argv[i]) == "--perf";
    Uint64 perfWork = 0, perfStart = SDL_GetTicksNS();
    int perfFrames = 0;
    Uint64 last = SDL_GetTicksNS();
    while (!screen.wantsQuit()) {
        if (single) single->poll(window);
        // The window's current renderer: a game may replace it (e.g. when the
        // player picks another renderer in its settings).
        if (SDL_Renderer* current = SDL_GetRenderer(window)) renderer = current;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            SDL_ConvertEventToRenderCoordinates(renderer, &e);
            screen.handleEvent(e);
        }
        const Uint64 now = SDL_GetTicksNS();
        double dt = static_cast<double>(now - last) / 1e9;
        last = now;
        if (dt > 0.25) dt = 0.25;
        screen.frame(dt);
        // At most 60 frames a second, whether or not vsync waits: a board or
        // card game needs no more, and it keeps the CPU free (e.g. on AmigaOS).
        const Uint64 frameNS = 1000000000ull / 60;
        const Uint64 spent = SDL_GetTicksNS() - now;
        if (perf) {
            perfWork += spent;
            ++perfFrames;
            if (SDL_GetTicksNS() - perfStart > 3000000000ull) {
                std::printf("%d frames in 3 s, %.2f ms each to draw (%s)\n", perfFrames,
                            static_cast<double>(perfWork) / 1e6 / perfFrames, SDL_GetRendererName(renderer));
                std::fflush(stdout);
                perfWork = 0;
                perfFrames = 0;
                perfStart = SDL_GetTicksNS();
            }
        }
        if (spent < frameNS) SDL_DelayPrecise(frameNS - spent);
    }
}

} // namespace tabletop
