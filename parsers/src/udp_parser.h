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

#ifndef UDP_PARSER_H
#define UDP_PARSER_H


#include "common.h"
#include <string>

struct UDPParser
{
    uint16_t srcPort;
    uint16_t dstPort;
    uint16_t length; //include udp header and data
    uint16_t checksum;
    bool isValid;

    UDPParser()
    {
        Clear();
    }

    void Clear(void)
    {
        srcPort = 0;
        dstPort = 0;
        length = 0;
        checksum = 0;
        isValid =false;
    }


    bool IsEqual(const UDPParser &pOther)
    {
        if(isValid && pOther.isValid)
        {
            if(
                //(((srcPort >= 49152) && (pOther.srcPort >= 49152)) || (srcPort == pOther.srcPort)) &&
                /*(((dstPort >= 49152) && (pOther.dstPort >= 49152))*/ (dstPort == pOther.dstPort)) 
              //)
            {
                return true;
            }
            else
            {
                return false;
            }
        }
        return false;
    }

    Status_t Parse(const uint8_t *const pIPPayload, uint32_t ipPayloadLen,
    const uint8_t **pUDPPayload, uint32_t *pUDPPayloadLen);

    uint32_t Build(const uint8_t *const pUDPPayload,
        uint32_t udpPayloadLen, uint8_t *pIPPayload,
        uint32_t packetMaxLen = UINT16_MAX);

    std::string ToString(void);
};


std::string UDPPortToStr(uint16_t portNo);

#endif