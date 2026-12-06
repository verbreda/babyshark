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

#ifndef ICMP_PARSER_H
#define ICMP_PARSER_H

#include "common.h"
#include <cstring>
#include <string>

#include "ipv4_address.h"

#define ICMP_HDR_MIN_LEN_B 8

// ICMPv4 message types (RFC 792 and later).
enum ICMPType_e : uint8_t
{
    ICMP_TYPE_ECHO_REPLY         = 0,
    ICMP_TYPE_DEST_UNREACHABLE   = 3,
    ICMP_TYPE_SOURCE_QUENCH      = 4,
    ICMP_TYPE_REDIRECT           = 5,
    ICMP_TYPE_ECHO_REQUEST       = 8,
    ICMP_TYPE_ROUTER_ADVERTISEMENT = 9,
    ICMP_TYPE_ROUTER_SOLICITATION = 10,
    ICMP_TYPE_TIME_EXCEEDED      = 11,
    ICMP_TYPE_PARAMETER_PROBLEM  = 12,
    ICMP_TYPE_TIMESTAMP          = 13,
    ICMP_TYPE_TIMESTAMP_REPLY    = 14
};

struct ICMPParser
{
    uint8_t type;
    uint8_t code;
    uint16_t checksum;

    // Echo request/reply and timestamp messages carry an identifier/sequence.
    bool hasIdSeq;
    uint16_t id;
    uint16_t seq;

    // Error messages embed the original IPv4 datagram after the 8-byte header.
    bool hasEmbedded;
    uint8_t embeddedProtocol;
    IPv4Address embeddedSrc;
    IPv4Address embeddedDst;

    // Parameter Problem: offset of the offending byte in the original packet.
    bool hasPointer;
    uint8_t pointer;

    bool isValid;

    ICMPParser()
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
        hasEmbedded = false;
        embeddedProtocol = 0;
        embeddedSrc = 0;
        embeddedDst = 0;
        hasPointer = false;
        pointer = 0;
        isValid = false;
    }

    bool IsEqual(const ICMPParser &pOther)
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
        if(hasEmbedded != pOther.hasEmbedded)
        {
            return false;
        }
        if(hasEmbedded &&
            ((embeddedProtocol != pOther.embeddedProtocol) ||
            (embeddedSrc != pOther.embeddedSrc) ||
            (embeddedDst != pOther.embeddedDst)))
        {
            return false;
        }
        return true;
    }

    Status_t Parse(
        const uint8_t *const pICMPPayload, uint32_t icmpPayloadLen);

    std::string ToString(void);
};


std::string ICMPTypeToStr(uint8_t type);

#endif