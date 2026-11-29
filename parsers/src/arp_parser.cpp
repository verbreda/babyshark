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

#include "arp_parser.h"
#include "parser.h"
#include "eth_parser.h"
#include "ipv4_parser.h"
#include <sstream>

#define ARP_PAYLOAD_LEN_B 28

#define ARP_OFF_HTYPE 0
#define ARP_OFF_PTYPE 2
#define ARP_OFF_HLEN 4
#define ARP_OFF_PLEN 5
#define ARP_OFF_OPER 6
#define ARP_OFF_SHA 8
#define ARP_OFF_SPA 14
#define ARP_OFF_THA 18
#define ARP_OFF_TPA 24


Status_t ARPParser::Parse(
    const uint8_t *const pARPPayload, uint32_t arpPayloadLen)
{
    Clear();
    if(!NEED(pARPPayload, arpPayloadLen, 0, ARP_PAYLOAD_LEN_B))
    {
        return STATUS_ERROR;
    }
    else
    {
        htype = PACK_U16_ARR(pARPPayload, ARP_OFF_HTYPE);
        ptype = PACK_U16_ARR(pARPPayload, ARP_OFF_PTYPE);
        hlen = pARPPayload[ARP_OFF_HLEN];
        plen = pARPPayload[ARP_OFF_PLEN];
        oper = PACK_U16_ARR(pARPPayload, ARP_OFF_OPER);

        if((htype != ARP_HTYPE_ETHERNET) ||
            (ptype != ARP_PTYPE_IPV4) ||
            (hlen != ETH_ADDR_LEN_B) ||
            (plen != IPV4_ADDRESS_LEN_B) ||
            ((oper != ARP_OPER_REQUEST) && (oper != ARP_OPER_REPLY)))
        {
            return STATUS_ERROR;
        }

        sha.FromByteArray(&pARPPayload[ARP_OFF_SHA]);
        spa.FromByteArray(&pARPPayload[ARP_OFF_SPA]);
        tha.FromByteArray(&pARPPayload[ARP_OFF_THA]);
        tpa.FromByteArray(&pARPPayload[ARP_OFF_TPA]);

        isValid = true;
        return STATUS_OK;
    }
}

std::string ARPParser::ToString(void)
{
    std::stringstream ss;
    ss << "ARP Message" << std::endl;
    ss << "\tHTYPE: " << std::dec << htype << std::endl;
    ss << "\tPTYPE: " << ptype << std::endl;
    ss << "\tHLEN:  " << unsigned(hlen) << std::endl;
    ss << "\tPLEN:  " << unsigned(plen) << std::endl;
    ss << "\tOPER:  " << oper << std::endl;
    ss << "\tSHA:   " << sha.ToString() << std::endl;
    ss << "\tSPA:   " << spa.ToString() << std::endl;
    ss << "\tTHA:   " << tha.ToString() << std::endl;
    ss << "\tTPA:   " << tpa.ToString() << std::endl;
    return ss.str();
}