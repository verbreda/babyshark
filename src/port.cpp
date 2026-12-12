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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/ip.h>
#include <linux/if_ether.h>
#include <arpa/inet.h>
#include <linux/if_packet.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/ether.h>
#include <linux/if.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <pcap.h>
#include "eth_parser.h"
#include <thread>
#include <linux/ethtool.h>
#include <linux/sockios.h>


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
    m_pcap = NULL;
    m_filterStr[0] = 0;
    m_pcap_errbuf[0] = 0;
    m_pcapNet = 0;
    m_pcapMask = PCAP_NETMASK_UNKNOWN;
    memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
    m_noTxThreads = 0;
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

int DisableRxOffloads(const char *ifname) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);

    // 1. Disable GRO (Generic Receive Offload)
    struct ethtool_value eval;
    eval.cmd = ETHTOOL_SGRO;
    eval.data = 0; // 0 = off, 1 = on
    ifr.ifr_data = (__caddr_t)&eval;

    if (ioctl(fd, SIOCETHTOOL, &ifr) < 0) {
        perror("ioctl(ETHTOOL_SGRO)");
        close(fd);
        return -1;
    }

    // 2. Disable LRO (Large Receive Offload) via ETHTOOL_GFLAGS / ETHTOOL_SFLAGS
    eval.cmd = ETHTOOL_GFLAGS;
    ifr.ifr_data = (__caddr_t)&eval;
    if (ioctl(fd, SIOCETHTOOL, &ifr) == 0) {
        eval.cmd = ETHTOOL_SFLAGS;
        eval.data &= ~ETH_FLAG_LRO; // Clear LRO flag
        if (ioctl(fd, SIOCETHTOOL, &ifr) < 0) {
            perror("ioctl(ETHTOOL_SFLAGS)");
            close(fd);
            return -1;
        }
    }

    close(fd);
    return 0;
}

Status_t GetMacAddress(const char * ifName, MACAddress &mac)
{
    struct ifreq ifr;
    size_t if_name_len=strlen(ifName);
    if (if_name_len<sizeof(ifr.ifr_name))
    {
        memcpy(ifr.ifr_name,ifName,if_name_len);
        ifr.ifr_name[if_name_len]=0;

        int fd=socket(AF_UNIX,SOCK_DGRAM,0);
        if (fd==-1)
        {
            return STATUS_ERROR;
        }
        else if (ioctl(fd,SIOCGIFHWADDR,&ifr)==-1)
        {
            close(fd);
            return STATUS_ERROR;
        }
        else if((ifr.ifr_hwaddr.sa_family!=ARPHRD_ETHER) && (ifr.ifr_hwaddr.sa_family!=ARPHRD_LOOPBACK))
        {
            close(fd);
            return STATUS_ERROR;
        }
        else
        {
            const unsigned char* macStr = (unsigned char*)ifr.ifr_hwaddr.sa_data;

            mac.FromByteArray(macStr);
            close(fd);
            return STATUS_OK;
        }
    }
    else
    {
        return STATUS_ERROR;
    }
}


Status_t PortPCAP::PortClose()
{
    StopCapture();
    StopTransmit();
    m_mutex.lock();
    if(m_pcap != NULL)
    {
        pcap_close(m_pcap);
        m_pcap = NULL;
    }
    pcap_freecode(&m_pcapFilter);
    memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
    isActive = false;
    isTxActive = false;
    m_mutex.unlock();
    return STATUS_OK;
}

Status_t PortPCAP::PortOpen()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        if(m_pcap != NULL)
        {
            fprintf(stderr, "Port %s is already open\n", ifName);
            return STATUS_ERROR;
        }

        DisableRxOffloads(ifName);

        m_pcapNet = 0;
        m_pcapMask = PCAP_NETMASK_UNKNOWN;
        if (pcap_lookupnet(ifName, &m_pcapNet, &m_pcapMask, m_pcap_errbuf) == -1)
        {
            fprintf(stderr, "Couldn't get netmask for device %s: %s\n", ifName, m_pcap_errbuf);
            m_pcapNet = 0;
            m_pcapMask = PCAP_NETMASK_UNKNOWN;
        }

        pcap_t *pCap = pcap_create(ifName, m_pcap_errbuf);
        if (pCap == NULL)
        {
            printf("Failed to create pcap device %s: %s\r\n", ifName, m_pcap_errbuf);
            return STATUS_ERROR;
        }
        m_pcap = pCap;

        pcap_set_snaplen(m_pcap, 65535);       // Prevent accidental truncation
        pcap_set_promisc(m_pcap, 1);           // Optional: promiscuous mode
        pcap_set_immediate_mode(m_pcap, 1);    // Deliver packets immediately witho

        if (pcap_activate(m_pcap) < 0) 
        {
            fprintf(stderr, "Activate error: %s\n", pcap_geterr(m_pcap));
            return STATUS_ERROR;
        }

        if(strlen(m_filterStr) > 0)
        {
            // Release a program compiled while the port was closed.
            pcap_freecode(&m_pcapFilter);
            memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
            if( 0 != pcap_compile(m_pcap, &m_pcapFilter, m_filterStr, 0, m_pcapNet))
            {
                fprintf(stderr, "Couldn't parse filter %s: %s\n", m_filterStr, pcap_geterr(m_pcap));
                pcap_close(m_pcap);
                m_pcap = NULL;
                memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
                return STATUS_ERROR;
            }
            if (pcap_setfilter(m_pcap, &m_pcapFilter) == -1)
            {
                fprintf(stderr, "Couldn't install filter %s: %s\n", m_filterStr, pcap_geterr(m_pcap));
                pcap_freecode(&m_pcapFilter);
                memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
                pcap_close(m_pcap);
                m_pcap = NULL;
                return STATUS_ERROR;
            }
        }

        //pcap_set_immediate_mode(pcap, 1);
        if (pcap_setnonblock(m_pcap, 1, m_pcap_errbuf) == -1)
        {
            fprintf(stderr, "Couldn't set nonblocking mode on %s: %s\n", ifName, m_pcap_errbuf);
            pcap_freecode(&m_pcapFilter);
            memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
            pcap_close(m_pcap);
            m_pcap = NULL;
            return STATUS_ERROR;
        }
    }

    StartCapture();

    return STATUS_OK;
}

Status_t PortPCAP::SetCaptureFilter(const char * filter)
{
    if (filter == NULL)
    {
        return STATUS_ERROR;
    }

    // An empty filter removes any installed capture filter: libpcap compiles
    // "" to a single-instruction accept-all program, so the port goes back to
    // capturing every packet. The stored string is blanked below so a later
    // PortOpen() installs nothing.
    //
    // m_pcapNet is only meaningful after a successful PortOpen(). Compile
    // against the link type directly so no extra live handle (and no extra
    // privilege/device open) is needed just to validate a filter string.
    bpf_u_int32 net = PCAP_NETMASK_UNKNOWN;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_pcap != NULL)
        {
            net = m_pcapNet;
        }
    }

    pcap_t *pDead = pcap_open_dead(DLT_EN10MB, ETH_MAX_PKT_LEN_B);
    if(pDead == NULL)
    {
        return STATUS_ERROR;
    }

    struct bpf_program newFilter;
    memset(&newFilter, 0, sizeof(newFilter));
    if(pcap_compile(pDead, &newFilter, filter, 1, net) != 0)
    {
        fprintf(stderr, "Couldn't parse filter %s: %s\n",
            filter, pcap_geterr(pDead));
        pcap_close(pDead);
        return STATUS_ERROR;
    }
    // pcap_close() does not free the caller-owned compiled program; that is
    // done below once the filter has been installed or rejected.
    pcap_close(pDead);

    std::lock_guard<std::mutex> lock(m_mutex);
    // Apply immediately when the port is already open; otherwise PortOpen()
    // will install the stored string on the next open.
    if(m_pcap != NULL)
    {
        if(pcap_setfilter(m_pcap, &newFilter) == -1)
        {
            fprintf(stderr, "Couldn't install filter %s: %s\n",
                filter, pcap_geterr(m_pcap));
            pcap_freecode(&newFilter);
            return STATUS_ERROR;
        }
    }
    pcap_freecode(&m_pcapFilter);
    memset(&m_pcapFilter, 0, sizeof(m_pcapFilter));
    m_pcapFilter = newFilter;
    snprintf(m_filterStr, sizeof(m_filterStr), "%s", filter);

    return STATUS_OK;
}

void PortPCAP::captureThread()
{
    uint8_t pPacket[ETH_MAX_PKT_LEN_B];
    while(isActive.load())
    {
        struct timeval ts;
        uint32_t packetLen = PortRecvRawPacket(pPacket, &ts);

        if(packetLen > 0)
        {
            if(m_rxCallback != NULL)
            {
                m_rxCallback(this, m_pRef, pPacket, packetLen, ts);
            }
        }
        else
        {
            // Avoid spinning at ~200k wakeups/s while idle: wait for the
            // pcap handle to become readable instead of sleeping a few us.
            int fd = -1;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if(m_pcap != NULL)
                {
                    fd = pcap_get_selectable_fd(m_pcap);
                }
            }

            if(fd >= 0)
            {
                struct pollfd pfd;
                pfd.fd = fd;
                pfd.events = POLLIN;
                pfd.revents = 0;
                poll(&pfd, 1, 50);
            }
            else
            {
                // Some pcap backends have no selectable descriptor.
                usleep(50000);
            }
        }

    }
}

void PortPCAP::transmitThread()
{
    uint8_t payload[ETH_MAX_PKT_LEN_B];

    uint8_t pPacket[ETH_MAX_PKT_LEN_B];

    while(isTxActive.load())
    {
        uint32_t pktLen = 0;
        uint32_t periodUS = 1;
        bool injected = false;

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            // Zero means no sleep between transmissions (maximum rate).
            periodUS = m_txPktDef.periodUS;

            if(m_pcap != NULL)
            {
                uint16_t seqNo = m_txPktDef.def.ethHdr.seqNo;
                m_txPktDef.def.ethHdr.seqNo++;

                UNPACK_U32_ARR(payload, 0, (uint32_t)seqNo);

                uint32_t fillLen = MIN(m_txPktDef.def.payloadLen,
                    (uint32_t)(sizeof(payload) - 4));
                for(uint32_t i=4; i< fillLen; i++)
                {
                    seqNo++;
                    payload[i] = (uint8_t)(seqNo & 0xFF);
                }

                uint32_t builtLen = m_txPktDef.def.Build(pPacket, payload);
                if((builtLen > 0) && (builtLen <= sizeof(pPacket)))
                {
                    if(pcap_inject(m_pcap, pPacket, builtLen) == (int)builtLen)
                    {
                        pktLen = builtLen;
                        injected = true;
                    }
                    else
                    {
                        fprintf(stderr, "Failed to inject packet on %s: %s\n",
                            ifName, pcap_geterr(m_pcap));
                    }
                }
            }
        }

        if(injected && (m_txCallback != NULL))
        {
            m_txCallback(this, m_pRef, pPacket, pktLen);
        }

        if(periodUS > 0)
        {
            usleep((useconds_t)periodUS);
        }
    }
}

void PortPCAP::StartCapture()
{
    std::lock_guard<std::mutex> lock(m_captureMutex);

    if(isActive.load())
    {
        // Idempotent: do not overwrite a joinable thread handle.
        return;
    }

    // Reap a thread that has already exited but was never joined before its
    // handle is overwritten.
    if(m_captureThreadRef.joinable())
    {
        m_captureThreadRef.join();
    }

    isActive = true;
    try
    {
        m_captureThreadRef = std::thread (&PortPCAP::captureThread, this);
    }
    catch(...)
    {
        isActive = false;
        fprintf(stderr, "Failed to start capture thread on %s\n", ifName);
    }
}

void PortPCAP::StopCapture()
{
    isActive = false;

    // Serialize with StartCapture() so only one thread joins the handle.
    std::lock_guard<std::mutex> lock(m_captureMutex);
    if (m_captureThreadRef.joinable())
    {
        m_captureThreadRef.join();
    }
}

uint32_t PortPCAP::PortRecvRawPacket(uint8_t *pBuffer, struct timeval *pTS)
{
    struct pcap_pkthdr *pHeader = NULL; /* The header that pcap gives us */
    const u_char *pBuf = NULL;

    uint32_t ret = 0;

    std::lock_guard<std::mutex> lock(m_mutex);

    if(m_pcap != NULL)
    {
        /* Grab a packet -- if we disabled rx offload on NIC and set immediate mode, this
        should only ever return one packet of up to MTU+L2 headers size and in this case the 
        len should always equal caplen
        */
        int rc = pcap_next_ex(m_pcap, &pHeader, &pBuf);

        if ((rc == 1) && (pHeader != NULL) && (pBuf != NULL) && 
        (pHeader->caplen > 0) && (pHeader->caplen <= ETH_MAX_PKT_LEN_B))
        {
            memcpy(pBuffer, pBuf, pHeader->caplen);
            *pTS = pHeader->ts;
            ret = (uint32_t)pHeader->caplen;
        }
    }

    return ret;
}


Status_t PortPCAP::StartTransmit()
{
    // Serializes start/stop and guards m_noTxThreads/m_transmitThreadRef.
    std::lock_guard<std::mutex> txLock(m_txMutex);

    if(isTxActive.load())
    {
        fprintf(stderr, "Transmitter on %s is already active\n", ifName);
        return STATUS_ERROR;
    }

    uint32_t noThreads = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if(m_txPktDef.name == "undefined")
        {
            return STATUS_OK;
        }

        // GetPktOverhead() accounts for the ethernet, C-tag, R-tag, IP and UDP headers.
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

    m_noTxThreads = noThreads;
    m_transmitThreadRef.clear();
    m_transmitThreadRef.resize(m_noTxThreads);
    for(uint32_t i=0; i< m_noTxThreads; i++)
    {
        try
        {
            m_transmitThreadRef[i] = std::thread (&PortPCAP::transmitThread, this);
        }
        catch(...)
        {
            fprintf(stderr, "Failed to start transmit thread on %s\n", ifName);
            isTxActive = false;
            for(uint32_t j=0; j< i; j++)
            {
                if(m_transmitThreadRef[j].joinable())
                {
                    m_transmitThreadRef[j].join();
                }
            }
            m_noTxThreads = 0;
            m_transmitThreadRef.clear();
            return STATUS_ERROR;
        }
    }

    for(uint32_t i=0; i< m_noTxThreads; i++)
    {
        if(!m_transmitThreadRef[i].joinable())
        {
            isTxActive = false;
            for(uint32_t j=0; j< i; j++)
            {
                if(m_transmitThreadRef[j].joinable())
                {
                    m_transmitThreadRef[j].join();
                }
            }
            m_noTxThreads = 0;
            m_transmitThreadRef.clear();
            return STATUS_ERROR;
        }
    }

    return STATUS_OK;
}

void PortPCAP::StopTransmit()
{
    // Serializes with StartTransmit() and guards m_noTxThreads and
    // m_transmitThreadRef. Transmit threads never take this mutex, so joining
    // while holding it cannot deadlock.
    std::lock_guard<std::mutex> txLock(m_txMutex);

    isTxActive = false;
    for(uint32_t i=0; i< m_noTxThreads; i++)
    {
        if (m_transmitThreadRef[i].joinable())
        {
            m_transmitThreadRef[i].join();
        }
    }
    m_noTxThreads = 0;
    m_transmitThreadRef.clear();
}

void PortPCAP::SetTxPacket(const PktDef & txPktDef)
{
    std::lock_guard<std::mutex> lock(m_mutex);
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
