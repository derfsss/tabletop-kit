// See os4_app.h. Compiled on AmigaOS 4 only.
#include "os4_app.h"

#include <proto/exec.h>
#include <interfaces/application.h>
#include <libraries/application.h>

namespace tabletop {

bool os4AppClaim(Os4App& a, const char* id, const char* urlId, const char* description) {
    // A unique application can be registered only once: a second registration
    // fails, and the running copy is sent an APPLIBMT_Unique message. SDL
    // registers its own (not unique) application too; ours has its own name,
    // so the two don't meet.
    Library* base = IExec->OpenLibrary("application.library", 53);
    a.base = base;
    ApplicationIFace* app = 0;
    if (base) app = reinterpret_cast<ApplicationIFace*>(IExec->GetInterface(base, "application", 2, 0));
    a.iface = app;
    if (!app) return true; // no application.library: run anyway
    a.id = app->RegisterApplication(id, REGAPP_URLIdentifier, urlId, REGAPP_UniqueApplication, TRUE, REGAPP_NoIcon,
                                    TRUE, REGAPP_Description, description, TAG_END);
    if (!a.id) return false;
    MsgPort* port = 0;
    app->GetApplicationAttrs(a.id, APPATTR_Port, &port, TAG_END);
    a.port = port;
    return true;
}

void os4AppRelease(Os4App& a) {
    ApplicationIFace* app = static_cast<ApplicationIFace*>(a.iface);
    if (a.id && app) app->UnregisterApplication(a.id, TAG_END);
    if (app) IExec->DropInterface(reinterpret_cast<Interface*>(app));
    if (a.base) IExec->CloseLibrary(static_cast<Library*>(a.base));
    a.base = a.iface = a.port = 0;
    a.id = 0;
}

bool os4AppWantsFront(Os4App& a) {
    MsgPort* port = static_cast<MsgPort*>(a.port);
    if (!port) return false;
    // (gcc 15 for PPC crashed comparing against the enum itself.)
    const int unique = static_cast<int>(APPLIBMT_Unique), toFront = static_cast<int>(APPLIBMT_ToFront);
    bool raise = false;
    for (Message* m = IExec->GetMsg(port); m; m = IExec->GetMsg(port)) {
        const int type = static_cast<int>(reinterpret_cast<ApplicationMsg*>(m)->type);
        IExec->ReplyMsg(m);
        raise = raise || type == unique || type == toFront;
    }
    return raise;
}

} // namespace tabletop
