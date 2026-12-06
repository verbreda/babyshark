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

#include "icmpv6_parser.h"
#include "parser.h"
#include "ipv6_parser.h"
#include "checksum16.h"
#include <sstream>

#define ICMPV6_OFF_TYPE 0
#define ICMPV6_OFF_CODE 1
#define ICMPV6_OFF_CHECKSUM 2
#define ICMPV6_OFF_REST 4
//Error messages: 4 type-specific bytes follow the 8-byte header before the
//original datagram is embedded.
#define ICMPV6_EMBEDDED_OFF (ICMPV6_OFF_REST + 4)
//IPv6 pseudo-header: src(16) + dst(16) + upper-layer length(4) + zeros(3) +
//next header(1).
#define ICMPV6_PSEUDO_HDR_LEN 40

static bool ChecksumValid(const IPv6Address &src, const IPv6Address &dst,
    const uint8_t *pPayload, uint32_t len)
{
    uint8_t pseudo[ICMPV6_PSEUDO_HDR_LEN];
    src.ToByteArray(&pseudo[0]);
    dst.ToByteArray(&pseudo[16]);
    UNPACK_U32_ARR(pseudo, 32, len);
    pseudo[36] = 0;
    pseudo[37] = 0;
    pseudo[38] = 0;
    pseudo[39] = IP_PROTOCOL_ICMPV6;

    uint16_t sum = checksum16(0, pseudo, ICMPV6_PSEUDO_HDR_LEN);
    sum = checksum16(sum, pPayload, len);
    return (sum == 0);
}

Status_t ICMPv6Parser::Parse(const uint8_t *const pICMPv6Payload,
    uint32_t icmpv6PayloadLen, const IPv6Address &src, const IPv6Address &dst)
{
    Clear();

    if(!NEED(pICMPv6Payload, icmpv6PayloadLen, 0, ICMPV6_HDR_MIN_LEN_B))
    {
        return STATUS_ERROR;
    }

    type = pICMPv6Payload[ICMPV6_OFF_TYPE];
    code = pICMPv6Payload[ICMPV6_OFF_CODE];
    checksum = PACK_U16_ARR(pICMPv6Payload, ICMPV6_OFF_CHECKSUM);

    //Checksum offload can leave a zero checksum; otherwise validate it.
    if((checksum != 0) &&
        !ChecksumValid(src, dst, pICMPv6Payload, icmpv6PayloadLen))
    {
        return STATUS_ERROR;
    }

    switch(type)
    {
        case ICMPV6_TYPE_ECHO_REQUEST:
        case ICMPV6_TYPE_ECHO_REPLY:
        id = PACK_U16_ARR(pICMPv6Payload, ICMPV6_OFF_REST);
        seq = PACK_U16_ARR(pICMPv6Payload, ICMPV6_OFF_REST + 2);
        hasIdSeq = true;
        break;

        case ICMPV6_TYPE_PACKET_TOO_BIG:
        mtu = PACK_U32_ARR(pICMPv6Payload, ICMPV6_OFF_REST);
        hasMtu = true;
        break;

        case ICMPV6_TYPE_NEIGHBOR_SOLICITATION:
        case ICMPV6_TYPE_NEIGHBOR_ADVERTISEMENT:
        if(NEED(pICMPv6Payload, icmpv6PayloadLen, ICMPV6_EMBEDDED_OFF,
            IPV6_ADDRESS_SIZE))
        {
            target.FromByteArray(&pICMPv6Payload[ICMPV6_EMBEDDED_OFF]);
            hasTarget = true;
        }
        break;

        case ICMPV6_TYPE_REDIRECT:
        if(NEED(pICMPv6Payload, icmpv6PayloadLen, ICMPV6_EMBEDDED_OFF,
            IPV6_ADDRESS_SIZE))
        {
            target.FromByteArray(&pICMPv6Payload[ICMPV6_EMBEDDED_OFF]);
            hasTarget = true;
        }
        if(NEED(pICMPv6Payload, icmpv6PayloadLen,
            ICMPV6_EMBEDDED_OFF + IPV6_ADDRESS_SIZE, IPV6_ADDRESS_SIZE))
        {
            destination.FromByteArray(
                &pICMPv6Payload[ICMPV6_EMBEDDED_OFF + IPV6_ADDRESS_SIZE]);
            hasDestination = true;
        }
        break;

        case ICMPV6_TYPE_ROUTER_ADVERTISEMENT:
        if(NEED(pICMPv6Payload, icmpv6PayloadLen, ICMPV6_OFF_REST, 12))
        {
            curHopLimit = pICMPv6Payload[ICMPV6_OFF_REST];
            managedFlag =
                ((pICMPv6Payload[ICMPV6_OFF_REST + 1] >> 7) & 0x1) == 0x1;
            otherFlag =
                ((pICMPv6Payload[ICMPV6_OFF_REST + 1] >> 6) & 0x1) == 0x1;
            routerLifetimeS = PACK_U16_ARR(pICMPv6Payload, ICMPV6_OFF_REST + 2);
            reachableTimeMS = PACK_U32_ARR(pICMPv6Payload, ICMPV6_OFF_REST + 4);
            retransTimerMS = PACK_U32_ARR(pICMPv6Payload, ICMPV6_OFF_REST + 8);
            hasRouterAdvert = true;
        }
        break;

        case ICMPV6_TYPE_DEST_UNREACHABLE:
        case ICMPV6_TYPE_TIME_EXCEEDED:
        case ICMPV6_TYPE_PARAMETER_PROBLEM:
        {
            //Decode the header of the datagram that triggered this message.
            if(NEED(pICMPv6Payload, icmpv6PayloadLen, ICMPV6_EMBEDDED_OFF,
                IPV6_HDR_LEN_B))
            {
                IPV6Parser embedded;
                if(STATUS_OK == embedded.Parse(
                    &pICMPv6Payload[ICMPV6_EMBEDDED_OFF],
                    icmpv6PayloadLen - ICMPV6_EMBEDDED_OFF, NULL, NULL))
                {
                    hasEmbedded = true;
                    embeddedNextHeader = embedded.protocol;
                    embeddedSrc = embedded.srcAddress;
                    embeddedDst = embedded.dstAddress;
                }
            }
        }
        break;

        default:
        break;
    }

    isValid = true;
    return STATUS_OK;
}

std::string ICMPv6TypeToStr(uint8_t type)
{
    switch(type)
    {
        case ICMPV6_TYPE_DEST_UNREACHABLE:       return "Dest Unreachable";
        case ICMPV6_TYPE_PACKET_TOO_BIG:         return "Packet Too Big";
        case ICMPV6_TYPE_TIME_EXCEEDED:          return "Time Exceeded";
        case ICMPV6_TYPE_PARAMETER_PROBLEM:      return "Parameter Problem";
        case ICMPV6_TYPE_ECHO_REQUEST:           return "Echo Request";
        case ICMPV6_TYPE_ECHO_REPLY:             return "Echo Reply";
        case ICMPV6_TYPE_MLD_QUERY:              return "MLD Query";
        case ICMPV6_TYPE_MLD_REPORT:             return "MLD Report";
        case ICMPV6_TYPE_MLD_DONE:               return "MLD Done";
        case ICMPV6_TYPE_ROUTER_SOLICITATION:    return "Router Solicitation";
        case ICMPV6_TYPE_ROUTER_ADVERTISEMENT:   return "Router Advertisement";
        case ICMPV6_TYPE_NEIGHBOR_SOLICITATION:  return "Neighbor Solicitation";
        case ICMPV6_TYPE_NEIGHBOR_ADVERTISEMENT: return "Neighbor Advertisement";
        case ICMPV6_TYPE_REDIRECT:               return "Redirect";
        case ICMPV6_TYPE_MLD_V2_REPORT:          return "MLDv2 Report";
        default:                                 return "Unknown";
    }
}

std::string ICMPv6Parser::ToString(void)
{
    std::stringstream ss;

    ss << "ICMPv6 Message" << std::endl;
    ss << "\tType: 0x" << std::hex << unsigned(type) <<
        " (" << ICMPv6TypeToStr(type) << ")" << std::endl;
    ss << "\tCode: " << std::dec << unsigned(code) << std::endl;

    if(hasIdSeq)
    {
        ss << "\tId:   " << std::dec << id << std::endl;
        ss << "\tSeq:  " << std::dec << seq << std::endl;
    }

    if(hasMtu)
    {
        ss << "\tMTU: " << std::dec << mtu << std::endl;
    }

    if(hasTarget)
    {
        ss << "\tTarget: " << target.ToString() << std::endl;
    }

    if(hasDestination)
    {
        ss << "\tDestination: " << destination.ToString() << std::endl;
    }

    if(hasRouterAdvert)
    {
        ss << "\tHop limit:      " << std::dec << unsigned(curHopLimit) <<
            std::endl;
        ss << "\tManaged flag:   " << (managedFlag ? "set" : "clear") <<
            std::endl;
        ss << "\tOther flag:     " << (otherFlag ? "set" : "clear") <<
            std::endl;
        ss << "\tRouter lifetime: " << std::dec << routerLifetimeS << " s" <<
            std::endl;
        ss << "\tReachable time:  " << std::dec << reachableTimeMS << " ms" <<
            std::endl;
        ss << "\tRetrans timer:   " << std::dec << retransTimerMS << " ms" <<
            std::endl;
    }

    if(hasEmbedded)
    {
        ss << "\tEmbedded IPv6 datagram:" << std::endl;
        ss << "\t\tNext header: " << std::dec <<
            unsigned(embeddedNextHeader) << std::endl;
        ss << "\t\tSrc addr:    " << embeddedSrc.ToString() << std::endl;
        ss << "\t\tDst addr:    " << embeddedDst.ToString() << std::endl;
    }

    return ss.str();
}