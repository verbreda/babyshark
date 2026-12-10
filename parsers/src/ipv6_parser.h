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

#ifndef IPV6_PARSER_H
#define IPV6_PARSER_H

#include "common.h"
#include "ipv4_parser.h"
#include "ipv6_address.h"
#include <cstring>
#include <string>


//2048 B Ethernet frame minus up to 24 B of Ethernet header, including tags.
#define IPV6_MAX_PKT_LEN_B 2024u
#define IPV6_HDR_LEN_B 40
#define IPV6_FRAGMENT_HDR_LEN_B 8
#define IPV6_DEF_MTU_B 1280

// Next Header value reserved for the Fragment header (RFC 8200).
#define IPV6_NEXT_HEADER_FRAGMENT 44


struct IPV6Parser
{
    uint8_t version; //Must be 6
    uint8_t trafficClass;
    uint32_t flowLabel; //20 bits
    uint16_t payloadLengthB;
    uint8_t protocol;
    uint8_t hopLimit;
    IPv6Address srcAddress;
    IPv6Address dstAddress;

    // Fragment-header details, populated only when the base header's Next
    // Header field points at a Fragment header. The offset is in 8-octet
    // units, matching the wire format.
    bool hasFragmentHeader;
    uint8_t fragmentNextHeader;
    uint16_t fragmentOffset;
    bool fragmentMore;
    uint32_t fragmentId;
    
    bool isValid;

    IPV6Parser()
    {
        Clear();
    }

    void Clear(void)
    {
        version = 6;
        trafficClass = 0;
        flowLabel = 0;
        payloadLengthB = 0;
        protocol = 0;
        hopLimit = 0;
        srcAddress.Zero();
        dstAddress.Zero();
        hasFragmentHeader = false;
        fragmentNextHeader = 0;
        fragmentOffset = 0;
        fragmentMore = false;
        fragmentId = 0;
        isValid = false;
    }

    bool IsFragment(void) const
    {
        return isValid && hasFragmentHeader;
    }

    uint32_t FragmentOffsetBytes(void) const
    {
        return (uint32_t)fragmentOffset * 8u;
    }

    bool IsEqual(const IPV6Parser &pOther)
    {
        if( (isValid && pOther.isValid) &&
            (srcAddress == pOther.srcAddress) &&
            (dstAddress == pOther.dstAddress) &&
            (protocol == pOther.protocol)
            )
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

    std::string ToString(void);

};





#endif