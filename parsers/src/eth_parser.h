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

#ifndef ETH_PARSER_H
#define ETH_PARSER_H

#include "common.h"
#include "parser.h"
#include <cstdlib>
#include <cstring>
#include "mac_address.h"

#define ETH_ADDR_LEN_B 6u
#define ETH_MAX_PKT_LEN_B 2048u
#define ETH_MIN_HDR_LEN_B 14u
// IEEE 802.3 uses the EtherType field as a length when it is <= 1500.
#define ETH_MAX_LENGTH_FIELD_B 1500u

#define ETH_VLAN_TAG_LEN_B 4u

#define ETH_HDR_OFF_DST 0
#define ETH_HDR_OFF_SRC 6
#define ETH_HDR_OFF_UNTAGGED_ETHTYPE 12
#define ETH_HDR_OFF_SECTAG 14 //exclude ethtype

#define ETH_MACSEC_HDR_LEN (ETH_MIN_HDR_LEN_B + ETH_HDR_OFF_SECTAG)


#define ETH_HDR_OFF_TAGGED_ETHTYPE 1

#define ETH_PACK_VLAN_TAG(pcp, dei, vid) (\
    (((uint32_t)ETH_TYPE_VLAN)<<16) | \
    (((uint32_t)(pcp)&0x00000007)<<13) | \
    (((uint32_t)(dei)&0x00000001)<<12) | \
    ((uint32_t)(vid)&0x00000FFF))


typedef enum EthType_e
{
    ETH_TYPE_IPV4     = 0x0800,
    ETH_TYPE_ARP      = 0x0806,
    ETH_TYPE_RARP     = 0x8035,
    ETH_TYPE_VLAN     = 0x8100,
    ETH_TYPE_IPV6     = 0x86DD,
    ETH_TYPE_MACSEC   = 0x88E5,
    ETH_TYPE_EAPOL    = 0x888E,
    ETH_TYPE_STAG     = 0x88A8,
    ETH_TYPE_PTP      = 0x88F7,
    ETH_TYPE_VLAN_DBL = 0x9100,
    ETH_TYPE_RTAG     = 0xF1C1

} EthType_t;


struct EthParser: public Parser
{
    MACAddress dstMac;
    MACAddress srcMac;
    bool isCTagged;
    bool isRTagged;
    bool isSTagged;
    uint16_t seqNo;
    uint8_t pcp;
    uint8_t spcp;
    bool dei;
    bool sdei;
    uint16_t vid;
    uint16_t svid;
    uint16_t ethType;
    bool isValid;

    EthParser()
    {
        Clear();
    }

    void Clear(void)  override
    {
        dstMac.Zero();
        srcMac.Zero();
        isCTagged = false;
        isRTagged = false;
        isSTagged = false;
        seqNo = 0;
        pcp = 0;
        spcp = 0;
        dei = false;
        sdei = false;
        vid = 0;
        svid = 0;
        ethType = 0;
        isValid = false;
    }

    bool IsEqual(const EthParser &pOther)
    {
        if( (isValid == pOther.isValid) &&
            (dstMac == pOther.dstMac) &&
            (srcMac == pOther.srcMac) &&
            (vid == pOther.vid) &&
            (pcp == pOther.pcp) &&
            (ethType == pOther.ethType))
            {
                return true;
            }
            else
            {
                return false;
            }
    }

    Status_t Parse(const uint8_t * const pRawPacket,
        uint32_t packetLenBytes, const uint8_t **pPayload, uint32_t *pPayloadLen) override;


    uint32_t Build(
        uint8_t *pPacket, uint32_t packetMaxLen,
        uint8_t *pPayload, uint32_t payloadLenBytes);

    std::string ToString(void)  override;

    std::string GetTypeStr(void);
};


std::string EthTypeToStr(uint16_t ethType);

#endif
