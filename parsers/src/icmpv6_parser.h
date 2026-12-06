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

#ifndef ICMPV6_PARSER_H
#define ICMPV6_PARSER_H

#include "common.h"
#include <cstring>
#include <string>

#include "ipv6_address.h"

#define ICMPV6_HDR_MIN_LEN_B 8

// ICMPv6 message types (RFC 4443, RFC 4861 and MLD).
enum ICMPv6Type_e : uint8_t
{
    ICMPV6_TYPE_DEST_UNREACHABLE  = 1,
    ICMPV6_TYPE_PACKET_TOO_BIG    = 2,
    ICMPV6_TYPE_TIME_EXCEEDED     = 3,
    ICMPV6_TYPE_PARAMETER_PROBLEM = 4,
    ICMPV6_TYPE_ECHO_REQUEST      = 128,
    ICMPV6_TYPE_ECHO_REPLY        = 129,
    ICMPV6_TYPE_MLD_QUERY         = 130,
    ICMPV6_TYPE_MLD_REPORT        = 131,
    ICMPV6_TYPE_MLD_DONE          = 132,
    ICMPV6_TYPE_ROUTER_SOLICITATION = 133,
    ICMPV6_TYPE_ROUTER_ADVERTISEMENT = 134,
    ICMPV6_TYPE_NEIGHBOR_SOLICITATION = 135,
    ICMPV6_TYPE_NEIGHBOR_ADVERTISEMENT = 136,
    ICMPV6_TYPE_REDIRECT          = 137,
    ICMPV6_TYPE_MLD_V2_REPORT     = 143
};

struct ICMPv6Parser
{
    uint8_t type;
    uint8_t code;
    uint16_t checksum;

    // Echo request/reply.
    bool hasIdSeq;
    uint16_t id;
    uint16_t seq;

    // Packet Too Big.
    bool hasMtu;
    uint32_t mtu;

    // Neighbor Solicitation / Advertisement and Redirect target address.
    bool hasTarget;
    IPv6Address target;

    // Redirect destination address.
    bool hasDestination;
    IPv6Address destination;

    // Router Advertisement fields.
    bool hasRouterAdvert;
    uint8_t curHopLimit;
    bool managedFlag;
    bool otherFlag;
    uint16_t routerLifetimeS;
    uint32_t reachableTimeMS;
    uint32_t retransTimerMS;

    // Destination Unreachable / Packet Too Big / Time Exceeded / Parameter
    // Problem embed the original IPv6 datagram after the 8-byte header.
    bool hasEmbedded;
    uint8_t embeddedNextHeader;
    IPv6Address embeddedSrc;
    IPv6Address embeddedDst;

    bool isValid;

    ICMPv6Parser()
    {
        Clear();
    }

    void Clear(void)
    {
        type = 0;
        code = 0;
        checksum = 0;
        hasIdSeq = false;
        id = 0;
        seq = 0;
        hasMtu = false;
        mtu = 0;
        hasTarget = false;
        target.Zero();
        hasDestination = false;
        destination.Zero();
        hasRouterAdvert = false;
        curHopLimit = 0;
        managedFlag = false;
        otherFlag = false;
        routerLifetimeS = 0;
        reachableTimeMS = 0;
        retransTimerMS = 0;
        hasEmbedded = false;
        embeddedNextHeader = 0;
        embeddedSrc.Zero();
        embeddedDst.Zero();
        isValid = false;
    }

    bool IsEqual(const ICMPv6Parser &pOther)
    {
        if((isValid != pOther.isValid) ||
            (type != pOther.type) ||
            (code != pOther.code))
        {
            return false;
        }
        if(!isValid)
        {
            return true;
        }
        if(hasIdSeq != pOther.hasIdSeq)
        {
            return false;
        }
        if(hasIdSeq && ((id != pOther.id) || (seq != pOther.seq)))
        {
            return false;
        }
        if(hasTarget != pOther.hasTarget)
        {
            return false;
        }
        if(hasTarget && (target != pOther.target))
        {
            return false;
        }
        if(hasEmbedded != pOther.hasEmbedded)
        {
            return false;
        }
        if(hasEmbedded &&
            ((embeddedNextHeader != pOther.embeddedNextHeader) ||
            (embeddedSrc != pOther.embeddedSrc) ||
            (embeddedDst != pOther.embeddedDst)))
        {
            return false;
        }
        return true;
    }

    // The checksum covers an IPv6 pseudo-header, so the IPv6 source and
    // destination addresses must be supplied to validate it.
    Status_t Parse(const uint8_t *const pICMPv6Payload,
        uint32_t icmpv6PayloadLen,
        const IPv6Address &src, const IPv6Address &dst);

    std::string ToString(void);
};


std::string ICMPv6TypeToStr(uint8_t type);

#endif