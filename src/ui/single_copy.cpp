// SingleCopy: one copy of a game at a time (Windows mutex, AmigaOS
// application.library through os4_app.cpp, Linux lock file).
#include "tabletop/ui/app.hpp"

#include <string>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__amigaos4__)
#include "os4_app.h"
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace tabletop {

#if defined(_WIN32)
static std::wstring widen(const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? static_cast<size_t>(n) : 1, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
    if (!w.empty() && w.back() == L'\0') w.pop_back();
    return w;
}
#endif

bool SingleCopy::claim() {
#if defined(_WIN32)
    const std::wstring name = widen("Local\\" + info_.id + "SingleCopy");
    HANDLE m = CreateMutexW(nullptr, TRUE, name.c_str());
    if (m && GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(m);
        if (HWND w = FindWindowW(L"SDL_app", widen(info_.title).c_str())) {
            if (IsIconic(w)) ShowWindow(w, SW_RESTORE);
            SetForegroundWindow(w);
            return false;
        }
        tell();
        return false;
    }
    handle_ = m;
    return true;
#elif defined(__amigaos4__)
    auto* a = new Os4App(); // zeroed
    os4_ = a;
    return os4AppClaim(*a, info_.id.c_str(), info_.urlId.c_str(), info_.title.c_str());
#else
    const char* dir = SDL_getenv("XDG_RUNTIME_DIR");
    std::string path = std::string(dir && *dir ? dir : "/tmp") + "/" + info_.id + "-" + std::to_string(getuid()) + ".lock";
    fd_ = open(path.c_str(), O_RDWR | O_CREAT, 0600);
    if (fd_ >= 0 && flock(fd_, LOCK_EX | LOCK_NB) != 0) {
        close(fd_);
        fd_ = -1;
        tell();
        return false;
    }
    return true; // no lock file possible: run anyway
#endif
}

SingleCopy::~SingleCopy() {
#if defined(_WIN32)
    if (handle_) CloseHandle(static_cast<HANDLE>(handle_));
#elif defined(__amigaos4__)
    if (auto* a = static_cast<Os4App*>(os4_)) {
        os4AppRelease(*a);
        delete a;
    }
#else
    if (fd_ >= 0) close(fd_);
#endif
}

void SingleCopy::poll(SDL_Window* window) {
#if defined(__amigaos4__)
    auto* a = static_cast<Os4App*>(os4_);
    if (a && os4AppWantsFront(*a)) {
        SDL_RestoreWindow(window);
        SDL_RaiseWindow(window);
    }
#else
    (void)window;
#endif
}

void SingleCopy::tell() const {
    const std::string msg = info_.title + " is already running.";
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, info_.title.c_str(), msg.c_str(), nullptr);
}

} // namespace tabletop
