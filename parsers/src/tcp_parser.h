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

#ifndef _TCP_PARSER_H
#define _TCP_PARSER_H

#include "common.h"
#include <string>

#define TCP_HDR_MIN_LEN_B 20

#define TCP_MAX_OPTION_COUNT 10
#define TCP_MAX_OPTION_WORDS 10
#define TCP_HDR_OPTION_MAX_DATA_LEN_B 8

#define TCP_IS_ACK_ON(seg) (((seg)->ctl & TCP_FLAG_ACK)==TCP_FLAG_ACK)
#define TCP_IS_SYN_ON(seg) (((seg)->ctl & TCP_FLAG_SYN)==TCP_FLAG_SYN)
#define TCP_IS_RST_ON(seg) (((seg)->ctl & TCP_FLAG_RST)==TCP_FLAG_RST)
#define TCP_IS_FIN_ON(seg) (((seg)->ctl & TCP_FLAG_FIN)==TCP_FLAG_FIN)


typedef enum TCPHdrOptionKind_e
{
    TCP_HDR_OPTION_KIND_END_LIST        = 0,
    TCP_HDR_OPTION_KIND_NOP             = 1,
    TCP_HDR_OPTION_KIND_MAX_SEG_SIZE    = 2,
    TCP_HDR_OPTION_KIND_WINDOW_SCALE    = 3,
    TCP_HDR_OPTION_KIND_SACK_PERMIT     = 4,
    TCP_HDR_OPTION_KIND_SACK            = 5,
    TCP_HDR_OPTION_KIND_TIMESTAMP       = 8
} TCPHdrOptionKind_t;

typedef struct TCPHdrOption_s
{
    // TCP option kinds are unvalidated bytes from the wire; keep the raw
    // value (an enum would make out-of-range values undefined behavior).
    uint8_t kind;
    uint8_t length;
    uint8_t data[TCP_HDR_OPTION_MAX_DATA_LEN_B];
} TCPHdrOption_t;


#define TCP_FLAG_FIN     0x01 
#define TCP_FLAG_SYN     0x02
#define TCP_FLAG_RST     0x04
#define TCP_FLAG_PSH     0x08
#define TCP_FLAG_ACK     0x10
#define TCP_FLAG_URG     0x20
#define TCP_FLAG_ECE     0x40
#define TCP_FLAG_CWR     0x80
 

struct TCPSegVars
{
    uint32_t seq;
    uint32_t ack;
    uint32_t len;
    uint16_t wnd;
    uint8_t ctl;

    TCPSegVars()
    {
        seq = 0;
        ack = 0;
        len = 0;
        wnd = 0;
        ctl = 0;
    }
};


struct TCPParser
{
    bool isValid;
    uint16_t srcPort;
    uint16_t dstPort;

    uint8_t dataOffset;
    bool NS;

    TCPSegVars seg;

    uint16_t checksum;
    uint16_t urgentPtr;
    TCPHdrOption_t options[TCP_MAX_OPTION_COUNT];
    uint8_t optionCount;

    TCPParser();
    void Clear(void);
    bool IsEqual(const TCPParser &pOther);
    Status_t Parse(const uint8_t * const pIPPayload, uint32_t ipPayloadLenBytes, 
        const uint8_t **pPayload, uint32_t *pPayloadLen);

    std::string ToString(void);
};


std::string TCPPortToStr(uint16_t portNo);

#endif