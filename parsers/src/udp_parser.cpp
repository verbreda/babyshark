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

#include "udp_parser.h"
#include "parser.h"
#include <cstdio>
#include <cstring>
#include <sstream>

Status_t UDPParser::Parse(const uint8_t *const pIPPayload, uint32_t ipPayloadLen,
    const uint8_t **pUDPPayload, uint32_t *pUDPPayloadLen)
{
    Clear();
    if(NEED(pIPPayload, ipPayloadLen, 0, 8))
    {
        srcPort = PACK_U16_ARR(pIPPayload, 0);
        dstPort = PACK_U16_ARR(pIPPayload, 2);
        length = PACK_U16_ARR(pIPPayload, 4);
        checksum = PACK_U16_ARR(pIPPayload, 6);

        if(length < 8)
        {
            return STATUS_ERROR;
        }

        if(pUDPPayload != NULL)
        {
            *pUDPPayload = &pIPPayload[8];
        }
        if(pUDPPayloadLen != NULL)
        {
            //The declared length can exceed the captured bytes for a
            //snaplen-truncated datagram or the first fragment of a larger
            //datagram. Report only the bytes that are actually present.
            *pUDPPayloadLen = MIN((uint32_t)length - 8, ipPayloadLen - 8);
        }
        isValid = true;
        return STATUS_OK;
    }
    else
    {
        return STATUS_ERROR;
    }
}

uint32_t UDPParser::Build(const uint8_t *const pUDPPayload,
    uint32_t udpPayloadLen, uint8_t *pIPPayload, uint32_t packetMaxLen)
{
    //UDP length is a 16-bit field and includes this 8-byte header.
    uint64_t newLength = (uint64_t)udpPayloadLen + 8;
    if((pIPPayload == NULL) ||
        ((udpPayloadLen > 0) && (pUDPPayload == NULL)) ||
        (newLength > UINT16_MAX) || (newLength > packetMaxLen))
    {
        return 0;
    }

    length = (uint16_t)newLength;

    pIPPayload[0] = UNPACK_U16(srcPort, 0);
    pIPPayload[1] = UNPACK_U16(srcPort, 1);
    pIPPayload[2] = UNPACK_U16(dstPort, 0);
    pIPPayload[3] = UNPACK_U16(dstPort, 1);
    pIPPayload[4] = UNPACK_U16(length, 0);
    pIPPayload[5] = UNPACK_U16(length, 1);
    pIPPayload[6] = 0;
    pIPPayload[7] = 0;
    if(udpPayloadLen > 0)
    {
        memmove(&pIPPayload[8], pUDPPayload, udpPayloadLen);
    }
    return length;
}

std::string UDPPortToStr(uint16_t portNo)
{
    std::string str = "";
    
    switch(portNo)
    {
        case 20:
        case 21:
        str = "FTP";
        break;
        case 22:
        str = "SSH";
        break;
        case 23:
        case 992:
        str = "TELNET";
        break;
        case 25:
        case 465:
        case 587:
        str = "SMTP";
        break;
        case 53:
        case 853:
        str = "DNS";
        break;
        case 69:
        str = "TFTP";
        break;
        case 80:
        str = "HTTP";
        break;
        case 115:
        str = "SFTP";
        break;
        case 123:
        str = "NTP";
        break;
        case 137:
        str = "NETBIOS";
        break;
        case 143:
        case 220:
        case 993:
        str = "IMAP";
        break;
        case 161:
        case 162:
        str = "SNMP";
        break;
        case 319:
        case 320:
        str = "PTP";
        break;
        case 389:
        str = "LDAP";
        break;
        case 443:
        str = "HTTPS";
        break;
        case 530:
        str = "RPC";
        break;
        case 546:
        case 547:
        case 847:
        str = "DHCP";
        break;
        case 554:
        str = "RTSP";
        break;
        case 830:
        case 831:
        case 832:
        case 833:
        str = "NETCONF";
        break;
        case 1534:
        str = "Eclipse";
        break;
        case 1900:
        str = "SSDP";
        break;
        case 5353:
        str = "mDNS";
        break;

        default:
        str = std::to_string(portNo);
        break;
    };

    return str;
}


std::string UDPParser::ToString(void)
{
    std::stringstream ss;

    ss << "UDP Header:" << std::endl;
    ss << "\tSrc port: " << std::dec << srcPort << std::endl;
    ss << "\tDst port: " << std::dec << dstPort << std::endl;
    ss << "\tLength:   " << std::dec << length << std::endl;
    ss << "\tChecksum: 0x" << std::hex << checksum << std::endl;

    return ss.str();
}