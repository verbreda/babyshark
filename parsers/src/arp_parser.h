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

#ifndef ARP_PARSER_H
#define ARP_PARSER_H


#include "common.h"
#include <cstring>

#include "ipv4_address.h"
#include "mac_address.h"

#define ARP_HTYPE_ETHERNET 1
#define ARP_PTYPE_IPV4 0x0800
#define ARP_OPER_REQUEST 1
#define ARP_OPER_REPLY 2

struct ARPParser
{
    uint16_t htype;
    uint16_t ptype;
    uint8_t hlen;
    uint8_t plen;
    uint16_t oper;
    MACAddress sha; //MAC of requester or MAC of response
    IPv4Address spa; //Sender IP
    MACAddress tha; //MAC of requester
    IPv4Address tpa; //IP looking for

    bool isValid;

    ARPParser()
    {
        Clear();
    }

    void Clear(void)
    {
        htype = 0;
        ptype = 0;
        hlen = 0;
        plen = 0;
        oper = 0;
        sha.Zero();
        spa = 0;
        tha.Zero();
        tpa = 0;
        isValid =false;
    }


    bool IsEqual(const ARPParser &pOther)
    {
        if( (isValid == pOther.isValid) &&
           (oper == pOther.oper) &&
           (htype == pOther.htype) &&
           (ptype == pOther.ptype) &&
           (sha == pOther.sha) &&
           (spa == pOther.spa) &&
           (tha == pOther.tha) &&
           (tpa == pOther.tpa))
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    Status_t Parse(
        const uint8_t *const pARPPayload, uint32_t arpPayloadLen);

    std::string ToString(void);
};



#endif