/*
The MIT License (MIT)

Copyright (c) 2023 David Verbree

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

/* AI-assisted: portions of this file were generated or modified with AI
   assistance (OpenCode / Big Pickle) and reviewed by the maintainer. All such
   portions are licensed under the MIT License above. See AI_USAGE.md. */

#include "data.h"
#include "logstore.h"

#include "common.h"
#include "pkt_parser.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <cstdlib>
#include <pwd.h>
#include <unistd.h>

namespace {

Status_t FromLibStatus(pcap_iface_mgr::Status status)
{
    return (status == pcap_iface_mgr::Status::Ok) ? STATUS_OK : STATUS_ERROR;
}

pcap_iface_mgr::PacketStats g_emptyStats;

// Route library diagnostics into the LogStore shown on the Log page.
// OversizeCapture is deliberately skipped here: logging every dropped frame
// would flood the log, while the count is already on the Stats page.
void onInterfaceEvent(const pcap_iface_mgr::Event& event)
{
    const std::string message = event.interface.empty() ? event.message :
        (event.interface + ": " + event.message);
    switch(event.kind)
    {
    case pcap_iface_mgr::EventKind::CaptureWarning:
        LogWarning("pcap_iface_mgr") << message;
        break;

    case pcap_iface_mgr::EventKind::CaptureError:
    case pcap_iface_mgr::EventKind::InjectionFailure:
        LogError("pcap_iface_mgr") << message;
        break;

    case pcap_iface_mgr::EventKind::OversizeCapture:
        break;
    }
}

} // namespace

static void captureCallback(pcap_iface_mgr::InterfaceSession& session,
    const pcap_iface_mgr::CapturedPacket& packet,
    void* user);

static bool transmitProvider(pcap_iface_mgr::InterfaceSession& session,
    pcap_iface_mgr::TransmitFrame& frame,
    void* user);

Data::Data() : Data(std::string())
{
}

Data::Data(const std::string& configFilePath) :
    m_isRunning(true),
    m_isPaused(false),
    m_totalPausedUS(0),
    m_pauseStartUS(0),
    m_showWireStats(false),
    m_showPortNames(true),
    m_enableMouse(true)
{
    m_ifaceManager.set_event_callback(onInterfaceEvent);
    LoadInterfaces();

    if(!configFilePath.empty())
    {
        m_configFilePath = configFilePath;
    }
    else
    {
        const char *homeDir = getenv("HOME");
        std::string baseDir;

        if((homeDir != NULL) && (homeDir[0] != '\0'))
        {
            baseDir = homeDir;
        }
        else
        {
            const struct passwd *pUserInfo = getpwuid(getuid());
            if((pUserInfo != NULL) && (pUserInfo->pw_dir != NULL) &&
                (pUserInfo->pw_dir[0] != '\0'))
            {
                baseDir = pUserInfo->pw_dir;
            }
            else
            {
                baseDir = ".";
            }
        }

        m_configFilePath = baseDir + "/babyshark.xml";
    }

    LoadConfig();
}

Data::~Data()
{
}

Status_t Data::LoadInterfaces()
{
    // Query first so a failure leaves the previous interface list intact.
    // discover_interfaces() preserves libpcap's enumeration order for the UI,
    // while refresh() creates/updates the manager's sessions by name.
    std::string discoveryError;
    const std::vector<pcap_iface_mgr::InterfaceInfo> interfaces =
        pcap_iface_mgr::discover_interfaces(&discoveryError);
    if(!discoveryError.empty())
    {
        m_lastIfaceQueryError = discoveryError;
        return STATUS_ERROR;
    }

    const Status_t status = FromLibStatus(m_ifaceManager.refresh());
    if(status != STATUS_OK)
    {
        m_lastIfaceQueryError = m_ifaceManager.last_error();
        if(m_lastIfaceQueryError.empty())
        {
            m_lastIfaceQueryError = "interface discovery failed";
        }
        return status;
    }

    // Reload has always stopped active capture/transmit while preserving the
    // per-interface app state for interfaces that still exist.
    m_ifaceManager.close_all();
    m_lastIfaceQueryError.clear();
    RebuildInterfaceState(interfaces);
    return STATUS_OK;
}

std::string Data::LastQueryError() const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    return m_lastIfaceQueryError;
}

void Data::RebuildInterfaceState(
    const std::vector<pcap_iface_mgr::InterfaceInfo>& interfaces)
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);

    std::map<std::string, std::unique_ptr<InterfaceUiState>> previous;
    for(auto& state : m_ifaceStates)
    {
        if(state != nullptr)
        {
            previous.emplace(state->name, std::move(state));
        }
    }

    m_ifaceInfos = interfaces;
    m_ifaceStates.clear();
    m_ifaceStates.reserve(m_ifaceInfos.size());

    for(size_t idx = 0; idx < m_ifaceInfos.size(); idx++)
    {
        const std::string& name = m_ifaceInfos[idx].name;
        std::unique_ptr<InterfaceUiState> state;

        auto it = previous.find(name);
        if(it != previous.end())
        {
            state = std::move(it->second);
            previous.erase(it);
        }
        else
        {
            state = std::make_unique<InterfaceUiState>();
        }

        state->name = name;
        state->id = (uint32_t)idx;
        m_ifaceStates.push_back(std::move(state));
    }

    if(m_selectedIdx >= m_ifaceInfos.size())
    {
        m_selectedIdx = m_ifaceInfos.empty() ? 0 :
            (uint32_t)(m_ifaceInfos.size() - 1);
    }
}

void Data::SetWireStats()
{
    m_showWireStats = true;
}

void Data::SetDataStats()
{
    m_showWireStats = false;
}

bool Data::IsWireStats()
{
    return m_showWireStats.load();
}

bool Data::IsMouseEnabled(void)
{
    return m_enableMouse.load();
}

void Data::SetMouseEnabled(void)
{
    m_enableMouse = true;
}
void Data::SetMouseDisabled(void)
{
    m_enableMouse = false;
}

static void captureCallback(pcap_iface_mgr::InterfaceSession& session,
    const pcap_iface_mgr::CapturedPacket& packet,
    void* user)
{
    Data *pData = static_cast<Data *>(user);
    if(pData == NULL)
    {
        return;
    }

    const int32_t portId = pData->InterfaceIndex(&session);
    if((portId < 0) || (packet.data == NULL) || (packet.length == 0) ||
        pData->IsPaused())
    {
        return;
    }

    PktParser parser;
    parser.portId = (uint32_t)portId;
    Status_t status = parser.Parse(packet.data, packet.length);
    bool isFragment = parser.IsFragment();

    // Frames that are neither fully parsed nor a recognised IP fragment are
    // unsupported. They are still omitted from the byte/packet totals, but
    // the interface page reports them separately.
    if((status != STATUS_OK) && !isFragment)
    {
        pData->AddUnsupportedPkt((size_t)portId);
    }

    // Fragments are logged as individual frames even when a transport header
    // is incomplete. Only fully parsed, non-fragment packets are eligible for
    // stream matching and higher-level protocol tracking.
    if((status == STATUS_OK) || isFragment)
    {
        pData->PktLog.AddEntry(parser, packet.timestamp);
        pData->RxStats((size_t)portId).AddRxPacket(packet.length);

        if((status == STATUS_OK) && !isFragment)
        {
            pData->Streams.AddOrUpdate(parser);
            if(parser.arpHdr.isValid)
            {
                pData->ARP.AddMessage(parser.arpHdr);
            }
            else if(parser.igmpHdr.isValid)
            {
                pData->IGMP.AddMessage(
                    parser.ipHdr.srcAddress,
                    parser.ipHdr.dstAddress,
                    parser.igmpHdr);
            }
            else if(parser.icmpHdr.isValid)
            {
                pData->ICMP.AddMessage(
                    parser.ipHdr.srcAddress,
                    parser.ipHdr.dstAddress,
                    parser.icmpHdr);
            }
        }
    }
}

static bool transmitProvider(pcap_iface_mgr::InterfaceSession& session,
    pcap_iface_mgr::TransmitFrame& frame,
    void* user)
{
    InterfaceUiState* state = static_cast<InterfaceUiState*>(user);
    if((state == NULL) || !session.transmit_active())
    {
        return false;
    }

    uint8_t payload[pcap_iface_mgr::kMaxCaptureBytes];
    uint8_t packet[pcap_iface_mgr::kMaxCaptureBytes];
    uint32_t periodUS = 0;

    // Hold the transmit-definition lock across build + inject so multiple
    // workers leave the interface in sequence-number order. The library's
    // send() performs pcap_inject() and updates TX wire statistics.
    {
        std::lock_guard<std::mutex> lock(state->txMutex);
        if(!session.transmit_active())
        {
            return false;
        }

        periodUS = state->txPacket.periodUS;

        uint16_t seqNo = state->txPacket.def.ethHdr.seqNo;
        state->txPacket.def.ethHdr.seqNo++;

        UNPACK_U32_ARR(payload, 0, (uint32_t)seqNo);

        uint32_t fillLen = MIN(state->txPacket.def.payloadLen,
            (uint32_t)(sizeof(payload) - 4));
        for(uint32_t i = 4; i < fillLen; i++)
        {
            seqNo++;
            payload[i] = (uint8_t)(seqNo & 0xFF);
        }

        uint32_t packetLen = state->txPacket.def.Build(packet, payload);
        if((packetLen > 0) && (packetLen <= sizeof(packet)))
        {
            if(session.send(packet, packetLen) != pcap_iface_mgr::Status::Ok)
            {
                LogStderr("Failed to inject packet on %s: %s\n",
                    session.name().c_str(), session.last_error().c_str());
            }
        }
    }

    // Injection happened in the provider; only use the library for pacing.
    frame.bytes.clear();
    frame.period_us = periodUS;
    return true;
}

size_t Data::InterfaceCount() const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    return m_ifaceInfos.size();
}

pcap_iface_mgr::InterfaceInfo Data::InterfaceAt(size_t idx) const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    if(idx >= m_ifaceInfos.size())
    {
        return pcap_iface_mgr::InterfaceInfo();
    }
    return m_ifaceInfos[idx];
}

pcap_iface_mgr::InterfaceSession* Data::SessionAt(size_t idx)
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    if(idx >= m_ifaceInfos.size())
    {
        return NULL;
    }
    return m_ifaceManager.find(m_ifaceInfos[idx].name);
}

const pcap_iface_mgr::InterfaceSession* Data::SessionAt(size_t idx) const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    if(idx >= m_ifaceInfos.size())
    {
        return NULL;
    }
    return m_ifaceManager.find(m_ifaceInfos[idx].name);
}

int32_t Data::InterfaceIndex(const pcap_iface_mgr::InterfaceSession* session) const
{
    if(session == NULL)
    {
        return -1;
    }

    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    for(size_t idx = 0; idx < m_ifaceInfos.size(); idx++)
    {
        if(m_ifaceInfos[idx].name == session->name())
        {
            return (int32_t)idx;
        }
    }
    return -1;
}

InterfaceUiState* Data::StateAt(size_t idx)
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    return (idx < m_ifaceStates.size()) ? m_ifaceStates[idx].get() : NULL;
}

const InterfaceUiState* Data::StateAt(size_t idx) const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    return (idx < m_ifaceStates.size()) ? m_ifaceStates[idx].get() : NULL;
}

Status_t Data::OpenInterface(size_t idx)
{
    const pcap_iface_mgr::InterfaceInfo info = InterfaceAt(idx);
    pcap_iface_mgr::InterfaceSession* session = SessionAt(idx);
    if((session == NULL) || info.name.empty())
    {
        return STATUS_ERROR;
    }
    if(session->is_open())
    {
        LogStderr("Port %s is already open\n", info.name.c_str());
        return STATUS_ERROR;
    }

    Status_t status = FromLibStatus(m_ifaceManager.open(info.name));
    if(status != STATUS_OK)
    {
        LogStderr("Failed to open port %s: %s\n",
            info.name.c_str(), m_ifaceManager.last_error().c_str());
        return status;
    }

    status = FromLibStatus(m_ifaceManager.start_capture(
        info.name, captureCallback, this));
    if(status != STATUS_OK)
    {
        LogStderr("Failed to start capture thread on %s: %s\n",
            info.name.c_str(), m_ifaceManager.last_error().c_str());
        m_ifaceManager.close(info.name);
    }
    return status;
}

Status_t Data::CloseInterface(size_t idx)
{
    const pcap_iface_mgr::InterfaceInfo info = InterfaceAt(idx);
    if(info.name.empty())
    {
        return STATUS_ERROR;
    }
    return FromLibStatus(m_ifaceManager.close(info.name));
}

Status_t Data::SetCaptureFilter(size_t idx, const std::string& filter)
{
    const pcap_iface_mgr::InterfaceInfo info = InterfaceAt(idx);
    if(info.name.empty())
    {
        return STATUS_ERROR;
    }

    const Status_t status =
        FromLibStatus(m_ifaceManager.set_filter(info.name, filter));
    if(status != STATUS_OK)
    {
        LogStderr("Couldn't set capture filter on %s: %s\n",
            info.name.c_str(), m_ifaceManager.last_error().c_str());
    }
    return status;
}

Status_t Data::StartTransmit(size_t idx)
{
    const pcap_iface_mgr::InterfaceInfo info = InterfaceAt(idx);
    pcap_iface_mgr::InterfaceSession* session = SessionAt(idx);
    InterfaceUiState* state = StateAt(idx);
    if((session == NULL) || (state == NULL) || info.name.empty())
    {
        return STATUS_ERROR;
    }
    if(!session->is_open())
    {
        return STATUS_ERROR;
    }
    if(session->transmit_active())
    {
        LogStderr("Transmitter on %s is already active\n",
            info.name.c_str());
        return STATUS_ERROR;
    }

    uint32_t threads = 0;
    {
        std::lock_guard<std::mutex> lock(state->txMutex);
        if(state->txPacket.name == "undefined")
        {
            return STATUS_ERROR;
        }

        const uint32_t overheadB = state->txPacket.def.GetPktOverhead();
        if(state->txPacket.def.pktLenB <= overheadB)
        {
            LogStderr("Invalid transmit packet length on %s\n",
                info.name.c_str());
            return STATUS_ERROR;
        }
        state->txPacket.def.payloadLen = state->txPacket.def.pktLenB - overheadB;

        threads = MAX(1u, MIN(state->txPacket.noThreads, MaxTxThreads()));
        state->txPacket.noThreads = threads;
    }

    const Status_t status = FromLibStatus(m_ifaceManager.start_transmit(
        info.name, threads, transmitProvider, state));
    if(status != STATUS_OK)
    {
        LogStderr("Failed to start transmitter on %s: %s\n",
            info.name.c_str(), m_ifaceManager.last_error().c_str());
    }
    return status;
}

void Data::StopTransmit(size_t idx)
{
    const pcap_iface_mgr::InterfaceInfo info = InterfaceAt(idx);
    if(!info.name.empty())
    {
        m_ifaceManager.stop_transmit(info.name);
    }
}

PktDef Data::TxPacket(size_t idx) const
{
    const InterfaceUiState* state = StateAt(idx);
    if(state == NULL)
    {
        return PktDef();
    }

    std::lock_guard<std::mutex> lock(state->txMutex);
    return state->txPacket;
}

void Data::SetTxPacket(size_t idx, const PktDef& txPacket)
{
    InterfaceUiState* state = StateAt(idx);
    const pcap_iface_mgr::InterfaceInfo info = InterfaceAt(idx);
    if((state == NULL) || info.name.empty())
    {
        return;
    }

    std::lock_guard<std::mutex> lock(state->txMutex);
    state->txPacket = txPacket;
    if(state->txPacket.def.ethHdr.srcMac.IsZero())
    {
        state->txPacket.def.ethHdr.srcMac = MACAddress(info.mac.bytes);
    }
    if(state->txPacket.def.ipHdr.srcAddress.ToUint32() == 0)
    {
        state->txPacket.def.ipHdr.srcAddress = IPv4Address(
            info.ipv4.bytes[0], info.ipv4.bytes[1],
            info.ipv4.bytes[2], info.ipv4.bytes[3]);
    }
}

pcap_iface_mgr::PacketStats& Data::RxStats(size_t idx)
{
    InterfaceUiState* state = StateAt(idx);
    return (state != NULL) ? state->rxStats : g_emptyStats;
}

uint64_t Data::UnsupportedPkts(size_t idx) const
{
    const InterfaceUiState* state = StateAt(idx);
    return (state != NULL) ? state->unsupportedPkts.load() : 0;
}

void Data::AddUnsupportedPkt(size_t idx)
{
    InterfaceUiState* state = StateAt(idx);
    if(state != NULL)
    {
        state->unsupportedPkts.fetch_add(1);
    }
}

bool Data::IsMACMe(MACAddress mac)
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    for(const auto& info : m_ifaceInfos)
    {
        if(MACAddress(info.mac.bytes) == mac)
        {
            return true;
        }
    }
    return false;
}

bool Data::IsIPv4Me(IPv4Address ipv4)
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    for(const auto& info : m_ifaceInfos)
    {
        const IPv4Address ifAddr(info.ipv4.bytes[0], info.ipv4.bytes[1],
            info.ipv4.bytes[2], info.ipv4.bytes[3]);
        if(ifAddr == ipv4)
        {
            return true;
        }
    }
    return false;
}

uint32_t Data::CapturingCount() const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    uint32_t count = 0;
    for(const auto& info : m_ifaceInfos)
    {
        const pcap_iface_mgr::InterfaceSession* session =
            m_ifaceManager.find(info.name);
        if((session != NULL) && session->capture_active())
        {
            count++;
        }
    }
    return count;
}

uint32_t Data::TransmittingCount() const
{
    std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
    uint32_t count = 0;
    for(const auto& info : m_ifaceInfos)
    {
        const pcap_iface_mgr::InterfaceSession* session =
            m_ifaceManager.find(info.name);
        if((session != NULL) && session->transmit_active())
        {
            count++;
        }
    }
    return count;
}

bool Data::IsRunning(void)
{
    return m_isRunning.load();
}

void Data::StopThreads(void)
{
    m_ifaceManager.close_all();
    m_isRunning = false;
}

void Data::UpdateStats()
{
    if(!m_isPaused)
    {
        Streams.UpdateStats();

        {
            std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
            for(auto& state : m_ifaceStates)
            {
                if(state != nullptr)
                {
                    state->rxStats.UpdateBandwidth(1000);
                }
            }
        }

        // The manager also updates this on its own 1000 ms timer; the explicit
        // call keeps the table current on slow/quiet terminals.
        m_ifaceManager.update_stats(1000);
    }
}

bool Data::IsPaused()
{
    return m_isPaused.load();
}

void Data::Pause()
{
    uint64_t nowUS = getTimeUS();

    if(m_isPaused.load())
    {
        uint64_t pauseStartUS = m_pauseStartUS.load();

        if(nowUS > pauseStartUS)
        {
            m_totalPausedUS.fetch_add(nowUS - pauseStartUS);
        }

        m_pauseStartUS = 0;
        m_isPaused = false;
        m_ifaceManager.start_stats_updates(1000, 1000);
    }
    else
    {
        m_pauseStartUS = nowUS;
        m_isPaused = true;
        m_ifaceManager.stop_stats_updates();
    }
}

uint64_t Data::GetActiveTimeMS(void)
{
    uint64_t nowUS = getTimeUS();
    uint64_t pausedUS = m_totalPausedUS.load();

    if(m_isPaused.load())
    {
        uint64_t pauseStartUS = m_pauseStartUS.load();

        if(nowUS > pauseStartUS)
        {
            pausedUS += nowUS - pauseStartUS;
        }
    }

    return (nowUS > pausedUS) ? (nowUS - pausedUS)/1000 : 0;
}

Status_t Data::LoadConfig(void)
{
    return Config.LoadFromXmlFile(m_configFilePath);
}

Status_t Data::SaveConfig(void)
{
    return Config.SaveToXmlFile(m_configFilePath);
}
