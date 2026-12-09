// AmigaOS 4 application.library registration for SingleCopy, behind plain C
// types. os4_app.cpp is the only file that includes the AmigaOS SDK headers,
// and it includes no C++ standard headers: gcc 15 for PPC fails on standard
// library templates instantiated after those SDK headers.
#pragma once

namespace tabletop {

// A plain C struct (no default member values: gcc 15 for PPC crashes on
// them after the SDK headers). Create it zeroed: new Os4App().
struct Os4App {
    void* base;  // Library*
    void* iface; // ApplicationIFace*
    unsigned id;
    void* port;  // MsgPort*
};

// Registers a unique application. False: another copy is already running
// (it is sent a message that brings it to the front).
bool os4AppClaim(Os4App& a, const char* id, const char* urlId, const char* description);
void os4AppRelease(Os4App& a);
// True when a second copy asked this one to come to the front.
bool os4AppWantsFront(Os4App& a);

} // namespace tabletop
