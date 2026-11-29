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

#include "tcp_parser.h"
#include "parser.h"
#include <stdio.h>
#include <string.h>
#include <sstream>
#include "checksum16.h"

#define TCP_HDR_CHECKSUM_OFFSET 16


TCPParser::TCPParser()
{
    Clear();
}

void TCPParser::Clear(void)
{
    dataOffset = 0;
    NS = false;
    checksum = 0;
    memset(options, 0, sizeof(TCPHdrOption_t) * TCP_MAX_OPTION_COUNT);
    srcPort = 0;
    dstPort = 0;
    isValid = false;
    urgentPtr = 0;
    optionCount = 0;
    seg.seq = 0;
    seg.ack = 0;
    seg.len = 0;
    seg.wnd = 0;
    seg.ctl = 0;
}


bool TCPParser::IsEqual(const TCPParser &pOther)
{
    if( (isValid == pOther.isValid) &&
        ((srcPort >= 49152) || (pOther.srcPort >= 49152) || (srcPort == pOther.srcPort)) &&
        ((dstPort >= 49152) ||(pOther.dstPort >= 49152) || (dstPort == pOther.dstPort)) )
    {
        return true;
    }
    else
    {
        return false;
    }
}

Status_t TCPParser::Parse(const uint8_t * const pIPPayload, uint32_t ipPayloadLenBytes, 
    const uint8_t **pSegPayload, uint32_t *pSegPayloadLen)
{
    Clear();

    if(NEED(pIPPayload, ipPayloadLenBytes, 0, TCP_HDR_MIN_LEN_B))
    {
        srcPort = PACK_U16(pIPPayload[0], pIPPayload[1]);
        dstPort = PACK_U16(pIPPayload[2], pIPPayload[3]);
        seg.seq = PACK_U32(pIPPayload[4], pIPPayload[5], pIPPayload[6], pIPPayload[7]);
        seg.ack = PACK_U32(pIPPayload[8], pIPPayload[9], pIPPayload[10], pIPPayload[11]);
        dataOffset = pIPPayload[12]>>4;
        NS = UNPACK_U8(pIPPayload[12], 0);
        seg.ctl = pIPPayload[13];
        
        seg.wnd = PACK_U16(pIPPayload[14], pIPPayload[15]);
        checksum = PACK_U16(pIPPayload[16], pIPPayload[17]);
        urgentPtr = PACK_U16(pIPPayload[18], pIPPayload[19]);

        if((dataOffset < 5) ||
            ((uint32_t)dataOffset * 4 > ipPayloadLenBytes))
        {
            return STATUS_ERROR;
        }

        uint32_t hdrLenBytes = (uint32_t)dataOffset * 4;
        seg.len = ipPayloadLenBytes - hdrLenBytes;

        if(pSegPayload != NULL)
        {
            *pSegPayload = &pIPPayload[hdrLenBytes];
        }
        if(pSegPayloadLen != NULL)
        {
            *pSegPayloadLen = seg.len;
        }

        const uint8_t *pOption = &pIPPayload[TCP_HDR_MIN_LEN_B];
        const uint8_t *pOptionLast = &pIPPayload[hdrLenBytes];

        while(pOption < pOptionLast)
        {
            uint8_t kind = *pOption++;

            if(kind == TCP_HDR_OPTION_KIND_END_LIST)
            {
                break;
            }
            if(kind == TCP_HDR_OPTION_KIND_NOP)
            {
                //single-byte option
                continue;
            }

            //Every other option needs at least a kind and a length byte.
            if((uint32_t)(pOptionLast - pOption) < 1)
            {
                break;
            }

            uint8_t optLen = *pOption++;
            if((optLen < 2) ||
                ((uint32_t)(optLen - 2) >
                    (uint32_t)(pOptionLast - pOption)))
            {
                return STATUS_ERROR;
            }

            if(optionCount >= TCP_MAX_OPTION_COUNT)
            {
                //No room to record more options; the header is still valid.
                break;
            }

            uint32_t dataLen = MIN((uint32_t)optLen - 2,
                (uint32_t)sizeof(options[0].data));
            TCPHdrOption_t *pDest = &options[optionCount++];
            pDest->kind = kind;
            pDest->length = (uint8_t)dataLen;
            memset(pDest->data, 0, sizeof(pDest->data));
            if(dataLen > 0)
            {
                memcpy(pDest->data, pOption, dataLen);
            }
            pOption += optLen - 2;
        }

        isValid = true;

        return STATUS_OK;
    }

    return STATUS_ERROR;
}



void TCPPortToStr(uint16_t portNo, char * portName)
{
    switch(portNo)
    {
        case 20:
        case 21:
        strcpy(portName, "FTP");
        break;
        case 22:
        strcpy(portName, "SSH");
        break;
        case 23:
        case 992:
        strcpy(portName, "TELNET");
        break;
        case 25:
        case 587:
        strcpy(portName, "SMTP");
        break;
        case 53:
        case 853:
        strcpy(portName, "DNS");
        break;
        case 69:
        strcpy(portName, "TFTP");
        break;
        case 80:
        strcpy(portName, "HTTP");
        break;
        case 115:
        strcpy(portName, "SFTP");
        break;
        case 123:
        strcpy(portName, "NTP");
        break;
        case 137:
        strcpy(portName, "NETBIOS");
        break;
        case 143:
        case 220:
        case 993:
        strcpy(portName, "IMAP");
        break;
        case 161:
        case 162:
        strcpy(portName, "SNMP");
        break;
        case 389:
        strcpy(portName, "LDAP");
        break;
        case 443:
        strcpy(portName, "HTTPS");
        break;
        case 530:
        strcpy(portName, "RPC");
        break;
        case 546:
        case 547:
        case 847:
        strcpy(portName, "DHCP");
        break;
        case 554:
        strcpy(portName, "RTSP");
        break;
        case 830:
        case 831:
        case 832:
        case 833:
        strcpy(portName, "NETCONF");
        break;
        case 1900:
        strcpy(portName, "SSDP");
        break;
        case 5353:
        strcpy(portName, "mDNS");
        break;
        case 8009:
        strcpy(portName, "AJP13");
        break;

        default:
        sprintf(portName, "%u", portNo);
        break;
    };
}

std::string TCPParser::ToString(void)
{
    std::stringstream ss;
    
    ss << "TCP Header:" << std::endl;
    ss << "\tSrc port: " << std::dec << srcPort << std::endl;
    ss << "\tDst port: " << std::dec << dstPort << std::endl;
    ss << "\tSeq no.:  " << std::dec << seg.seq << std::endl;
    ss << "\tAck no.:  " << std::dec << seg.ack << std::endl;
    ss << "\tData off: " << std::dec << unsigned(dataOffset) << std::endl;
    ss << "\tFlags:    0x" << std::hex << unsigned(seg.ctl) << std::endl;
    ss << "\tWin sz:   " << std::dec << seg.wnd << std::endl;
    ss << "\tChecksum: 0x" << std::hex << checksum << std::endl;
    ss << "\tUrg ptr:  " << std::dec << urgentPtr << std::endl;

    for(uint32_t o = 0; o < optionCount; o++)
    {
        ss << "\tOption kind: " << std::dec << unsigned(options[o].kind) << std::endl;
        ss << "\tOption length: " << std::dec << unsigned(options[o].length) << std::endl;
        ss << "\tOption data: ";
        for(uint32_t ol = 0; ol < options[o].length; ol++)
        {
            ss << "0x" << std::hex << unsigned(options[o].data[ol]) << " ";
        }
        ss << std::endl;
    }

    return ss.str();
}