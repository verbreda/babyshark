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

#include "ipv4_parser.h"
#include "parser.h"
#include <string.h>
#include "checksum16.h"
#include <cstdio>
#include <sstream>

#define IPV4_HDR_CHECKSUM_OFFSET 10

Status_t IPV4Parser::Parse(const uint8_t *const pIPPayload, uint32_t ipPayloadLen,
    const uint8_t **pPayload, uint32_t *pPayloadLen)
{
    Clear();
    if(NEED(pIPPayload, ipPayloadLen, 0, IPV4_MIN_HDR_LEN_B))
    {
        version = pIPPayload[0]>>4;
        if(version == 4)
        {
            IHL = pIPPayload[0] & 0x0F;
            if((IHL < 5) || ((uint32_t)IHL*4 > ipPayloadLen))
            {
                return STATUS_ERROR;
            }

            DSCP = pIPPayload[1] >> 2;
            ECN = pIPPayload[1] & 0x03;
            totalLength = PACK_U16(pIPPayload[2], pIPPayload[3]);
            
            identification = PACK_U16(pIPPayload[4], pIPPayload[5]);

            flags = pIPPayload[6] >> 5;
            fragmentOffset = 
                (((uint16_t)pIPPayload[6]&0x1F)<<8) |
                (uint16_t)pIPPayload[7];
            timeToLive = pIPPayload[8];
            protocol = pIPPayload[9];
            headerChecksum = PACK_U16(pIPPayload[10], pIPPayload[11]);

            srcAddress.FromByteArray(&pIPPayload[12]);
            dstAddress.FromByteArray(&pIPPayload[16]);

            uint32_t hdrLenBytes = (uint32_t)IHL * 4;
            uint32_t capturedPayloadLen = ipPayloadLen - hdrLenBytes;
            uint32_t payloadLen = capturedPayloadLen;

            if(totalLength != 0)
            {
                if(totalLength < hdrLenBytes)
                {
                    return STATUS_ERROR;
                }
                payloadLen = MIN((uint32_t)totalLength - hdrLenBytes,
                    capturedPayloadLen);
            }

            if(pPayload != NULL)
            {
                *pPayload = &pIPPayload[hdrLenBytes];
            }
            if(pPayloadLen != NULL)
            {
                *pPayloadLen = payloadLen;
            }
            isValid = true;
            return STATUS_OK;
        }
    }
    return STATUS_ERROR;
}


uint32_t IPV4Parser::Build(uint8_t * const pPacket, uint32_t packetMaxLen, 
    uint8_t * const pPayload, uint32_t payloadLenBytes)
{
    uint32_t pktLen = 0;

    if((pPacket == NULL) ||
        ((payloadLenBytes > 0) && (pPayload == NULL)) ||
        (IHL != 5))
    {
        return 0;
    }

    //No options are built, so the header is always 20 bytes.
    uint64_t newTotalLength = (uint64_t)IPV4_MIN_HDR_LEN_B + payloadLenBytes;
    if((newTotalLength > UINT16_MAX) || (newTotalLength > packetMaxLen))
    {
        return 0;
    }

    totalLength = (uint16_t)newTotalLength;

    pPacket[pktLen++] = (version << 4) | (IHL & 0x0F);
    pPacket[pktLen++] = (DSCP << 2) | (ECN & 0x03);
    pPacket[pktLen++] = UNPACK_U16(totalLength, 0);
    pPacket[pktLen++] = UNPACK_U16(totalLength, 1);
    pPacket[pktLen++] = UNPACK_U16(identification, 0);
    pPacket[pktLen++] = UNPACK_U16(identification, 1);
    uint32_t tmp = (((uint16_t)flags)<<13) | fragmentOffset;
    pPacket[pktLen++] = UNPACK_U16(tmp, 0);
    pPacket[pktLen++] = UNPACK_U16(tmp, 1);
    pPacket[pktLen++] = timeToLive;
    pPacket[pktLen++] = protocol;
    pPacket[pktLen++] = 0;
    pPacket[pktLen++] = 0;

    srcAddress.ToByteArray(&pPacket[pktLen]);
    pktLen += 4;

    dstAddress.ToByteArray(&pPacket[pktLen]);
    pktLen += 4;

    //No options currently supported
    if(payloadLenBytes > 0)
    {
        memmove(&pPacket[pktLen], pPayload, payloadLenBytes);
    }
    pktLen += payloadLenBytes;

    uint16_t ipChecksum = checksum16(0, pPacket, IPV4_MIN_HDR_LEN_B);
    pPacket[IPV4_HDR_CHECKSUM_OFFSET] = UNPACK_U16(ipChecksum, 0);
    pPacket[IPV4_HDR_CHECKSUM_OFFSET+1] = UNPACK_U16(ipChecksum, 1);
    
    return pktLen;
}


std::string IPProtoToStr(uint8_t proto)
{
    std::string str;
    switch(proto)
    {
        case 0x1:
        str = "ICMP";
        break;
        case 0x2:
        str = "IGMP";
        break;
        case 0x6:
        str = "TCP";
        break;
        case 0x11:
        str = "UDP";
        break;

        default:
        str = std::to_string(proto);
        break;
    };

    return str;
}

std::string IPV4Parser::ToString(void)
{
    std::stringstream ss;

    ss << "IPv4 Header:" << std::endl;
    ss << "\tVer: " << std::dec << unsigned(version) << 
        " IHL: " << std::dec << unsigned(IHL) << 
        " DSCP: " << std::dec << unsigned(DSCP) << 
        " ECN: " << std::dec << unsigned(ECN) << std::endl;
    ss << "\tTotal length:   " << std::dec << totalLength << std::endl;
    ss << "\tIdentification: " << std::dec << identification << std::endl;

    std::string flagStr;
    if((flags & IPV4_FLAG_RESERVED) != 0)
    {
        flagStr += "reserved ";
    }
    if((flags & IPV4_FLAG_DONT_FRAGMENT) != 0)
    {
        flagStr += "DF ";
    }
    if((flags & IPV4_FLAG_MORE_FRAGMENTS) != 0)
    {
        flagStr += "MF";
    }
    if(flagStr.empty())
    {
        flagStr = "none";
    }

    ss << "\tFlags:          0x" << std::hex << unsigned(flags) << std::dec
        << " (" << flagStr << ")" << std::endl;
    ss << "\tFrag offset:    " << std::dec << fragmentOffset << " ("
        << FragmentOffsetBytes() << " B)" << std::endl;
    if(IsFragmented())
    {
        ss << "\tFragment:       "
            << ((fragmentOffset == 0) ? "first" : "later")
            << ", ID=0x" << std::hex << identification << std::dec
            << ", offset=" << FragmentOffsetBytes() << " B"
            << ", MF=" << (MoreFragments() ? 1 : 0) << std::endl;
    }
    ss << "\tTTL:            " << std::dec << unsigned(timeToLive) << std::endl;
    ss << "\tProtocol:       " << std::dec << unsigned(protocol) << std::endl;
    ss << "\tHdr checksum:   0x" << std::hex << headerChecksum << std::endl;
    ss << "\tSrc IP:         " << srcAddress.ToString() << std::endl;
    ss << "\tDst IP:         " << dstAddress.ToString() << std::endl;
    ss << "\t(options not yet supported)" << std::endl;
        
    return ss.str();
}