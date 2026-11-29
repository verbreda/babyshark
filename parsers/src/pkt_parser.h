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
#include <algorithm>

struct PktParser
{
    uint32_t portId;
    uint32_t pktLenB;
    EthParser ethHdr;
    IPV4Parser ipHdr;
    IPV6Parser ipv6Hdr;
    UDPParser udpHdr;
    TCPParser tcpHdr;
    ARPParser arpHdr;
    IGMPParser igmpHdr;
    PTPParser ptpHdr;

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

            if(ipHdr.isValid)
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
            else if(ipv6Hdr.isValid)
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
            else if(arpHdr.isValid)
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

    void PktLenToPayloadLen(void)
    {
        uint32_t overhead = GetPktOverhead();
        payloadLen = (overhead >= pktLenB) ? 0 : (pktLenB - overhead);
    }

    void PayloadLenToPktLen(void)
    {
        pktLenB = payloadLen + GetPktOverhead();
    }

    void Clear(void)
    {
        memset(lastPacket, 0, ETH_MAX_PKT_LEN_B);
        ethHdr.Clear();
        ipHdr.Clear();
        ipv6Hdr.Clear();
        udpHdr.Clear();
        tcpHdr.Clear();
        arpHdr.Clear();
        igmpHdr.Clear();
        ptpHdr.Clear();
        portId = 0;
        payloadLen = 0;
        pktLenB = 0;
        pPayload = NULL;
    }


    Status_t Parse(uint8_t * pPkt, uint32_t pktLen);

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

        return true;
    }

    std::string ToString(void);
};


uint32_t StrNewlineCount(std::string str);


#endif