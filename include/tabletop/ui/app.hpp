// The program shell every game shares: one copy at a time, the window with a
// fixed logical size scaled to fit, and the frame loop (at most 60 frames a
// second). From Pioneer Strategy Game.
#pragma once
#include <SDL3/SDL.h>

#include <string>

namespace tabletop {

struct AppInfo {
    std::string title;  // window title and messages, e.g. "Card Table"
    std::string id;     // no spaces: lock and mutex names, AmigaOS application name, e.g. "CardTable"
    std::string urlId;  // AmigaOS application.library URL identifier, e.g. "cardtable.game"
    int width = 1280, height = 720; // logical size; the window scales it with letterboxing
};

// Only one copy of a game runs at a time. A second copy brings the first to
// the front (Windows, AmigaOS) or says it is already running (Linux), and
// quits.
class SingleCopy {
public:
    explicit SingleCopy(const AppInfo& info) : info_(info) {}
    ~SingleCopy();
    SingleCopy(const SingleCopy&) = delete;
    SingleCopy& operator=(const SingleCopy&) = delete;
    bool claim(); // false: another copy is running, so quit
    void poll(SDL_Window* window); // each frame (AmigaOS: a second copy raises this one)

private:
    void tell() const;
    AppInfo info_;
    void* handle_ = nullptr; // Windows mutex
    void* os4_ = nullptr;    // AmigaOS registration (Os4App, src/ui/os4_app.h)
    int fd_ = -1;            // Linux lock file
};

// What the frame loop drives: a game's application object.
class Screen {
public:
    virtual ~Screen() = default;
    virtual void handleEvent(const SDL_Event& e) = 0; // already in logical coordinates
    virtual void frame(double dt) = 0;                // draw one frame and present it
    virtual bool wantsQuit() const = 0;
};

// Opens the window and renderer. Honours --renderer NAME. On AmigaOS the
// renderer order is opengles2, opengl, software (SDL's own first choice
// there, compositing, draws no filled shapes).
bool openWindow(const AppInfo& info, int argc, char** argv, SDL_Window** window, SDL_Renderer** renderer);

// Runs frames until screen.wantsQuit(). It follows the window's current
// renderer, so a game may replace the one it was given. --perf (in argv)
// prints how long a frame takes to draw every 3 seconds.
void runLoop(SDL_Window* window, SDL_Renderer* renderer, SingleCopy* single, Screen& screen, int argc, char** argv);

} // namespace tabletop
