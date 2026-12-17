/*
 * PawnNatives.cpp
 * Binds Pawn natives declared in cef.inc to the CefComponent C++ implementation.
 *
 * Uses open.mp SDK IPawnComponent + IPawnScript (not IScriptingComponent).
 *
 * Credit: ArSheeranDev
 */

#include "NetworkBitStream.hpp"
#include "CefComponent.hpp"
#include <Server/Components/Pawn/pawn.hpp>

extern CefComponent* gCefComponent;

// ---------------------------------------------------------------------------
// AMX string helper

static std::string amx_get_string(AMX* amx, cell addr)
{
    cell* ptr = nullptr;
    amx_GetAddr(amx, addr, &ptr);
    if (!ptr) return {};
    int len = 0;
    amx_StrLen(ptr, &len);
    if (len <= 0) return {};
    std::string out(len, '\0');
    amx_GetString(out.data(), ptr, 0, len + 1);
    return out;
}

static IPlayer* getPlayer(int playerid)
{
    if (!gCefComponent || !gCefComponent->getCore()) return nullptr;
    return gCefComponent->getCore()->getPlayers().get(playerid);
}

// ---------------------------------------------------------------------------
// Native implementations

static cell AMX_NATIVE_CALL n_CefCreateBrowser(AMX* amx, cell* params)
{
    // CefCreateBrowser(playerid, browserid, const url[], bool:focused)
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    std::string url = amx_get_string(amx, params[3]);
    gCefComponent->createBrowser(*p, (uint16_t)params[2], StringView(url), params[4] != 0);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefDestroyBrowser(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    gCefComponent->destroyBrowser(*p, (uint16_t)params[2]);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefShowBrowser(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    gCefComponent->showBrowser(*p, (uint16_t)params[2]);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefHideBrowser(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    gCefComponent->hideBrowser(*p, (uint16_t)params[2]);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefSetBrowserUrl(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    std::string url = amx_get_string(amx, params[3]);
    gCefComponent->setBrowserUrl(*p, (uint16_t)params[2], StringView(url));
    return 1;
}

static cell AMX_NATIVE_CALL n_CefSetBrowserFocus(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    gCefComponent->setBrowserFocus(*p, (uint16_t)params[2], params[3] != 0);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefSendEvent(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    IPlayer* p = getPlayer((int)params[1]);
    if (!p) return 0;
    std::string evtName = amx_get_string(amx, params[3]);
    std::string evtData = amx_get_string(amx, params[4]);
    gCefComponent->sendServerEvent(*p, (uint16_t)params[2], StringView(evtName), StringView(evtData));
    return 1;
}

// Broadcast
static cell AMX_NATIVE_CALL n_CefCreateBrowserForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    std::string url = amx_get_string(amx, params[2]);
    gCefComponent->createBrowserForAll((uint16_t)params[1], StringView(url), params[3] != 0);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefDestroyBrowserForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    gCefComponent->destroyBrowserForAll((uint16_t)params[1]);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefShowBrowserForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    gCefComponent->showBrowserForAll((uint16_t)params[1]);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefHideBrowserForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    gCefComponent->hideBrowserForAll((uint16_t)params[1]);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefSetBrowserUrlForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    std::string url = amx_get_string(amx, params[2]);
    gCefComponent->setBrowserUrlForAll((uint16_t)params[1], StringView(url));
    return 1;
}

static cell AMX_NATIVE_CALL n_CefSetBrowserFocusForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    gCefComponent->setBrowserFocusForAll((uint16_t)params[1], params[2] != 0);
    return 1;
}

static cell AMX_NATIVE_CALL n_CefSendEventForAll(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    std::string evtName = amx_get_string(amx, params[2]);
    std::string evtData = amx_get_string(amx, params[3]);
    gCefComponent->sendServerEventForAll((uint16_t)params[1], StringView(evtName), StringView(evtData));
    return 1;
}

static cell AMX_NATIVE_CALL n_CefIsMobile(AMX* amx, cell* params)
{
    if (!gCefComponent) return 0;
    return gCefComponent->isMobile((int)params[1]) ? 1 : 0;
}

// ---------------------------------------------------------------------------
// Native table

static const AMX_NATIVE_INFO sCefNatives[] = {
    { "CefCreateBrowser",        n_CefCreateBrowser        },
    { "CefDestroyBrowser",       n_CefDestroyBrowser       },
    { "CefShowBrowser",          n_CefShowBrowser          },
    { "CefHideBrowser",          n_CefHideBrowser          },
    { "CefSetBrowserUrl",        n_CefSetBrowserUrl        },
    { "CefSetBrowserFocus",      n_CefSetBrowserFocus      },
    { "CefSendEvent",            n_CefSendEvent            },
    { "CefCreateBrowserForAll",  n_CefCreateBrowserForAll  },
    { "CefDestroyBrowserForAll", n_CefDestroyBrowserForAll },
    { "CefShowBrowserForAll",    n_CefShowBrowserForAll    },
    { "CefHideBrowserForAll",    n_CefHideBrowserForAll    },
    { "CefSetBrowserUrlForAll",  n_CefSetBrowserUrlForAll  },
    { "CefSetBrowserFocusForAll",n_CefSetBrowserFocusForAll},
    { "CefSendEventForAll",      n_CefSendEventForAll      },
    { "CefIsMobile",             n_CefIsMobile             },
    { nullptr, nullptr }
};

// ---------------------------------------------------------------------------
// Pawn event handler – fires OnCefInit / OnBrowserInit / OnCefEvent via IPawnScript::Call

class CefPawnEventHandler final : public CefEventHandler
{
public:
    explicit CefPawnEventHandler(IPawnComponent& pawn) : m_pawn(pawn) {}

    void callAllScripts(const char* name, DefaultReturnValue def, int a)
    {
        if (m_pawn.mainScript()) m_pawn.mainScript()->Call(name, def, a);
        for (IPawnScript* s : m_pawn.sideScripts()) if (s) s->Call(name, def, a);
    }

    void callAllScripts4(const char* name, DefaultReturnValue def, int a, int b, int c, int d)
    {
        if (m_pawn.mainScript()) m_pawn.mainScript()->Call(name, def, a, b, c, d);
        for (IPawnScript* s : m_pawn.sideScripts()) if (s) s->Call(name, def, a, b, c, d);
    }

    void callAllScriptsSV(const char* name, DefaultReturnValue def, int a, int b, StringView c, StringView d)
    {
        if (m_pawn.mainScript()) m_pawn.mainScript()->Call(name, def, a, b, c, d);
        for (IPawnScript* s : m_pawn.sideScripts()) if (s) s->Call(name, def, a, b, c, d);
    }

    void onCefInit(IPlayer& player) override
    {
        callAllScripts("OnCefInit", DefaultReturnValue_False, player.getID());
    }

    void onBrowserInit(IPlayer& player, uint16_t browserId, bool success, int16_t errorCode) override
    {
        callAllScripts4("OnBrowserInit", DefaultReturnValue_False,
            player.getID(), (int)browserId, (int)success, (int)errorCode);
    }

    void onClientEvent(IPlayer& player, uint16_t browserId, StringView eventName, StringView eventData) override
    {
        callAllScriptsSV("OnCefEvent", DefaultReturnValue_False,
            player.getID(), (int)browserId, eventName, eventData);
    }

private:
    IPawnComponent& m_pawn;
};

// ---------------------------------------------------------------------------
// Pawn script load/unload handler – registers natives when each AMX loads

class CefPawnLoadHandler final : public PawnEventHandler
{
public:
    void onAmxLoad(IPawnScript& script) override
    {
        script.Register(sCefNatives, -1);
    }

    void onAmxUnload(IPawnScript& script) override { }
};

static CefPawnLoadHandler  sPawnLoadHandler;
static CefPawnEventHandler* sPawnEvtHandler = nullptr;

void registerCefPawnBindings(IPawnComponent& pawn, ICefComponent& cef)
{
    // Register natives on already-loaded scripts (covers main script however early it loaded)
    if (pawn.mainScript())
        pawn.mainScript()->Register(sCefNatives, -1);
    for (IPawnScript* s : pawn.sideScripts())
        if (s) s->Register(sCefNatives, -1);

    // One-time wiring: future-script handler + CEF event dispatcher handler
    if (!sPawnEvtHandler)
    {
        pawn.getEventDispatcher().addEventHandler(&sPawnLoadHandler);
        sPawnEvtHandler = new CefPawnEventHandler(pawn);
        cef.getEventDispatcher().addEventHandler(sPawnEvtHandler);
    }
}
