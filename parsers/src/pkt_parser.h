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


#ifndef PKT_PARSER_H
#define PKT_PARSER_H

#include "common.h"
#include <string>
#include "eth_parser.h"
#include "ipv4_parser.h"
#include "ipv6_parser.h"
#include "udp_parser.h"
#include "tcp_parser.h"
#include "arp_parser.h"
#include "igmp_parser.h"
#include "ptp_parser.h"
#include "icmp_parser.h"
#include "icmpv6_parser.h"
#include "lldp_parser.h"
#include <algorithm>

typedef enum FrameType_e
{
    FRAME_TYPE_RAW_ETHERNET = 0,
    FRAME_TYPE_RAW_IPV4,
    FRAME_TYPE_UDP_IPV4,
    FRAME_TYPE_COUNT
} FrameType_t;

struct PktParser
{
    uint32_t portId;
    uint32_t pktLenB;
    EthParser ethHdr;
    // When true, the EtherType field carries the 802.3 payload length and no
    // IP/UDP (or other upper-layer) headers are built.
    bool isEthernetLength;
    // When true, a sequential payload follows the IPv4 header directly; the
    // protocol number is user-defined and is not UDP or TCP.
    bool isIPv4RawPayload;
    IPV4Parser ipHdr;
    IPV6Parser ipv6Hdr;
    UDPParser udpHdr;
    TCPParser tcpHdr;
    ARPParser arpHdr;
    IGMPParser igmpHdr;
    PTPParser ptpHdr;
    ICMPParser icmpHdr;
    ICMPv6Parser icmpv6Hdr;
    LLDPParser lldpHdr;

    uint8_t lastPacket[ETH_MAX_PKT_LEN_B];
    const uint8_t * pPayload;
    uint32_t payloadLen;

    PktParser()
    {
        Clear();
    }

    //Rebase the payload pointer into this object's own copy of the packet.
    PktParser(const PktParser &other)
    {
        CopyFrom(other);
    }

    PktParser &operator=(const PktParser &other)
    {
        if(this != &other)
        {
            CopyFrom(other);
        }
        return *this;
    }

    uint32_t GetPktMaxLen(void)
    {
        uint32_t maxLength = 1514; //untagged max len
        
        if(ethHdr.isValid)
        {
            if(ethHdr.isSTagged)
            {
                maxLength += 4;
            }
            if(ethHdr.isCTagged)
            {
                maxLength += 4;
            }
            if(ethHdr.isRTagged)
            {
                maxLength += 6;
            }
        }
        
        return maxLength;
    }

    uint32_t GetPktMinLen(void)
    {
        return 60;
    }

    uint32_t GetPktOverhead(void)
    {
        uint32_t overheadB = 0;
        if(ethHdr.isValid)
        {
            overheadB += 14;
            if(ethHdr.isSTagged)
            {
                overheadB += 4;
            }
            if(ethHdr.isCTagged)
            {
                overheadB += 4;
            }
            if(ethHdr.isRTagged)
            {
                overheadB += 6;
            }

            if(!isEthernetLength && ipHdr.isValid)
            {
                uint32_t ipHdrLen = (uint32_t)ipHdr.IHL * 4;
                if((ipHdr.IHL < 5) || (ipHdrLen > ETH_MAX_PKT_LEN_B))
                {
                    ipHdrLen = IPV4_MIN_HDR_LEN_B;
                }
                overheadB += ipHdrLen;

                if(udpHdr.isValid)
                {
                    overheadB += 8;
                }
                else if(tcpHdr.isValid)
                {
                    uint32_t tcpHdrLen = (uint32_t)tcpHdr.dataOffset * 4;
                    if((tcpHdr.dataOffset < 5) ||
                        (tcpHdrLen > ETH_MAX_PKT_LEN_B))
                    {
                        tcpHdrLen = TCP_HDR_MIN_LEN_B;
                    }
                    overheadB += tcpHdrLen;
                }
            }
            else if(!isEthernetLength && ipv6Hdr.isValid)
            {
                overheadB += IPV6_HDR_LEN_B;

                if(udpHdr.isValid)
                {
                    overheadB += 8;
                }
                else if(tcpHdr.isValid)
                {
                    uint32_t tcpHdrLen = (uint32_t)tcpHdr.dataOffset * 4;
                    if((tcpHdr.dataOffset < 5) ||
                        (tcpHdrLen > ETH_MAX_PKT_LEN_B))
                    {
                        tcpHdrLen = TCP_HDR_MIN_LEN_B;
                    }
                    overheadB += tcpHdrLen;
                }
            }
            else if(!isEthernetLength && arpHdr.isValid)
            {
                overheadB += 28;
            }
        }
        return overheadB;
    }

    uint32_t GetPayloadMaxLen(void)
    {
        uint32_t maxLen = GetPktMaxLen();
        uint32_t overhead = GetPktOverhead();
        return (overhead >= maxLen) ? 0 : (maxLen - overhead);
    }

    uint32_t GetPayloadMinLen(void)
    {
        uint32_t minLen = GetPktMinLen();
        uint32_t overhead = GetPktOverhead();
        return (overhead >= minLen) ? 0 : (minLen - overhead);
    }

    bool IsEthernetLengthMode(void) const
    {
        return ethHdr.isValid && isEthernetLength;
    }

    // Keep the on-wire length field equal to the configured payload length.
    void SyncEthernetLength(void)
    {
        if(isEthernetLength)
        {
            ethHdr.ethType =
                (uint16_t)MIN(payloadLen, (uint32_t)ETH_MAX_LENGTH_FIELD_B);
        }
    }

    void SetEthernetLengthMode(bool enabled);

    bool IsIPv4RawPayloadMode(void) const
    {
        return ethHdr.isValid && ipHdr.isValid && isIPv4RawPayload;
    }

    bool IsIPv4Fragment(void) const
    {
        return ipHdr.isValid && ipHdr.IsFragmented();
    }

    bool IsIPv6Fragment(void) const
    {
        return ipv6Hdr.isValid && ipv6Hdr.IsFragment();
    }

    // True when this frame is one piece of a fragmented datagram. Such
    // frames are logged but must not be matched into StreamList entries.
    bool IsFragment(void) const
    {
        return IsIPv4Fragment() || IsIPv6Fragment();
    }

    void SetIPv4RawPayloadMode(bool enabled);

    FrameType_t GetFrameType(void) const
    {
        if(isEthernetLength)
        {
            return FRAME_TYPE_RAW_ETHERNET;
        }
        if(isIPv4RawPayload)
        {
            return FRAME_TYPE_RAW_IPV4;
        }
        return FRAME_TYPE_UDP_IPV4;
    }

    void SetFrameType(FrameType_t type);

    void PktLenToPayloadLen(void)
    {
        uint32_t overhead = GetPktOverhead();
        payloadLen = (overhead >= pktLenB) ? 0 : (pktLenB - overhead);
        SyncEthernetLength();
    }

    void PayloadLenToPktLen(void)
    {
        pktLenB = payloadLen + GetPktOverhead();
        SyncEthernetLength();
    }

    void Clear(void)
    {
        memset(lastPacket, 0, ETH_MAX_PKT_LEN_B);
        ethHdr.Clear();
        isEthernetLength = false;
        isIPv4RawPayload = false;
        ipHdr.Clear();
        ipv6Hdr.Clear();
        udpHdr.Clear();
        tcpHdr.Clear();
        arpHdr.Clear();
        igmpHdr.Clear();
        ptpHdr.Clear();
        icmpHdr.Clear();
        icmpv6Hdr.Clear();
        lldpHdr.Clear();
        portId = 0;
        payloadLen = 0;
        pktLenB = 0;
        pPayload = NULL;
    }


    Status_t Parse(const uint8_t * pPkt, uint32_t pktLen);

    uint32_t Build(uint8_t *pPktBuffer, uint8_t *pPayload,
        uint32_t packetMaxLen = ETH_MAX_PKT_LEN_B);

    private:
    void CopyFrom(const PktParser &other);

    public:


    bool IsEqual(const PktParser &other)
    {
        if(portId != other.portId)
        {
            return false;
        }

        if(ethHdr.isValid)
        {
            if(!ethHdr.IsEqual(other.ethHdr))
            {
                return false;
            }
        }
        else if(other.ethHdr.isValid)
        {
            return false;
        }

        if(ipHdr.isValid)
        {
            if(!ipHdr.IsEqual(other.ipHdr))
            {
                return false;
            }
        }
        else if(other.ipHdr.isValid)
        {
            return false;
        }

        if(ipv6Hdr.isValid)
        {
            if(!ipv6Hdr.IsEqual(other.ipv6Hdr))
            {
                return false;
            }
        }
        else if(other.ipv6Hdr.isValid)
        {
            return false;
        }

        if(udpHdr.isValid)
        {
            if(!udpHdr.IsEqual(other.udpHdr))
            {
                return false;
            }
        }
        else if(other.udpHdr.isValid)
        {
            return false;
        }

        if(tcpHdr.isValid)
        {
            if(!tcpHdr.IsEqual(other.tcpHdr))
            {
                return false;
            }
        }
        else if(other.tcpHdr.isValid)
        {
            return false;
        }

        if(igmpHdr.isValid)
        {
            if(!igmpHdr.IsEqual(other.igmpHdr))
            {
                return false;
            }
        }
        else if(other.igmpHdr.isValid)
        {
            return false;
        }

        if(arpHdr.isValid)
        {
            if(!arpHdr.IsEqual(other.arpHdr))
            {
                return false;
            }
        }
        else if(other.arpHdr.isValid)
        {
            return false;
        }

        if(ptpHdr.isValid)
        {
            if(!ptpHdr.IsEqual(other.ptpHdr))
            {
                return false;
            }
        }
        else if(other.ptpHdr.isValid)
        {
            return false;
        }

        if(icmpHdr.isValid)
        {
            if(!icmpHdr.IsEqual(other.icmpHdr))
            {
                return false;
            }
        }
        else if(other.icmpHdr.isValid)
        {
            return false;
        }

        if(icmpv6Hdr.isValid)
        {
            if(!icmpv6Hdr.IsEqual(other.icmpv6Hdr))
            {
                return false;
            }
        }
        else if(other.icmpv6Hdr.isValid)
        {
            return false;
        }

        if(lldpHdr.isValid)
        {
            if(!lldpHdr.IsEqual(other.lldpHdr))
            {
                return false;
            }
        }
        else if(other.lldpHdr.isValid)
        {
            return false;
        }

        return true;
    }

    std::string ToString(void);
};


uint32_t StrNewlineCount(std::string str);


#endif
