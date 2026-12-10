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

#ifndef IPV4_PARSER_H
#define IPV4_PARSER_H

#include "common.h"
#include <cstring>

#include "ipv4_address.h"

#define IPV4_MIN_HDR_LEN_B 20 //without options
#define IPV4_INITIAL_IDENTIFICATION 0x1234

// Flags are stored in the low three bits of the parser's flags field.
#define IPV4_FLAG_NONE 0x00
#define IPV4_FLAG_MORE_FRAGMENTS 0x01
#define IPV4_FLAG_DONT_FRAGMENT 0x02
#define IPV4_FLAG_RESERVED 0x04

#define IPV4_ADDRESS_LEN_B 4
typedef enum IPProtocol_e
{
    IP_PROTOCOL_ICMP      = 0x01,
    IP_PROTOCOL_IGMP      = 0x02,
    IP_PROTOCOL_TCP       = 0x06,
    IP_PROTOCOL_UDP       = 0x11,
    IP_PROTOCOL_ICMPV6    = 0x3A, //58: IPv6 ICMP (next header value)
    IP_PROTOCOL_UDPLITE   = 0x88,
    IP_PROTOCOL_EXPERIMENTAL = 0xFD // 253: IANA experimentation/testing
} IPProtocol_t;

struct IPV4Parser
{
    uint8_t version; //Must be 4
    uint8_t IHL;
    uint8_t DSCP;
    uint8_t ECN;
    uint16_t totalLength;
    uint16_t identification;
    uint8_t flags;
    uint16_t fragmentOffset;
    uint8_t timeToLive;
    uint8_t protocol;
    uint16_t headerChecksum;

    IPv4Address srcAddress;
    IPv4Address dstAddress;

    bool isValid;

    IPV4Parser()
    {
        Clear();
    }

    void Clear(void)
    {
        srcAddress = 0;
        dstAddress = 0;
        version = 4;
        IHL = 5; //20 B header
        DSCP = 0;
        ECN = 0;
        totalLength = 20;
        identification = IPV4_INITIAL_IDENTIFICATION;
        flags = 0;
        fragmentOffset = 0;
        timeToLive = 128;
        protocol = IP_PROTOCOL_UDP;
        headerChecksum = 0;

        isValid = false;
    }

    bool IsFragmented(void) const
    {
        return isValid && (((flags & IPV4_FLAG_MORE_FRAGMENTS) != 0) ||
            (fragmentOffset != 0));
    }

    bool MoreFragments(void) const
    {
        return isValid && ((flags & IPV4_FLAG_MORE_FRAGMENTS) != 0);
    }

    bool DontFragment(void) const
    {
        return isValid && ((flags & IPV4_FLAG_DONT_FRAGMENT) != 0);
    }

    uint32_t FragmentOffsetBytes(void) const
    {
        return (uint32_t)fragmentOffset * 8u;
    }

    bool IsEqual(const IPV4Parser &pOther)
    {
        if( isValid  && pOther.isValid &&
            (srcAddress == pOther.srcAddress) &&
            (dstAddress == pOther.dstAddress) &&
            (protocol == pOther.protocol))
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    Status_t Parse(const uint8_t *const pIPPayload, uint32_t ipPayloadLen,
        const uint8_t **pPayload, uint32_t *pPayloadLen);

    uint32_t Build(uint8_t * const pPacket, uint32_t packetMaxLen, 
        uint8_t * const pPayload, uint32_t payloadLenBytes);

    std::string ToString(void);

};




std::string IPProtoToStr(uint8_t proto);

#endif

