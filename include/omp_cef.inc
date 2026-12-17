/*
 * omp_cef.inc  –  Pawn interface for the CEF Component (open.mp)
 *
 * Drop this file into your gamemode's include folder (qawno/include) and add:
 *   #include <omp_cef>
 *
 * The component binary (prestige-cef-component.so / .dll) must be placed in
 * the server's components/ directory and listed in config.json "components".
 *
 * NOTE: natives are named CefXxx (no underscore) so they never clash with the
 * Aurora PC CEF plugin include (<cef>) which uses CEF_Xxx.
 *
 * Credit: ArSheeranDev
 */

#if defined _cef_included
    #endinput
#endif
#define _cef_included

// ---------------------------------------------------------------------------
// Constants

/// Maximum browser ID (exclusive). Valid IDs: 0 .. CEF_MAX_BROWSER_ID - 1
#define CEF_MAX_BROWSER_ID   (0xFFFE)

/// Special ID: apply the operation to ALL browsers on the target player.
#define CEF_BROWSER_ALL      (0xFFFF)

// ---------------------------------------------------------------------------
// Natives – Server -> Client (single player)

/// Create a new browser on the player's device and load a URL.
/// @param playerid   Target player
/// @param browserid  0 .. CEF_MAX_BROWSER_ID
/// @param url        URL string (file:///android_asset/html/... or http://...)
/// @param focused    true  = HTML captures touch events immediately
///                   false = touch events pass through to the game
native CefCreateBrowser(playerid, browserid, const url[], bool:focused = false);

/// Destroy a browser on the player's device.
/// Use CEF_BROWSER_ALL to destroy every browser at once.
native CefDestroyBrowser(playerid, browserid);

/// Make a hidden browser visible (fade-in).
native CefShowBrowser(playerid, browserid);

/// Hide a visible browser (fade-out).
native CefHideBrowser(playerid, browserid);

/// Navigate a browser to a new URL without destroying it.
native CefSetBrowserUrl(playerid, browserid, const url[]);

/// Enable or disable touch input for a browser.
/// When focused = false the player's finger passes through to the game view.
native CefSetBrowserFocus(playerid, browserid, bool:focused);

/// Fire a named event inside the browser's JavaScript context.
/// In HTML: cef.on("eventName", function(data) { ... });
///          or window.addEventListener("eventName", function(e) { ... });
/// @param data  Any string – commonly a JSON object
native CefSendEvent(playerid, browserid, const eventName[], const data[] = "");

// ---------------------------------------------------------------------------
// Natives – Server -> Client (broadcast to ALL players)

native CefCreateBrowserForAll(browserid, const url[], bool:focused = false);
native CefDestroyBrowserForAll(browserid);
native CefShowBrowserForAll(browserid);
native CefHideBrowserForAll(browserid);
native CefSetBrowserUrlForAll(browserid, const url[]);
native CefSetBrowserFocusForAll(browserid, bool:focused);
native CefSendEventForAll(browserid, const eventName[], const data[] = "");

// ---------------------------------------------------------------------------
// Natives – Client state

/// true once the player's mobile client sent the CEF LibraryInit handshake.
/// Use this to detect Prestige mobile players (instead of an old plugin check).
native bool:CefIsMobile(playerid);

// ---------------------------------------------------------------------------
// Callbacks – Client -> Server

/// Called when a player's CEF library sends its handshake (device is ready).
/// Add public OnCefInit(playerid) { } to your gamemode.
forward OnCefInit(playerid);

/// Called when a browser finishes loading on the player's device.
/// @param success   1 = page loaded OK, 0 = error
/// @param errorCode WebView error code (meaningful only when success == 0)
forward OnBrowserInit(playerid, browserid, bool:success, errorCode);

/// Called when JavaScript inside a browser fires an event towards the server.
/// cef.emit("eventName", data)  in HTML triggers this callback.
/// @param eventName  The event name string
/// @param data       The payload string (commonly JSON)
forward OnCefEvent(playerid, browserid, const eventName[], const data[]);

// ---------------------------------------------------------------------------
// Utility macro – quick JSON object builder for simple key-value payloads.
// Example:  CefSendEvent(playerid, 0, "setHp", CEF_JSON("hp", "100"));
// (For complex data use a proper JSON builder or format the string manually.)

#define CEF_JSON(%1,%2)   "{\"" %1 "\":\"" %2 "\"}"
