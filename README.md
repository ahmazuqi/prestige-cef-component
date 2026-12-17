# CEF Component for open.mp

Server-side component that implements the **CEF (Chromium Embedded Framework) bridge protocol** used by the Prestige Roleplay mobile client.

The component speaks the same binary protocol as the client's native `SAMPMobileCef.cpp`, so no changes to the client are needed.

**Credit: ArSheeranDev**

---

## Packet Protocol (matches client native)

| Field    | Type  | Notes                            |
|----------|-------|----------------------------------|
| packetId | u16   | Default 252, configurable        |
| rpcId    | u32   | See `CefRpcId` enum              |
| browserId| u16   | 0x0000–0xFFFE, or 0xFFFF = all   |
| payload  | …     | Depends on rpcId                 |

### RPC IDs

| ID | Name              | Direction        |
|----|-------------------|------------------|
|  1 | InitBrowser       | Server → Client  |
|  2 | DestroyBrowser    | Server → Client  |
|  3 | ShowBrowser       | Server → Client  |
|  4 | HideBrowser       | Server → Client  |
|  5 | SetBrowserUrl     | Server → Client  |
|  6 | ChangeBrowserFocus| Server → Client  |
|  7 | ServerEvent       | Server → Client  |
|  8 | LibraryInit       | Client → Server  |
|  9 | BrowserInit       | Client → Server  |
| 10 | ClientEvent       | Client → Server  |

---

## Directory Structure

```
cef-component/
├── CMakeLists.txt
├── include/
│   ├── cef.inc                          ← Pawn include (copy to your gamemode)
│   └── Server/Components/CEF/
│       └── cef.hpp                      ← C++ component interface
└── src/
    ├── CefComponent.hpp                 ← Internal implementation header
    ├── CefComponent.cpp                 ← Component lifecycle + send/recv
    └── PawnNatives.cpp                  ← Pawn native bindings + callbacks
```

---

## Build

```bash
# 1. Clone open.mp SDK alongside this repo
git clone --recursive https://github.com/openmultiplayer/open.mp-sdk

# 2. Configure
cmake -B build \
      -DOMP_SDK_DIR=./open.mp-sdk \
      -DCMAKE_BUILD_TYPE=Release

# 3. Build
cmake --build build --config Release

# 4. Copy output
cp build/cef-component.so  /path/to/server/components/
# or on Windows:
# copy build\Release\cef-component.dll  C:\server\components\
```

---

## Pawn Usage

```pawn
#include <cef>

// Called once per player when their CEF library is ready
public OnCefInit(playerid)
{
    // Open a HUD browser (not focused = touch passes through to game)
    CefCreateBrowser(playerid, 0, "file:///android_asset/html/speedo.html", false);
}

// Called when the browser finishes loading
public OnBrowserInit(playerid, browserid, bool:success, errorCode)
{
    if (!success) return;

    // Send initial data to the HTML page
    new buf[128];
    format(buf, sizeof buf, "{\"hp\":100,\"armour\":0}");
    CefSendEvent(playerid, browserid, "updateStats", buf);
}

// Called when JavaScript fires cef.emit("eventName", data)
public OnCefEvent(playerid, browserid, const eventName[], const data[])
{
    if (strcmp(eventName, "buyItem") == 0)
    {
        // data = JSON string from the HTML page
        // process purchase …
    }
}
```

---

## C++ Usage (other components)

```cpp
#include <Server/Components/CEF/cef.hpp>

void MyComponent::onInit(IComponentList* components)
{
    ICefComponent* cef = components->queryComponent<ICefComponent>();
    if (!cef) return;

    // Subscribe to events
    cef->getEventDispatcher().addEventHandler(this);
}

// In a player connect handler:
void onPlayerConnect(IPlayer& player)
{
    cef->createBrowser(player, 0, "file:///android_asset/html/hud.html", false);
}
```
