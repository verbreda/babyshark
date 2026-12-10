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

#include "ipv6_parser.h"
#include "parser.h"
#include <string.h>
#include "checksum16.h"
#include <sstream>

#define IPV4_HDR_CHECKSUM_OFFSET 10

Status_t IPV6Parser::Parse(const uint8_t *const pIPPayload, uint32_t ipPayloadLen,
    const uint8_t **pPayload, uint32_t *pPayloadLen)
{
    Clear();
    if(NEED(pIPPayload, ipPayloadLen, 0, IPV6_HDR_LEN_B))
    {
        version = pIPPayload[0]>>4;
        if(version == 6)
        {
            trafficClass = ((pIPPayload[0] & 0x0F) << 4) | (pIPPayload[1] >> 4);
            flowLabel = 
                ((uint32_t)(pIPPayload[1] & 0x0F) << 16) |
                ((uint32_t)pIPPayload[2] << 8) |
                (uint32_t)pIPPayload[3];
            
            payloadLengthB = PACK_U16_ARR(pIPPayload, 4);

            //A zero payload length denotes a jumbogram, which is unsupported.
            if(payloadLengthB == 0)
            {
                return STATUS_ERROR;
            }

            protocol = pIPPayload[6];
            hopLimit = pIPPayload[7];
            srcAddress.FromByteArray(&pIPPayload[8]);
            dstAddress.FromByteArray(&pIPPayload[24]);

            //Decode the Fragment header when it directly follows the base
            //header. Upper-layer traversal is intentionally not attempted
            //here; the Next Header value remains 44 so callers can tell that
            //this frame is a fragment rather than a complete datagram.
            if((protocol == IPV6_NEXT_HEADER_FRAGMENT) &&
                (payloadLengthB >= IPV6_FRAGMENT_HDR_LEN_B) &&
                (((uint64_t)IPV6_HDR_LEN_B + IPV6_FRAGMENT_HDR_LEN_B) <=
                    (uint64_t)ipPayloadLen))
            {
                const uint8_t *pFrag = &pIPPayload[IPV6_HDR_LEN_B];
                uint16_t offsetField = PACK_U16_ARR(pFrag, 2);

                fragmentNextHeader = pFrag[0];
                fragmentOffset = offsetField >> 3;
                fragmentMore = (offsetField & 0x0001) != 0;
                fragmentId = PACK_U32_ARR(pFrag, 4);
                hasFragmentHeader = true;
            }
            
            if(pPayload != NULL)
            {
                *pPayload = &pIPPayload[IPV6_HDR_LEN_B];
            }
            if(pPayloadLen != NULL)
            {
                *pPayloadLen = MIN((uint32_t)payloadLengthB,
                    ipPayloadLen - IPV6_HDR_LEN_B);
            }
            isValid = true;
            return STATUS_OK;
        }
    }
    return STATUS_ERROR;
}


std::string IPV6Parser::ToString(void)
{
    std::stringstream ss;
    ss << "IPv6 Header:" << std::endl;
    ss << "\tVer:         " << std::dec << unsigned(version) << 
        " Class: " << std::dec << unsigned (trafficClass) << 
        " Label: 0x" << std::hex << flowLabel << std::endl;
    ss << "\tPayload len: " << std::dec << payloadLengthB << std::endl;
    ss << "\tProtocol:    " << std::dec << unsigned(protocol);
    if(protocol == IPV6_NEXT_HEADER_FRAGMENT)
    {
        ss << " (Fragment header)";
    }
    ss << std::endl;
    ss << "\tHop limit:   " << std::dec << unsigned(hopLimit) << std::endl;
    ss << "\tSrc addr:    " << srcAddress.ToString() << std::endl;
    ss << "\tDst addr:    " << dstAddress.ToString() << std::endl;

    if(hasFragmentHeader)
    {
        ss << "\tFragment hdr:" << std::endl;
        ss << "\t  Next hdr:  " << std::dec
            << unsigned(fragmentNextHeader) << std::endl;
        ss << "\t  ID:        0x" << std::hex << fragmentId << std::dec
            << std::endl;
        ss << "\t  Offset:    " << std::dec << FragmentOffsetBytes()
            << " B" << std::endl;
        ss << "\t  More:      " << (fragmentMore ? 1 : 0) << std::endl;
    }

    return ss.str();
}