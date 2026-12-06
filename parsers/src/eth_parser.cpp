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

#include "eth_parser.h"
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <sstream>

Status_t EthParser::Parse(const uint8_t * const pRawPacket,
    uint32_t packetLenBytes, const uint8_t **pPayload, uint32_t *pPayloadLen)
{
    Clear();

    if((pRawPacket != NULL)&&(packetLenBytes>=ETH_MIN_HDR_LEN_B))
    {
        dstMac.FromByteArray(&pRawPacket[ETH_HDR_OFF_DST]);
        srcMac.FromByteArray(&pRawPacket[ETH_HDR_OFF_SRC]);

        uint32_t offset = ETH_HDR_OFF_UNTAGGED_ETHTYPE;

        while(NEED(pRawPacket, packetLenBytes, offset, 2))
        {
            ethType = PACK_U16_ARR(pRawPacket, offset);
            offset += 2;

            if((ethType == ETH_TYPE_STAG) || (ethType == ETH_TYPE_VLAN_DBL))
            {
                if(!NEED(pRawPacket, packetLenBytes, offset, 2))
                {
                    return STATUS_ERROR;
                }
                isSTagged = true;
                spcp = pRawPacket[offset]>>5;
                sdei = (pRawPacket[offset]>>4)&0x1;
                svid =
                    ((uint16_t)(pRawPacket[offset]&0xF)<<8) |
                    (uint16_t)(pRawPacket[offset+1]);
                offset += 2;
            }
            else if(ethType == ETH_TYPE_VLAN)
            {
                if(!NEED(pRawPacket, packetLenBytes, offset, 2))
                {
                    return STATUS_ERROR;
                }
                isCTagged = true;
                pcp = pRawPacket[offset]>>5;
                dei = (pRawPacket[offset]>>4)&0x1;
                vid =
                    ((uint16_t)(pRawPacket[offset]&0xF)<<8) |
                    (uint16_t)(pRawPacket[offset+1]);
                offset += 2;
            }
            else if(ethType == ETH_TYPE_RTAG)
            {
                if(!NEED(pRawPacket, packetLenBytes, offset, 4))
                {
                    return STATUS_ERROR;
                }
                isRTagged = true;
                //Skip the reserved field
                offset += 2;
                seqNo = PACK_U16_ARR(pRawPacket, offset);
                offset += 2;
            }
            else
            {
                if(pPayload != NULL)
                {
                    *pPayload = &pRawPacket[offset];
                }
                if(pPayloadLen != NULL)
                {
                    *pPayloadLen = packetLenBytes-offset;
                }
                isValid = true;
                return STATUS_OK;
            }
        }
    }

    return STATUS_ERROR;
}


uint32_t EthParser::Build(
    uint8_t *pPacket, uint32_t packetMaxLen, uint8_t *pPayload, uint32_t payloadLenBytes)
{
    uint32_t pktLen = 0;

    uint32_t headerLenBytes = 12 + 2; //MAC addresses and untagged EtherType
    if(isSTagged)
    {
        headerLenBytes += ETH_VLAN_TAG_LEN_B;
    }
    if(isCTagged)
    {
        headerLenBytes += ETH_VLAN_TAG_LEN_B;
    }
    if(isRTagged)
    {
        headerLenBytes += 6; //RTAG, reserved field and sequence number
    }

    uint64_t totalLen = (uint64_t)headerLenBytes + payloadLenBytes;
    if((pPacket == NULL) ||
        ((payloadLenBytes > 0) && (pPayload == NULL)) ||
        (totalLen > UINT16_MAX) || (totalLen > packetMaxLen))
    {
        return 0;
    }

    dstMac.ToByteArray(&pPacket[pktLen]);
    pktLen += ETH_ADDR_LEN_B;
    srcMac.ToByteArray(&pPacket[pktLen]);
    pktLen += ETH_ADDR_LEN_B;

    if(isSTagged)
    {
        uint32_t vlanTag = ETH_PACK_VLAN_TAG(spcp, sdei,
            svid);
        UNPACK_U32_ARR(pPacket, pktLen, vlanTag);
        pktLen += 4;
    }

    if(isCTagged)
    {
        uint32_t vlanTag = ETH_PACK_VLAN_TAG(pcp, dei,
            vid);
        UNPACK_U32_ARR(pPacket, pktLen, vlanTag);
        pktLen += 4;
    }

    if(isRTagged)
    {
        UNPACK_U16_ARR(pPacket, pktLen, ETH_TYPE_RTAG);
        pktLen += 2;
        //Reserved field
        pPacket[pktLen++] = 0;
        pPacket[pktLen++] = 0;

        UNPACK_U16_ARR(pPacket, pktLen, seqNo);
        pktLen += 2;
    }

    UNPACK_U16_ARR(pPacket, pktLen, ethType);
    pktLen += 2;

    if(payloadLenBytes > 0)
    {
        memmove(&pPacket[pktLen], pPayload, payloadLenBytes);
    }
    pktLen += payloadLenBytes;

    return pktLen;
}

std::string EthTypeToStr(uint16_t ethType)
{
    std::stringstream ss;
    switch(ethType)
    {
        case ETH_TYPE_ARP:
        ss << "ARP";
        break;
        case ETH_TYPE_IPV4:
        ss << "IPv4";
        break;
        case ETH_TYPE_VLAN:
        ss << "VLAN";
        break;
        case ETH_TYPE_IPV6:
        ss << "IPv6";
        break;
        case ETH_TYPE_PTP:
        ss << "PTP";
        break;
        case ETH_TYPE_LLDP:
        ss << "LLDP";
        break;
        case ETH_TYPE_MACSEC:
        ss << "MACSec";
        break;
        case ETH_TYPE_EAPOL:
        ss << "EAPoL";
        break;

        default:
        if(ethType <= ETH_MAX_LENGTH_FIELD_B)
        {
            ss << "EII";
        }
        else
        {
            ss << "0x" << std::hex << ethType;
        }
        break;
    };

    return ss.str();
}


std::string EthParser::ToString(void)
{
    std::stringstream ss;

    ss << "Ether Frame Header:" << std::endl;
    ss << "\tDst MAC: " << dstMac.ToString() << std::endl;
    ss << "\tSrc MAC: " << srcMac.ToString() << std::endl;
    ss << "\tEthType: 0x" << std::hex << ethType << std::endl;

    if(isRTagged)
    {
        ss << "\tR-tag seq no: " << std::dec << seqNo << std::endl;
    }
    if(isSTagged)
    {
        ss << "\tS-tag VID: " << std::dec << svid << " PCP: " << (uint32_t)spcp << " DEI: " << sdei << std::endl;
    }
    if(isCTagged)
    {
        ss << "\tC-tag VID: " << std::dec << vid << " PCP: " << (uint32_t)pcp << " DEI: " << dei << std::endl;
    }


    return ss.str();
}

std::string EthParser::GetTypeStr(void)
{
    // LLDP shares the 01:80:C2:00:00:0E multicast MAC with PTPv2, so the
    // EtherType must be checked before the destination MAC.
    if(ethType == ETH_TYPE_LLDP)
    {
        return "LLDP";
    }
    if((dstMac == MACAddress("01:80:c2:00:00:00")) ||
    (dstMac == MACAddress("01:80:c2:00:00:08")))
    {
        return "STP";
    }
    else if(dstMac == MACAddress("01:80:c2:00:00:01"))
    {
        return "802.3x";
    }
    else if(dstMac == MACAddress("01:80:c2:00:00:02"))
    {
        return "802.3ah";
    }
    else if((dstMac == MACAddress("01:1B:19:00:00:00"))||
    (dstMac == MACAddress("01:80:C2:00:00:0E")))
    {
        return "PTPv2";
    }
    else
    {
        return EthTypeToStr(ethType);
    }
}

