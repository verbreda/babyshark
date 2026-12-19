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
#include <pcap.h>
#include <net/if.h>
#include "mac_address.h"
#include "ipv4_address.h"
#include <mutex>
#include <thread>
#include <vector>
#include "pkt_parser.h"
#include "pkt_defs.h"
#include <atomic>
#include <pktstats.h>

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

class PortPCAP
{
    // Guards the transmit definition and its sequence number. Transmit
    // threads hold it across frame construction and pcap_inject() so packets
    // leave in sequence-number order. Reception never takes it, so building a
    // frame cannot block RX.
    std::mutex m_txDefMutex;

    // Guards m_pcap and all associated libpcap/filter state. RX and TX take
    // this only around pcap_next_ex()/pcap_inject() and filter updates.
    std::mutex m_pcapMutex;

    pcap_t* m_pcap;
    struct bpf_program m_pcapFilter;
    bpf_u_int32 m_pcapMask;
    bpf_u_int32 m_pcapNet;

    char m_filterStr[256];

    char m_pcap_errbuf[PCAP_ERRBUF_SIZE];
    PktDef m_txPktDef;

    // Serializes capture-thread start/stop. Kept separate from the pcap and
    // TX-definition mutexes because joining must not block a thread that
    // holds either of them.
    std::mutex m_captureMutex;
    std::thread m_captureThreadRef;

    // Serializes transmit-thread start/stop and guards m_noTxThreads and
    // m_transmitThreadRef. Separate from the pcap and TX-definition mutexes
    // for the same reason: a join must not wait on a thread that holds them.
    std::mutex m_txMutex;
    uint32_t m_noTxThreads;
    // Sized at runtime to the actual number of transmit threads started.
    std::vector<std::thread> m_transmitThreadRef;

    // Set when PortOpen() disabled GRO/LRO so PortClose() can restore the
    // host interface settings. Guarded by m_pcapMutex.
    bool m_groOffloadWasDisabled;
    bool m_lroOffloadWasDisabled;

    void DisableRxOffloads();
    void RestoreRxOffloads();

    void captureThread();
    void transmitThread();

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


    public:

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
    Status_t PortOpen();
    Status_t PortClose();
    uint32_t PortRecvRawPacket(uint8_t *pBuffer, struct timeval *pTS);
    void StartCapture();
    void StopCapture();
    Status_t StartTransmit();
    void StopTransmit();

    Status_t SetCaptureFilter(const char * filter);
};

Status_t GetMacAddress(const char * ifName, MACAddress &mac);


#endif