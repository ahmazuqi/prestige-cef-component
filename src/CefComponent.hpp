/*
 * CefComponent – internal implementation header
 * Credit: ArSheeranDev
 *
 * We do NOT use NetworkBitStream (it is an incomplete type in the SDK headers).
 * All packets are built into plain byte vectors and sent via IPlayer::sendPacket /
 * INetwork::broadcastPacket which accept Span<uint8_t>.
 */

#pragma once

#include "NetworkBitStream.hpp"       // must come BEFORE any SDK header that forward-declares it
#include <Server/Components/CEF/cef.hpp>
#include <sdk.hpp>
#include <Impl/network_impl.hpp>
#include <Impl/events_impl.hpp>

#include <vector>
#include <unordered_set>
#include <cstring>
#include <cstdio>
#include <cstdarg>

struct IComponentList;

// ---------------------------------------------------------------------------
// Raw packet builder – little-endian

class PacketBuilder
{
public:
    PacketBuilder() { buf_.reserve(64); }

    PacketBuilder& u8(uint8_t v)
    {
        buf_.push_back(v);
        return *this;
    }

    PacketBuilder& u16(uint16_t v)
    {
        buf_.push_back(static_cast<uint8_t>(v & 0xFF));
        buf_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        return *this;
    }

    PacketBuilder& u32(uint32_t v)
    {
        buf_.push_back(static_cast<uint8_t>(v & 0xFF));
        buf_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        buf_.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
        buf_.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
        return *this;
    }

    // u16-prefixed string
    PacketBuilder& str(StringView sv)
    {
        uint16_t len = static_cast<uint16_t>(sv.length());
        u16(len);
        const uint8_t* p = reinterpret_cast<const uint8_t*>(sv.data());
        buf_.insert(buf_.end(), p, p + len);
        return *this;
    }

    Span<uint8_t> span() { return Span<uint8_t>(buf_.data(), buf_.size()); }

    uint8_t* data()             { return buf_.data(); }
    size_t   bytes() const      { return buf_.size(); }
    size_t   bits()  const      { return buf_.size() * 8; }

private:
    std::vector<uint8_t> buf_;
};

// ---------------------------------------------------------------------------
// Raw packet reader – little-endian

class PacketReader
{
public:
    PacketReader(const uint8_t* data, size_t len) : p_(data), end_(data + len) {}

    bool u8(uint8_t& v)
    {
        if (p_ + 1 > end_) return false;
        v = *p_++;
        return true;
    }

    bool u16(uint16_t& v)
    {
        if (p_ + 2 > end_) return false;
        v = static_cast<uint16_t>(p_[0]) | (static_cast<uint16_t>(p_[1]) << 8);
        p_ += 2;
        return true;
    }

    bool i16(int16_t& v)
    {
        uint16_t u;
        if (!u16(u)) return false;
        memcpy(&v, &u, 2);
        return true;
    }

    bool u32(uint32_t& v)
    {
        if (p_ + 4 > end_) return false;
        v = static_cast<uint32_t>(p_[0])
          | (static_cast<uint32_t>(p_[1]) << 8)
          | (static_cast<uint32_t>(p_[2]) << 16)
          | (static_cast<uint32_t>(p_[3]) << 24);
        p_ += 4;
        return true;
    }

    // u16-prefixed string into fixed buffer
    bool str(char* out, size_t cap)
    {
        uint16_t len;
        if (!u16(len)) return false;
        if (len == 0) { out[0] = '\0'; return true; }
        if (len >= cap) return false;
        if (p_ + len > end_) return false;
        memcpy(out, p_, len);
        out[len] = '\0';
        p_ += len;
        return true;
    }

    size_t remaining() const { return static_cast<size_t>(end_ - p_); }

private:
    const uint8_t* p_;
    const uint8_t* end_;
};

// ---------------------------------------------------------------------------
// Packet handler – hooks incoming packets on the custom packet ID

class CefPacketHandler : public SingleNetworkInEventHandler
{
public:
    explicit CefPacketHandler(class CefComponent& comp) : m_comp(comp) {}
    bool onReceive(IPlayer& peer, NetworkBitStream& bs) override;

private:
    class CefComponent& m_comp;
};

// ---------------------------------------------------------------------------

class CefComponent final
    : public ICefComponent
    , public NetworkEventHandler
    , public PlayerConnectEventHandler
{
public:
    // IComponent
    StringView      componentName()    const override { return "CEFComponent"; }
    SemanticVersion componentVersion() const override { return SemanticVersion(1, 0, 0, 0); }

    void onLoad(ICore* core)                         override;
    void onInit(IComponentList* components)           override;
    void onReady()                                   override;    void onFree(IComponent*)                         override {}
    void free()                                      override { delete this; }
    void reset()                                     override {}

    // ICefComponent – single player
    void createBrowser   (IPlayer& p, uint16_t id, StringView url, bool focused) override;
    void destroyBrowser  (IPlayer& p, uint16_t id)                               override;
    void showBrowser     (IPlayer& p, uint16_t id)                               override;
    void hideBrowser     (IPlayer& p, uint16_t id)                               override;
    void setBrowserUrl   (IPlayer& p, uint16_t id, StringView url)               override;
    void setBrowserFocus (IPlayer& p, uint16_t id, bool focused)                 override;
    void sendServerEvent (IPlayer& p, uint16_t id, StringView name, StringView data) override;

    // ICefComponent – broadcast
    void createBrowserForAll   (uint16_t id, StringView url, bool focused) override;
    void destroyBrowserForAll  (uint16_t id)                               override;
    void showBrowserForAll     (uint16_t id)                               override;
    void hideBrowserForAll     (uint16_t id)                               override;
    void setBrowserUrlForAll   (uint16_t id, StringView url)               override;
    void setBrowserFocusForAll (uint16_t id, bool focused)                 override;
    void sendServerEventForAll (uint16_t id, StringView name, StringView data) override;

    void     setPacketId(uint8_t id) override;
    uint8_t  getPacketId() const     override { return m_packetId; }

    IEventDispatcher<CefEventHandler>& getEventDispatcher() override { return m_dispatcher; }

    ICore* getCore() const { return m_core; }

    /// Wire Pawn natives/callbacks once Pawn component is reachable (onInit + onReady retry)
    void ensurePawnWiring();

    // NetworkEventHandler
    void onPeerConnect(IPlayer& peer) override {}

    // PlayerConnectEventHandler – keep mobile-flag set in sync
    void onPlayerConnect(IPlayer& player) override;
    void onPlayerDisconnect(IPlayer& player, PeerDisconnectReason reason) override;

    /// true when the player's mobile client completed the CEF LibraryInit handshake
    bool isMobile(int playerid) const { return m_mobile.count(playerid) != 0; }

    // Called by CefPacketHandler::onReceive with the raw packet bytes
    // (after the packet-id byte has been stripped by the dispatcher)
    void handleRawPacket(IPlayer& peer, const uint8_t* data, size_t len);

private:
    void send         (IPlayer& player, PacketBuilder& pb);
    void broadcast    (PacketBuilder& pb);
    void writeHeader  (PacketBuilder& pb, CefRpcId rpc, uint16_t browserId);

    ICore*                              m_core     = nullptr;
    IComponentList*                     m_components = nullptr;
    uint8_t                             m_packetId = 252;
    Impl::DefaultEventDispatcher<CefEventHandler> m_dispatcher;
    std::unordered_set<int>                        m_mobile;
    CefPacketHandler                    m_pktHandler { *this };
    bool                                m_pawnWired = false;
};
