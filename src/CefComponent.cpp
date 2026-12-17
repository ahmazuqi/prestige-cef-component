/*
 * CefComponent.cpp  –  open.mp CEF Component implementation
 *
 * Sends raw byte packets via IPlayer::sendPacket / INetwork::broadcastPacket.
 * Receives packets via SingleNetworkInEventHandler (onReceive).
 * Uses PacketBuilder / PacketReader (plain byte arrays, no NetworkBitStream methods).
 *
 * Credit: ArSheeranDev
 */

#include "NetworkBitStream.hpp"   // define NetworkBitStream BEFORE any SDK header
#include "CefComponent.hpp"
#include <Server/Components/Pawn/pawn.hpp>
#include <cstring>

CefComponent* gCefComponent = nullptr;

void registerCefPawnBindings(IPawnComponent& pawn, ICefComponent& cef);

// ===========================================================================
// IComponent lifecycle
// ===========================================================================

void CefComponent::onLoad(ICore* core)
{
    m_core = core;
    m_core->printLn(" ");
    m_core->printLn("  ============================================");
    m_core->printLn("   CEF Component for open.mp  v1.0.0");
    m_core->printLn("   Credit: ArSheeranDev");
    m_core->printLn("  ============================================");
    m_core->printLn(" ");
    m_core->logLn(LogLevel::Message, "[CEF] Loaded. Packet ID: %d", (int)m_packetId);
}

void CefComponent::onInit(IComponentList* components)
{
    m_components = components;

    for (INetwork* net : m_core->getNetworks())
    {
        net->getPerPacketInEventDispatcher().addEventHandler(&m_pktHandler, m_packetId);
        net->getEventDispatcher().addEventHandler(this);
    }
    m_core->getPlayers().getPlayerConnectDispatcher().addEventHandler(this);
    m_core->logLn(LogLevel::Message, "[CEF] Packet handler on ID %d.", (int)m_packetId);

    ensurePawnWiring();
}

void CefComponent::onReady()
{
    m_core->logLn(LogLevel::Message, "[CEF] Ready.");
    ensurePawnWiring();
}

void CefComponent::ensurePawnWiring()
{
    if (m_pawnWired || !m_components) return;

    IPawnComponent* pawn = m_components->queryComponent<IPawnComponent>();
    if (!pawn) return;

    registerCefPawnBindings(*pawn, *this);
    m_pawnWired = true;
    m_core->logLn(LogLevel::Message, "[CEF] Pawn natives registered.");
}

void CefComponent::onPlayerConnect(IPlayer& player)
{
    m_mobile.erase(player.getID());
}

void CefComponent::onPlayerDisconnect(IPlayer& player, PeerDisconnectReason /*reason*/)
{
    m_mobile.erase(player.getID());
}

// ===========================================================================
// Packet helpers
// ===========================================================================

void CefComponent::writeHeader(PacketBuilder& pb, CefRpcId rpc, uint16_t browserId)
{
    pb.u16(static_cast<uint16_t>(m_packetId))
      .u32(static_cast<uint32_t>(rpc))
      .u16(browserId);
}

void CefComponent::send(IPlayer& player, PacketBuilder& pb)
{
    // open.mp sendPacket expects the span length in BITS (see INetwork docs).
    const size_t bits = pb.bits();
    player.sendPacket(Span<uint8_t>(pb.data(), bits), OrderingChannel_Reliable);
}

void CefComponent::broadcast(PacketBuilder& pb)
{
    const size_t bits = pb.bits();
    for (INetwork* net : m_core->getNetworks())
        net->broadcastPacket(Span<uint8_t>(pb.data(), bits), OrderingChannel_Reliable);
}

// ===========================================================================
// Server -> Client: single player
// ===========================================================================

void CefComponent::createBrowser(IPlayer& player, uint16_t browserId, StringView url, bool focused)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_InitBrowser, browserId);
    pb.u8(focused ? 1 : 0).str(url);
    send(player, pb);
}

void CefComponent::destroyBrowser(IPlayer& player, uint16_t browserId)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_DestroyBrowser, browserId);
    send(player, pb);
}

void CefComponent::showBrowser(IPlayer& player, uint16_t browserId)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_ShowBrowser, browserId);
    send(player, pb);
}

void CefComponent::hideBrowser(IPlayer& player, uint16_t browserId)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_HideBrowser, browserId);
    send(player, pb);
}

void CefComponent::setBrowserUrl(IPlayer& player, uint16_t browserId, StringView url)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_SetBrowserUrl, browserId);
    pb.str(url);
    send(player, pb);
}

void CefComponent::setBrowserFocus(IPlayer& player, uint16_t browserId, bool focused)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_ChangeFocus, browserId);
    pb.u8(focused ? 1 : 0);
    send(player, pb);
}

void CefComponent::sendServerEvent(IPlayer& player, uint16_t browserId, StringView eventName, StringView eventData)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_ServerEvent, browserId);
    pb.str(eventName).str(eventData);
    send(player, pb);
}

// ===========================================================================
// Server -> Client: broadcast
// ===========================================================================

void CefComponent::createBrowserForAll(uint16_t browserId, StringView url, bool focused)
{
    PacketBuilder pb;
    writeHeader(pb, CefRpc_InitBrowser, browserId);
    pb.u8(focused ? 1 : 0).str(url);
    broadcast(pb);
}

void CefComponent::destroyBrowserForAll(uint16_t browserId)
{
    PacketBuilder pb; writeHeader(pb, CefRpc_DestroyBrowser, browserId); broadcast(pb);
}

void CefComponent::showBrowserForAll(uint16_t browserId)
{
    PacketBuilder pb; writeHeader(pb, CefRpc_ShowBrowser, browserId); broadcast(pb);
}

void CefComponent::hideBrowserForAll(uint16_t browserId)
{
    PacketBuilder pb; writeHeader(pb, CefRpc_HideBrowser, browserId); broadcast(pb);
}

void CefComponent::setBrowserUrlForAll(uint16_t browserId, StringView url)
{
    PacketBuilder pb; writeHeader(pb, CefRpc_SetBrowserUrl, browserId); pb.str(url); broadcast(pb);
}

void CefComponent::setBrowserFocusForAll(uint16_t browserId, bool focused)
{
    PacketBuilder pb; writeHeader(pb, CefRpc_ChangeFocus, browserId); pb.u8(focused ? 1 : 0); broadcast(pb);
}

void CefComponent::sendServerEventForAll(uint16_t browserId, StringView eventName, StringView eventData)
{
    PacketBuilder pb; writeHeader(pb, CefRpc_ServerEvent, browserId); pb.str(eventName).str(eventData); broadcast(pb);
}

// ===========================================================================
// Configuration
// ===========================================================================

void CefComponent::setPacketId(uint8_t id)
{
    if (m_core)
    {
        for (INetwork* net : m_core->getNetworks())
        {
            net->getPerPacketInEventDispatcher().removeEventHandler(&m_pktHandler, m_packetId);
            net->getPerPacketInEventDispatcher().addEventHandler(&m_pktHandler, id);
        }
    }
    m_packetId = id;
}

// ===========================================================================
// Client -> Server: incoming packet (via NetworkBitStream raw read)
// ===========================================================================

void CefComponent::handleRawPacket(IPlayer& peer, const uint8_t* data, size_t len)
{
    // open.mp per-packet dispatcher strips the packet-ID bytes before calling onReceive.
    // So data starts at: u32 rpcId | u16 browserId | payload
    PacketReader r(data, len);

    uint32_t rpcId = 0;
    if (!r.u32(rpcId))
    {
        m_core->logLn(LogLevel::Warning, "[CEF] Player %d: malformed packet (no rpcId)", peer.getID());
        return;
    }

    switch (static_cast<CefRpcId>(rpcId))
    {
        case CefRpc_LibraryInit:
        {
            m_mobile.insert(peer.getID());
            m_core->logLn(LogLevel::Message, "[CEF] Player %d (%.*s): LibraryInit – CEF ready.",
                peer.getID(), (int)peer.getName().length(), peer.getName().data());
            m_dispatcher.dispatch(&CefEventHandler::onCefInit, peer);
            break;
        }
        case CefRpc_BrowserInit:
        {
            uint16_t browserId = 0;
            uint8_t  success   = 0;
            int16_t  errorCode = 0;
            if (!r.u16(browserId) || !r.u8(success) || !r.i16(errorCode))
            {
                m_core->logLn(LogLevel::Warning, "[CEF] Player %d: malformed BrowserInit", peer.getID());
                break;
            }
            m_core->logLn(LogLevel::Message,
                "[CEF] Player %d: BrowserInit browser=%u ok=%d err=%d",
                peer.getID(), (unsigned)browserId, (int)success, (int)errorCode);
            m_dispatcher.dispatch(&CefEventHandler::onBrowserInit, peer, browserId, success != 0, errorCode);
            break;
        }
        case CefRpc_ClientEvent:
        {
            uint16_t browserId = 0;
            char     evtName[128]  = {};
            char     evtData[4096] = {};
            if (!r.u16(browserId) || !r.str(evtName, sizeof(evtName)) || !r.str(evtData, sizeof(evtData)))
            {
                m_core->logLn(LogLevel::Warning, "[CEF] Player %d: malformed ClientEvent", peer.getID());
                break;
            }
            m_dispatcher.dispatch(&CefEventHandler::onClientEvent, peer, browserId,
                StringView(evtName, strlen(evtName)),
                StringView(evtData, strlen(evtData)));
            break;
        }
        default:
            m_core->logLn(LogLevel::Warning, "[CEF] Player %d: unknown RPC %u", peer.getID(), rpcId);
            break;
    }
}

// ===========================================================================
// CefPacketHandler::onReceive
// Gets called by open.mp with a live NetworkBitStream.
// We read raw bytes from it using the NetworkBitStream layout we defined.
// ===========================================================================

bool CefPacketHandler::onReceive(IPlayer& peer, NetworkBitStream& bs)
{
    uint8_t* data = bs.GetData();
    uint32_t bits = bs.GetNumberOfBitsUsed();
    uint32_t off  = bs.GetReadOffset();     // bits already consumed (packet ID stripped)

    if (!data || bits == 0) return true;

    size_t byteOff  = off >> 3;
    size_t byteLen  = (bits + 7) >> 3;
    if (byteOff >= byteLen) return true;

    const uint8_t* p   = data + byteOff;
    size_t         len = byteLen - byteOff;

    // Tolerant framing: depending on the network layer, the stream may still
    // contain the u16 packetId echo (FC 00) at the front. Skip it if present.
    if (len >= 2 && p[0] == 0xFC && p[1] == 0x00) { p += 2; len -= 2; }
    else if (len >= 1 && p[0] == 0x00)            { p += 1; len -= 1; } // stray high byte of the echo

    m_comp.handleRawPacket(peer, p, len);
    return true;
}

// ===========================================================================
// Entry point
// ===========================================================================

COMPONENT_ENTRY_POINT()
{
    gCefComponent = new CefComponent();
    return gCefComponent;
}
