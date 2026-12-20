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

#include "port.h"

#include <cstdio>
#include <cstring>
#include <net/if.h>
#include <net/if_arp.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {

pcap_iface_mgr::MacAddress ToLibMac(const MACAddress& mac)
{
    pcap_iface_mgr::MacAddress out;
    mac.ToByteArray(out.bytes);
    return out;
}

pcap_iface_mgr::Ipv4Address ToLibIp(const IPv4Address& ip)
{
    pcap_iface_mgr::Ipv4Address out;
    ip.ToByteArray(out.bytes);
    return out;
}

} // namespace

PortPCAP::PortPCAP(uint32_t _id, const char * _name, MACAddress _mac, IPv4Address _ip) :
    id(_id), macAddress(_mac), ipAddress(_ip)
{
    m_rxCallback = NULL;
    m_txCallback = NULL;
    m_pRef = NULL;
    ifName[0] = '\0';
    if(_name != NULL)
    {
        snprintf(ifName, sizeof(ifName), "%s", _name);
    }

    m_session = std::make_unique<pcap_iface_mgr::InterfaceSession>(
        ifName, ToLibMac(_mac), ToLibIp(_ip));
}

void PortPCAP::SetRxCallback(fPCAPRecvCallback rxCallback, void * pRef)
{
    m_rxCallback = rxCallback;
    m_pRef = pRef;
}

void PortPCAP::SetTxCallback(fPCAPTransmitCallback txCallback, void * pRef)
{
    m_txCallback = txCallback;
    m_pRef = pRef;
}

void PortPCAP::UpdateAddresses(MACAddress mac, IPv4Address ip)
{
    macAddress = mac;
    ipAddress = ip;
    if(m_session)
    {
        m_session->update_addresses(ToLibMac(mac), ToLibIp(ip));
    }
}

Status_t GetMacAddress(const char * ifName, MACAddress &mac)
{
    struct ifreq ifr;
    size_t if_name_len = strlen(ifName);
    if(if_name_len < sizeof(ifr.ifr_name))
    {
        memcpy(ifr.ifr_name, ifName, if_name_len);
        ifr.ifr_name[if_name_len] = 0;

        int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
        if(fd == -1)
        {
            return STATUS_ERROR;
        }
        else if(ioctl(fd, SIOCGIFHWADDR, &ifr) == -1)
        {
            close(fd);
            return STATUS_ERROR;
        }
        else if((ifr.ifr_hwaddr.sa_family != ARPHRD_ETHER) &&
                (ifr.ifr_hwaddr.sa_family != ARPHRD_LOOPBACK))
        {
            close(fd);
            return STATUS_ERROR;
        }
        else
        {
            const unsigned char* macStr =
                reinterpret_cast<const unsigned char *>(ifr.ifr_hwaddr.sa_data);
            mac.FromByteArray(macStr);
            close(fd);
            return STATUS_OK;
        }
    }
    return STATUS_ERROR;
}

Status_t PortPCAP::PortClose()
{
    StopCapture();
    StopTransmit();

    if(m_session && m_session->is_open())
    {
        m_session->close();
    }

    isActive = false;
    isTxActive = false;
    return STATUS_OK;
}

Status_t PortPCAP::PortOpen()
{
    if(!m_session)
    {
        return STATUS_ERROR;
    }
    if(m_session->is_open())
    {
        fprintf(stderr, "Port %s is already open\n", ifName);
        return STATUS_ERROR;
    }

    if(m_session->open() != pcap_iface_mgr::Status::Ok)
    {
        fprintf(stderr, "Failed to open port %s: %s\n",
            ifName, m_session->last_error().c_str());
        return STATUS_ERROR;
    }

    StartCapture();
    return STATUS_OK;
}

Status_t PortPCAP::SetCaptureFilter(const char * filter)
{
    if(filter == NULL)
    {
        return STATUS_ERROR;
    }

    const std::string newFilter(filter);
    if(m_session && m_session->set_filter(newFilter) != pcap_iface_mgr::Status::Ok)
    {
        fprintf(stderr, "Couldn't set capture filter on %s: %s\n",
            ifName, m_session->last_error().c_str());
        return STATUS_ERROR;
    }

    // An empty filter means "accept all". The shared library also reapplies
    // this string on the next PortOpen().
    m_filterStr = newFilter;
    return STATUS_OK;
}

void PortPCAP::CaptureCallback(pcap_iface_mgr::InterfaceSession&,
    const pcap_iface_mgr::CapturedPacket& packet,
    void* user)
{
    PortPCAP* self = static_cast<PortPCAP*>(user);
    if((self == NULL) || (self->m_rxCallback == NULL))
    {
        return;
    }

    self->m_rxCallback(self, self->m_pRef,
        packet.data, packet.length, packet.timestamp);
}

bool PortPCAP::TransmitProvider(pcap_iface_mgr::InterfaceSession& session,
    pcap_iface_mgr::TransmitFrame& frame,
    void* user)
{
    PortPCAP* self = static_cast<PortPCAP*>(user);
    if((self == NULL) || !self->isTxActive.load())
    {
        return false;
    }

    uint8_t payload[pcap_iface_mgr::kMaxCaptureBytes];
    uint8_t pPacket[pcap_iface_mgr::kMaxCaptureBytes];
    uint32_t pktLen = 0;
    uint32_t periodUS = 0;
    bool injected = false;

    // Hold the transmit-definition lock across build + inject. The shared
    // library calls this provider before it would send, so we inject here and
    // return an empty frame to keep sequence numbers ordered across workers.
    {
        std::lock_guard<std::mutex> lock(self->m_txDefMutex);
        if(!self->isTxActive.load())
        {
            return false;
        }

        periodUS = self->m_txPktDef.periodUS;

        uint16_t seqNo = self->m_txPktDef.def.ethHdr.seqNo;
        self->m_txPktDef.def.ethHdr.seqNo++;

        UNPACK_U32_ARR(payload, 0, (uint32_t)seqNo);

        uint32_t fillLen = MIN(self->m_txPktDef.def.payloadLen,
            (uint32_t)(sizeof(payload) - 4));
        for(uint32_t i = 4; i < fillLen; i++)
        {
            seqNo++;
            payload[i] = (uint8_t)(seqNo & 0xFF);
        }

        uint32_t builtLen = self->m_txPktDef.def.Build(pPacket, payload);
        if((builtLen > 0) && (builtLen <= sizeof(pPacket)))
        {
            pktLen = builtLen;
            injected =
                (session.send(pPacket, pktLen) == pcap_iface_mgr::Status::Ok);
            if(!injected)
            {
                fprintf(stderr, "Failed to inject packet on %s: %s\n",
                    self->ifName, session.last_error().c_str());
            }
        }
    }

    if(injected && (self->m_txCallback != NULL))
    {
        self->m_txCallback(self, self->m_pRef, pPacket, pktLen);
    }

    // The frame was already injected above; only use the library's pacing.
    frame.bytes.clear();
    frame.period_us = periodUS;
    return true;
}

void PortPCAP::StartCapture()
{
    if(!m_session || isActive.load())
    {
        return;
    }

    if(m_session->start_capture(&PortPCAP::CaptureCallback, this) ==
        pcap_iface_mgr::Status::Ok)
    {
        isActive = true;
    }
    else
    {
        isActive = false;
        fprintf(stderr, "Failed to start capture thread on %s: %s\n",
            ifName, m_session->last_error().c_str());
    }
}

void PortPCAP::StopCapture()
{
    isActive = false;
    if(m_session)
    {
        m_session->stop_capture();
    }
}

Status_t PortPCAP::StartTransmit()
{
    if(!m_session || !m_session->is_open())
    {
        return STATUS_ERROR;
    }
    if(isTxActive.load())
    {
        fprintf(stderr, "Transmitter on %s is already active\n", ifName);
        return STATUS_ERROR;
    }

    uint32_t noThreads = 0;
    {
        std::lock_guard<std::mutex> lock(m_txDefMutex);
        if(m_txPktDef.name == "undefined")
        {
            return STATUS_ERROR;
        }

        // GetPktOverhead() accounts for the ethernet, C-tag, R-tag, IP and
        // UDP headers.
        uint32_t overheadB = m_txPktDef.def.GetPktOverhead();
        if(m_txPktDef.def.pktLenB <= overheadB)
        {
            fprintf(stderr, "Invalid transmit packet length on %s\n", ifName);
            return STATUS_ERROR;
        }
        m_txPktDef.def.payloadLen = m_txPktDef.def.pktLenB - overheadB;

        noThreads = MAX(1u, MIN(m_txPktDef.noThreads, MaxTxThreads()));
        m_txPktDef.noThreads = noThreads;
    }

    bool expected = false;
    if(!isTxActive.compare_exchange_strong(expected, true))
    {
        fprintf(stderr, "Transmitter on %s is already active\n", ifName);
        return STATUS_ERROR;
    }

    if(m_session->start_transmit(noThreads, &PortPCAP::TransmitProvider, this) !=
        pcap_iface_mgr::Status::Ok)
    {
        isTxActive = false;
        fprintf(stderr, "Failed to start transmitter on %s: %s\n",
            ifName, m_session->last_error().c_str());
        return STATUS_ERROR;
    }

    return STATUS_OK;
}

void PortPCAP::StopTransmit()
{
    isTxActive = false;
    if(m_session)
    {
        m_session->stop_transmit();
    }
}

void PortPCAP::SetTxPacket(const PktDef & txPktDef)
{
    std::lock_guard<std::mutex> lock(m_txDefMutex);
    m_txPktDef = txPktDef;
    if(m_txPktDef.def.ethHdr.srcMac.IsZero())
    {
        m_txPktDef.def.ethHdr.srcMac = macAddress;
    }
    if(m_txPktDef.def.ipHdr.srcAddress.ToUint32() == 0)
    {
        m_txPktDef.def.ipHdr.srcAddress = ipAddress;
    }
}

void PortPCAP::UpdateStats()
{
    if(m_session)
    {
        RxStats.SetOversizePkts(m_session->stats().rx_oversize_packets());
    }

    RxStats.UpdateBandwidth(1000);
    TxStats.UpdateBandwidth(1000);
}
