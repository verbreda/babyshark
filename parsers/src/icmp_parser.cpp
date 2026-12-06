/*
The MIT License (MIT)

Copyright (c) 2024 David Verbree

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

#include "icmp_parser.h"
#include "parser.h"
#include "ipv4_parser.h"
#include "checksum16.h"
#include <sstream>

#define ICMP_OFF_TYPE 0
#define ICMP_OFF_CODE 1
#define ICMP_OFF_CHECKSUM 2
#define ICMP_OFF_REST 4
//Error messages: 4 type-specific bytes follow the 8-byte header before the
//original datagram is embedded.
#define ICMP_EMBEDDED_OFF (ICMP_OFF_REST + 4)

Status_t ICMPParser::Parse(
    const uint8_t *const pICMPPayload, uint32_t icmpPayloadLen)
{
    Clear();

    if(!NEED(pICMPPayload, icmpPayloadLen, 0, ICMP_HDR_MIN_LEN_B))
    {
        return STATUS_ERROR;
    }

    type = pICMPPayload[ICMP_OFF_TYPE];
    code = pICMPPayload[ICMP_OFF_CODE];
    checksum = PACK_U16_ARR(pICMPPayload, ICMP_OFF_CHECKSUM);

    //Checksum offload can leave a zero checksum; otherwise validate it.
    if((checksum != 0) &&
        (checksum16(0, pICMPPayload, icmpPayloadLen) != 0))
    {
        return STATUS_ERROR;
    }

    switch(type)
    {
        case ICMP_TYPE_ECHO_REPLY:
        case ICMP_TYPE_ECHO_REQUEST:
        case ICMP_TYPE_TIMESTAMP:
        case ICMP_TYPE_TIMESTAMP_REPLY:
        id = PACK_U16_ARR(pICMPPayload, ICMP_OFF_REST);
        seq = PACK_U16_ARR(pICMPPayload, ICMP_OFF_REST + 2);
        hasIdSeq = true;
        break;

        case ICMP_TYPE_DEST_UNREACHABLE:
        case ICMP_TYPE_SOURCE_QUENCH:
        case ICMP_TYPE_REDIRECT:
        case ICMP_TYPE_TIME_EXCEEDED:
        {
            //Decode the header of the datagram that triggered this message.
            if(NEED(pICMPPayload, icmpPayloadLen, ICMP_EMBEDDED_OFF,
                IPV4_MIN_HDR_LEN_B))
            {
                IPV4Parser embedded;
                if(STATUS_OK == embedded.Parse(&pICMPPayload[ICMP_EMBEDDED_OFF],
                    icmpPayloadLen - ICMP_EMBEDDED_OFF, NULL, NULL))
                {
                    hasEmbedded = true;
                    embeddedProtocol = embedded.protocol;
                    embeddedSrc = embedded.srcAddress;
                    embeddedDst = embedded.dstAddress;
                }
            }
        }
        break;

        case ICMP_TYPE_PARAMETER_PROBLEM:
        pointer = pICMPPayload[ICMP_OFF_REST];
        hasPointer = true;
        break;

        default:
        break;
    }

    isValid = true;
    return STATUS_OK;
}

std::string ICMPTypeToStr(uint8_t type)
{
    switch(type)
    {
        case ICMP_TYPE_ECHO_REPLY:           return "Echo Reply";
        case ICMP_TYPE_DEST_UNREACHABLE:     return "Dest Unreachable";
        case ICMP_TYPE_SOURCE_QUENCH:        return "Source Quench";
        case ICMP_TYPE_REDIRECT:             return "Redirect";
        case ICMP_TYPE_ECHO_REQUEST:         return "Echo Request";
        case ICMP_TYPE_ROUTER_ADVERTISEMENT: return "Router Advertisement";
        case ICMP_TYPE_ROUTER_SOLICITATION:  return "Router Solicitation";
        case ICMP_TYPE_TIME_EXCEEDED:        return "Time Exceeded";
        case ICMP_TYPE_PARAMETER_PROBLEM:    return "Parameter Problem";
        case ICMP_TYPE_TIMESTAMP:            return "Timestamp";
        case ICMP_TYPE_TIMESTAMP_REPLY:      return "Timestamp Reply";
        default:                             return "Unknown";
    }
}

std::string ICMPParser::ToString(void)
{
    std::stringstream ss;

    ss << "ICMP Message" << std::endl;
    ss << "\tType: 0x" << std::hex << unsigned(type) <<
        " (" << ICMPTypeToStr(type) << ")" << std::endl;
    ss << "\tCode: " << std::dec << unsigned(code) << std::endl;

    if(hasIdSeq)
    {
        ss << "\tId:   " << std::dec << id << std::endl;
        ss << "\tSeq:  " << std::dec << seq << std::endl;
    }

    if(hasPointer)
    {
        ss << "\tPointer: " << std::dec << unsigned(pointer) << std::endl;
    }

    if(hasEmbedded)
    {
        ss << "\tEmbedded IPv4 datagram:" << std::endl;
        ss << "\t\tProtocol: " << std::dec << unsigned(embeddedProtocol) <<
            std::endl;
        ss << "\t\tSrc IP:   " << embeddedSrc.ToString() << std::endl;
        ss << "\t\tDst IP:   " << embeddedDst.ToString() << std::endl;
    }

    return ss.str();
}