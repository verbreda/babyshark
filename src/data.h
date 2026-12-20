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

#ifndef DATA_H
#define DATA_H

#include "common.h"
#include "mac_address.h"
#include "ipv4_address.h"
#include "streamlist.h"
#include "loglist.h"
#include "pktstats.h"
#include "arpdata.h"
#include "icmpdata.h"
#include "igmpdata.h"
#include "config.h"

#include "pcap_iface_mgr/interface_manager.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

// BabyShark-only state that has no place in the generic pcap library.
// pcap handles, capture threads, transmit threads, filters and wire statistics
// live in pcap_iface_mgr::InterfaceManager/InterfaceSession.
struct InterfaceUiState
{
    std::string name;
    uint32_t id = 0;

    // Library stats count every captured frame. BabyShark's stats table
    // deliberately excludes unsupported frames, so keep an app-facing copy.
    pcap_iface_mgr::PacketStats rxStats;
    std::atomic<uint64_t> unsupportedPkts{0};

    // Guards the live transmit definition and its sequence number across all
    // transmit workers for this interface.
    mutable std::mutex txMutex;
    PktDef txPacket;

    InterfaceUiState() = default;
    InterfaceUiState(const InterfaceUiState&) = delete;
    InterfaceUiState& operator=(const InterfaceUiState&) = delete;
};

class Data
{
    std::atomic<bool> m_isRunning;
    std::atomic<bool> m_isPaused;
    std::atomic<uint64_t> m_totalPausedUS;
    std::atomic<uint64_t> m_pauseStartUS;
    std::atomic<bool> m_showWireStats;
    std::atomic<bool> m_showPortNames;
    std::atomic<bool> m_enableMouse;

    std::string m_configFilePath;

    // Direct library dependency: all pcap/interface work goes through here.
    pcap_iface_mgr::InterfaceManager m_ifaceManager;

    // Recursive so a page can hold LockInterfaces() across a table draw while
    // the table's helper calls take the same lock.
    mutable std::recursive_mutex m_ifaceMutex;
    std::vector<pcap_iface_mgr::InterfaceInfo> m_ifaceInfos;
    std::vector<std::unique_ptr<InterfaceUiState>> m_ifaceStates;
    uint32_t m_selectedIdx = 0;
    std::string m_lastIfaceQueryError;

    InterfaceUiState* StateAt(size_t idx);
    const InterfaceUiState* StateAt(size_t idx) const;
    void RebuildInterfaceState(
        const std::vector<pcap_iface_mgr::InterfaceInfo>& interfaces);

    public:

    Data();
    explicit Data(const std::string& configFilePath);
    ~Data();

    const std::string & GetConfigFilePath() const { return m_configFilePath; }

    Status_t LoadInterfaces();
    std::string LastQueryError() const;

    void SetPortNames(bool enabled) { m_showPortNames = enabled; }
    bool IsPortNamesEnabled(void) { return m_showPortNames.load(); }

    void SetWireStats();
    void SetDataStats();
    bool IsWireStats();
    bool IsRunning(void);
    bool IsMouseEnabled(void);
    void SetMouseEnabled(void);
    void SetMouseDisabled(void);

    bool IsPaused();
    void Pause();
    uint64_t GetActiveTimeMS(void);

    bool IsMACMe(MACAddress mac);
    bool IsIPv4Me(IPv4Address ipv4);

    void StopThreads(void);

    // Library-facing interface access. Callers use the returned
    // InterfaceSession/InterfaceInfo directly for status and packet actions.
    size_t InterfaceCount() const;
    pcap_iface_mgr::InterfaceInfo InterfaceAt(size_t idx) const;
    pcap_iface_mgr::InterfaceSession* SessionAt(size_t idx);
    const pcap_iface_mgr::InterfaceSession* SessionAt(size_t idx) const;
    int32_t InterfaceIndex(const pcap_iface_mgr::InterfaceSession* session) const;

    Status_t OpenInterface(size_t idx);
    Status_t CloseInterface(size_t idx);
    Status_t SetCaptureFilter(size_t idx, const std::string& filter);
    Status_t StartTransmit(size_t idx);
    void StopTransmit(size_t idx);

    // App-owned transmit definition for an interface.
    PktDef TxPacket(size_t idx) const;
    void SetTxPacket(size_t idx, const PktDef& txPacket);

    // App-facing RX stats (parsed/fragment frames only) and unsupported count.
    pcap_iface_mgr::PacketStats& RxStats(size_t idx);
    uint64_t UnsupportedPkts(size_t idx) const;
    void AddUnsupportedPkt(size_t idx);

    void LockInterfaces() { m_ifaceMutex.lock(); }
    void UnlockInterfaces() { m_ifaceMutex.unlock(); }

    uint32_t SelectedIdx() const
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        return m_selectedIdx;
    }
    void SetSelectedIdx(uint32_t selectedIdx)
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        if(selectedIdx < m_ifaceInfos.size())
        {
            m_selectedIdx = selectedIdx;
        }
    }
    void Home()
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        m_selectedIdx = 0;
    }
    void End()
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        m_selectedIdx = m_ifaceInfos.empty() ? 0 :
            (uint32_t)(m_ifaceInfos.size() - 1);
    }
    void PageUp()
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        m_selectedIdx = (m_selectedIdx >= PAGE_SCROLL_DEFAULT_COUNT) ?
            m_selectedIdx - PAGE_SCROLL_DEFAULT_COUNT : 0;
    }
    void PageDown()
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        if(m_ifaceInfos.empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx =
            (m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT < m_ifaceInfos.size()) ?
            m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT :
            (uint32_t)(m_ifaceInfos.size() - 1);
    }
    void LineUp()
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        m_selectedIdx = (m_selectedIdx > 0) ? m_selectedIdx - 1 : 0;
    }
    void LineDown()
    {
        std::lock_guard<std::recursive_mutex> lock(m_ifaceMutex);
        if(m_ifaceInfos.empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx = (m_selectedIdx + 1 < m_ifaceInfos.size()) ?
            m_selectedIdx + 1 : (uint32_t)(m_ifaceInfos.size() - 1);
    }

    uint32_t CapturingCount() const;
    uint32_t TransmittingCount() const;

    StreamList Streams;
    LogList Log;

    ARPData ARP;
    ICMPData ICMP;
    IGMPData IGMP;
    ConfigData Config;

    Status_t LoadConfig(void);
    Status_t SaveConfig(void);

    void UpdateStats();
};

#endif
