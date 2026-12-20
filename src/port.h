/*
The MIT License (MIT)

Copyright (c) 2019 David Verbree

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

#ifndef PORT_H
#define PORT_H

#include "common.h"
#include <net/if.h>
#include "mac_address.h"
#include "ipv4_address.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include "pkt_parser.h"
#include "pkt_defs.h"
#include <pktstats.h>

#include "pcap_iface_mgr/interface_session.hpp"

// Transmit threads are bounded by the CPU capacity of the machine this
// binary is running on (hardware_concurrency() can return 0 on some systems).
inline uint32_t MaxTxThreads()
{
    static const uint32_t cores = []() -> uint32_t
    {
        uint32_t n = std::thread::hardware_concurrency();
        return (n == 0) ? 1u : n;
    }();
    return cores;
}

class PortPCAP;

typedef void(*fPCAPRecvCallback)(PortPCAP *, void *pRef, const uint8_t *, uint32_t, struct timeval ts);
typedef void(*fPCAPTransmitCallback)(PortPCAP *, void *pRef, const uint8_t *, uint32_t);

// BabyShark-facing port object. pcap lifecycle, capture threads, transmit
// threads, filters and offload handling are delegated to pcap_iface_mgr; this
// class keeps the application's packet definition, callbacks and stats view.
class PortPCAP
{
    std::unique_ptr<pcap_iface_mgr::InterfaceSession> m_session;

    // Guards the transmit definition and its sequence number. All transmit
    // workers hold this across frame construction and injection so packets
    // leave in sequence-number order. RX never takes it.
    std::mutex m_txDefMutex;
    PktDef m_txPktDef;

    std::string m_filterStr;

    static void CaptureCallback(pcap_iface_mgr::InterfaceSession& session,
        const pcap_iface_mgr::CapturedPacket& packet,
        void* user);
    static bool TransmitProvider(pcap_iface_mgr::InterfaceSession& session,
        pcap_iface_mgr::TransmitFrame& frame,
        void* user);

    public:
    uint32_t id;
    char ifName[256];
    MACAddress macAddress;
    IPv4Address ipAddress;
    fPCAPRecvCallback m_rxCallback;
    fPCAPTransmitCallback m_txCallback;
    void * m_pRef;

    std::atomic<bool> isActive{false};
    std::atomic<bool> isTxActive{false};

    PktStats RxStats;
    PktStats TxStats;

    PortPCAP(uint32_t _id, const char * _name, MACAddress _mac, IPv4Address _ip);

    void SetRxCallback(fPCAPRecvCallback rxCallback, void * pRef);
    void SetTxCallback(fPCAPTransmitCallback txCallback, void * pRef);

    // Return a snapshot under m_txDefMutex: callers must not touch
    // m_txPktDef directly while the transmit thread updates its sequence
    // number.
    PktDef TxPacket()
    {
        std::lock_guard<std::mutex> lock(m_txDefMutex);
        return m_txPktDef;
    }
    void SetTxPacket(const PktDef &txPktDef);

    // Updates the address metadata held by both this object and the shared
    // library session (used when interfaces are re-queried).
    void UpdateAddresses(MACAddress mac, IPv4Address ip);

    Status_t PortOpen();
    Status_t PortClose();
    void StartCapture();
    void StopCapture();
    Status_t StartTransmit();
    void StopTransmit();
    Status_t SetCaptureFilter(const char * filter);

    // Advances app-facing bandwidth decay and copies library-maintained
    // oversize counts into RxStats.
    void UpdateStats();
};

Status_t GetMacAddress(const char * ifName, MACAddress &mac);

#endif
