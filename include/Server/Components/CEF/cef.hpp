/*
 * CEF Component for open.mp
 * Chromium Embedded Framework bridge – server side
 *
 * Packet protocol mirrors the client native (SAMPMobileCef.cpp).
 * All multi-byte integers are little-endian.
 *
 * Packet layout (every CEF packet):
 *   u16  packetId   – negotiated at runtime (default 252)
 *   u32  rpcId      – one of CefRpcId below
 *   u16  browserId  – 0x0000..0xFFFE, or CEF_BROWSER_ALL (0xFFFF)
 *   ...  payload    – depends on rpcId
 *
 * Credit: ArSheeranDev
 */

#pragma once

#include <sdk.hpp>  // open.mp SDK – add_subdirectory(open.mp-sdk) in CMake

static constexpr UID CEFComponent_UID = UID(0xAE57CEF0B4190001ULL);

/// All RPC IDs used by the CEF protocol (must match client SAMPMobileCef.h)
enum CefRpcId : uint32_t
{
    // Server -> Client
    CefRpc_InitBrowser      = 1,  ///< Create & load URL in a new browser
    CefRpc_DestroyBrowser   = 2,  ///< Destroy an existing browser
    CefRpc_ShowBrowser      = 3,  ///< Make a browser visible
    CefRpc_HideBrowser      = 4,  ///< Hide a browser
    CefRpc_SetBrowserUrl    = 5,  ///< Navigate to a new URL
    CefRpc_ChangeFocus      = 6,  ///< Enable/disable touch input on browser
    CefRpc_ServerEvent      = 7,  ///< Fire a named JS event inside browser

    // Client -> Server
    CefRpc_LibraryInit      = 8,  ///< Client handshake on connect
    CefRpc_BrowserInit      = 9,  ///< Browser finished loading (success/fail)
    CefRpc_ClientEvent      = 10, ///< JS -> server event
};

/// Special browser ID meaning "all browsers on this client"
static constexpr uint16_t CEF_BROWSER_ALL = 0xFFFF;

// ---------------------------------------------------------------------------
// Event handler – implement in your gamemode component / script glue

/// Fired when a player's CEF library sends its handshake
struct CefEventHandler
{
    /// Player's CEF client sent LibraryInit (ready to receive browser RPCs)
    virtual void onCefInit(IPlayer& player) { }

    /// A browser finished loading on the player's device
    /// @param browserId  The browser that finished loading
    /// @param success    Whether the page loaded successfully
    /// @param errorCode  WebView error code (meaningful only when !success)
    virtual void onBrowserInit(IPlayer& player, uint16_t browserId, bool success, int16_t errorCode) { }

    /// A JS event was sent from the client's HTML page
    /// @param browserId  The originating browser
    /// @param eventName  Event name string
    /// @param eventData  JSON / plain string payload
    virtual void onClientEvent(IPlayer& player, uint16_t browserId, StringView eventName, StringView eventData) { }
};

// ---------------------------------------------------------------------------
// Component interface

struct ICefComponent : public IComponent
{
    PROVIDE_UID(CEFComponent_UID)

    /// Get the event dispatcher for CEF events
    virtual IEventDispatcher<CefEventHandler>& getEventDispatcher() = 0;

    // ---- Server -> Client helpers -----------------------------------------

    /// Create (or reload) a browser on a player's device
    /// @param player    Target player
    /// @param browserId 0..0xFFFE
    /// @param url       URL to load (file:/// or http:// etc.)
    /// @param focused   Whether the browser captures touch events immediately
    virtual void createBrowser(IPlayer& player, uint16_t browserId, StringView url, bool focused) = 0;

    /// Destroy a browser on a player's device
    /// @param browserId Use CEF_BROWSER_ALL to destroy all browsers
    virtual void destroyBrowser(IPlayer& player, uint16_t browserId) = 0;

    /// Show a browser
    virtual void showBrowser(IPlayer& player, uint16_t browserId) = 0;

    /// Hide a browser
    virtual void hideBrowser(IPlayer& player, uint16_t browserId) = 0;

    /// Navigate a browser to a new URL
    virtual void setBrowserUrl(IPlayer& player, uint16_t browserId, StringView url) = 0;

    /// Enable or disable touch input on a browser
    virtual void setBrowserFocus(IPlayer& player, uint16_t browserId, bool focused) = 0;

    /// Fire a named event inside the browser's JS context
    /// HTML listens with: cef.on("eventName", fn) or window.addEventListener("eventName", fn)
    /// @param eventData  Any string – typically JSON
    virtual void sendServerEvent(IPlayer& player, uint16_t browserId, StringView eventName, StringView eventData) = 0;

    // ---- Broadcast variants -----------------------------------------------

    /// createBrowser broadcast to all connected players
    virtual void createBrowserForAll(uint16_t browserId, StringView url, bool focused) = 0;
    virtual void destroyBrowserForAll(uint16_t browserId) = 0;
    virtual void showBrowserForAll(uint16_t browserId) = 0;
    virtual void hideBrowserForAll(uint16_t browserId) = 0;
    virtual void setBrowserUrlForAll(uint16_t browserId, StringView url) = 0;
    virtual void setBrowserFocusForAll(uint16_t browserId, bool focused) = 0;
    virtual void sendServerEventForAll(uint16_t browserId, StringView eventName, StringView eventData) = 0;

    // ---- Configuration ----------------------------------------------------

    /// Change the custom packet ID used for all CEF packets (default 252).
    /// Must be called before onReady() / before any players connect.
    virtual void setPacketId(uint8_t id) = 0;

    /// Get the currently configured packet ID
    virtual uint8_t getPacketId() const = 0;
};
