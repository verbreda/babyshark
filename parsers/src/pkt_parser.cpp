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

#include "pkt_parser.h"
#include <cstdio>
#include <cstdint>
#include <vector>

Status_t PktParser::Parse(uint8_t * pPkt, uint32_t pktLen)
{
    //Clear() resets every sub-parser before a new packet is decoded.
    Clear();

    if((pPkt == NULL) || (pktLen == 0))
    {
        return STATUS_ERROR;
    }
    
    this->pktLenB = pktLen;

    uint32_t copyLen = MIN(pktLen, (uint32_t)ETH_MAX_PKT_LEN_B);

    memcpy(this->lastPacket, pPkt, copyLen);

    //Parse from the owned copy so that pPayload never points at caller memory.
    if(ethHdr.Parse(this->lastPacket, copyLen,
        &this->pPayload, &this->payloadLen) == STATUS_OK)
    {
        if(this->ethHdr.ethType == ETH_TYPE_IPV4)
        {
            if(STATUS_OK == ipHdr.Parse(this->pPayload, this->payloadLen,
                &this->pPayload, &this->payloadLen))
            {
                if(this->ipHdr.protocol == IP_PROTOCOL_UDP)
                {
                    if(STATUS_OK == udpHdr.Parse(this->pPayload,
                        this->payloadLen, &this->pPayload, &this->payloadLen))
                    {
                        if((udpHdr.dstPort == 319)||(udpHdr.dstPort == 320))
                        {
                            return ptpHdr.Parse(this->pPayload,
                                this->payloadLen);
                        }
                        else
                        {
                            return STATUS_OK;
                        }
                    }
                    else
                    {
                        return STATUS_ERROR;
                    }
                }
                else if(this->ipHdr.protocol == IP_PROTOCOL_TCP)
                {
                    return tcpHdr.Parse(this->pPayload, this->payloadLen, 
                        &this->pPayload, &this->payloadLen);
                }
                else if(this->ipHdr.protocol == IP_PROTOCOL_IGMP)
                {
                    return igmpHdr.Parse(this->pPayload, this->payloadLen);
                }
                else
                {
                    return STATUS_OK;
                }
            }
            else
            {
                return STATUS_ERROR;
            }
        }
        else if(this->ethHdr.ethType == ETH_TYPE_IPV6)
        {
            if(STATUS_OK == ipv6Hdr.Parse(this->pPayload, this->payloadLen, 
                &this->pPayload, &this->payloadLen))
            {            
                if(this->ipv6Hdr.protocol == IP_PROTOCOL_UDP) 
                {
                    if(STATUS_OK == udpHdr.Parse(this->pPayload,
                        this->payloadLen, &this->pPayload, &this->payloadLen))
                    {
                        if((udpHdr.dstPort == 319)||(udpHdr.dstPort == 320))
                        {
                            return ptpHdr.Parse(this->pPayload,
                                this->payloadLen);
                        }
                        return STATUS_OK;
                    }
                    return STATUS_ERROR;
                }
                else if(this->ipv6Hdr.protocol == IP_PROTOCOL_TCP)
                {
                    return tcpHdr.Parse(this->pPayload, this->payloadLen, 
                        &this->pPayload, &this->payloadLen);
                }
                else
                {
                    return STATUS_OK;
                }
            }
            else
            {
                return STATUS_ERROR;
            }
        }
        else if(this->ethHdr.ethType == ETH_TYPE_ARP)
        {
            return arpHdr.Parse(this->pPayload, this->payloadLen);
        }
        else if(this->ethHdr.ethType == ETH_TYPE_PTP)
        {
            return ptpHdr.Parse(this->pPayload, this->payloadLen);
        }
        return STATUS_OK;
    }
    else
    {
        return STATUS_ERROR;
    }
}

void PktParser::CopyFrom(const PktParser &other)
{
    portId = other.portId;
    pktLenB = other.pktLenB;
    ethHdr = other.ethHdr;
    ipHdr = other.ipHdr;
    ipv6Hdr = other.ipv6Hdr;
    udpHdr = other.udpHdr;
    tcpHdr = other.tcpHdr;
    arpHdr = other.arpHdr;
    igmpHdr = other.igmpHdr;
    ptpHdr = other.ptpHdr;
    payloadLen = other.payloadLen;

    memcpy(lastPacket, other.lastPacket, ETH_MAX_PKT_LEN_B);

    //The copied sub-parsers still refer to the source's payload pointer.
    //Rebase it when it pointed into the source's owned packet buffer.
    uintptr_t srcStart = reinterpret_cast<uintptr_t>(other.lastPacket);
    uintptr_t srcPtr = reinterpret_cast<uintptr_t>(other.pPayload);
    if((other.pPayload != NULL) &&
        (srcPtr >= srcStart) &&
        (srcPtr < (srcStart + sizeof(other.lastPacket))))
    {
        pPayload = lastPacket + (srcPtr - srcStart);
    }
    else
    {
        pPayload = NULL;
    }
}

uint32_t PktParser::Build(uint8_t *pPktBuffer, uint8_t *pPayload,
    uint32_t packetMaxLen)
{
    if(pPktBuffer == NULL)
    {
        return 0;
    }

    uint32_t ethHdrLenBytes = 14;
    if(ethHdr.isSTagged)
    {
        ethHdrLenBytes += 4;
    }
    if(ethHdr.isCTagged)
    {
        ethHdrLenBytes += 4;
    }
    if(ethHdr.isRTagged)
    {
        ethHdrLenBytes += 6;
    }

    bool otherProtocolValid = ipv6Hdr.isValid || tcpHdr.isValid ||
        arpHdr.isValid || igmpHdr.isValid || ptpHdr.isValid;

    if((udpHdr.isValid) && (ipHdr.isValid) && ethHdr.isValid)
    {
        //Only untagged IPv4 headers can be built by IPV4Parser::Build.
        if(otherProtocolValid || (ipHdr.IHL != 5) ||
            ((payloadLen > 0) && (pPayload == NULL)))
        {
            return 0;
        }

        uint64_t udpLen64 = (uint64_t)payloadLen + 8;
        uint64_t ipLen64 = udpLen64 + IPV4_MIN_HDR_LEN_B;
        uint64_t pktLen64 = ipLen64 + ethHdrLenBytes;
        if((udpLen64 > UINT16_MAX) || (ipLen64 > UINT16_MAX) ||
            (pktLen64 > packetMaxLen))
        {
            return 0;
        }

        //One heap buffer is enough; the parsers use memmove so each header
        //can be built in place in front of the already-built inner payload.
        std::vector<uint8_t> scratch((size_t)pktLen64);
        uint32_t udpLen = udpHdr.Build(pPayload, payloadLen,
            &scratch[ethHdrLenBytes + IPV4_MIN_HDR_LEN_B],
            (uint32_t)udpLen64);
        if(udpLen == 0)
        {
            return 0;
        }
        uint32_t ipLen = ipHdr.Build(&scratch[ethHdrLenBytes],
            (uint32_t)(pktLen64 - ethHdrLenBytes),
            &scratch[ethHdrLenBytes + IPV4_MIN_HDR_LEN_B], udpLen);
        if(ipLen == 0)
        {
            return 0;
        }
        uint32_t ethPktLen = ethHdr.Build(&scratch[0],
            (uint32_t)pktLen64, &scratch[ethHdrLenBytes], ipLen);
        if(ethPktLen == 0)
        {
            return 0;
        }

        memcpy(pPktBuffer, &scratch[0], ethPktLen);
        this->pktLenB = ethPktLen;
        this->payloadLen = payloadLen;
        return ethPktLen;
    }
    else if(ethHdr.isValid && !ipHdr.isValid && !otherProtocolValid)
    {
        uint64_t pktLen64 = (uint64_t)ethHdrLenBytes + payloadLen;
        if((pktLen64 > UINT16_MAX) || (pktLen64 > packetMaxLen) ||
            ((payloadLen > 0) && (pPayload == NULL)))
        {
            return 0;
        }

        uint32_t ethPktLen = ethHdr.Build(pPktBuffer, packetMaxLen,
            pPayload, payloadLen);
        if(ethPktLen == 0)
        {
            return 0;
        }
        this->pktLenB = ethPktLen;
        this->payloadLen = payloadLen;
        return ethPktLen;
    }
    else
    {
        //Combinations without a corresponding Build implementation.
        return 0;
    }
}

std::string PktParser::ToString(void)
{
    std::string str = "";
    if(ethHdr.isValid)
    {
        str += ethHdr.ToString();
    }
    if(ipHdr.isValid)
    {
        str += ipHdr.ToString();
    }
    if(ipv6Hdr.isValid)
    {
        str += ipv6Hdr.ToString();
    }
    if(tcpHdr.isValid)
    {
        str += tcpHdr.ToString();
    }
    if(udpHdr.isValid)
    {
        str += udpHdr.ToString();
    }
    if(arpHdr.isValid)
    {
        str += arpHdr.ToString();
    }
    if(igmpHdr.isValid)
    {
        str += igmpHdr.ToString();
    }
    if(ptpHdr.isValid)
    {
        str += ptpHdr.ToString();
    }


    return str;
}



uint32_t StrNewlineCount(std::string str)
{
    std::string::difference_type n = std::count(str.begin(), str.end(), '\n');
    return (uint32_t)n;
}
