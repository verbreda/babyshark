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

#include "ptp_parser.h"
#include "parser.h"
#include <cstring>
#include <sstream>
#include <iomanip>
#include <string>
#include <type_traits>


inline std::string BufferToHexStr(uint8_t * pBuf, uint32_t len)
{
    std::stringstream ss;
    ss << std::hex;

    for(uint32_t i = 0; i < len; i++)
    {
        ss << std::setw(2) << std::setfill('0') << (int)pBuf[i];
    }
    return ss.str();
}

std::string PTPv1MsgTypeToStr(PTPv1MsgType msgType)
{
    std::string str = "";
    switch(msgType)
    {
        case PTP_V1_MSG_TYPE_EVENT:
        str = "event";
        break;
        case PTP_V1_MSG_TYPE_GENERAL:
        str = "general";
        break;
        default:
        str = "invalid";
        break;
    };

    return str;
}

std::string PTPv2MessageTypeToStr(PTPv2MsgType msgType)
{
    std::string str = "";

    switch(msgType)
    {
    case PTP_V2_MSG_TYPE_SYNC:
    str = "sync";
    break;
    case PTP_V2_MSG_TYPE_PDLY_REQ:
    str = "pdelay request";
    break;
    case PTP_V2_MSG_TYPE_PDLY_RSP:
    str = "pdelay response";
    break;
    case PTP_V2_MSG_TYPE_FUP:
    str = "follow-up";
    break;
    case PTP_V2_MSG_TYPE_PDLY_RSP_FUP:
    str = "pdelay response follow-up";
    break;
    case PTP_V2_MSG_TYPE_ANNOUNCE:
    str = "announce";
    break;
    case PTP_V2_MSG_TYPE_SIGNALING:
    str = "signaling";
    break;
    default:
    str = "invalid";
    break;
    };

    return str;
}

PTPParser::PTPParser()
{
    Clear();
}

void PTPParser::Clear(void)
{
    //Zero both unions so that fields from a previous message cannot leak.
    //PTPParser is a plain-old-data aggregate, so zeroing the whole object is
    //well defined. The assertion guards against a future non-trivial member
    //being added, which would make memset(this, ...) undefined behaviour.
    static_assert(std::is_trivially_copyable<PTPParser>::value,
        "PTPParser must stay trivially copyable for memset-based Clear()");
    memset(this, 0, sizeof(PTPParser));
    isValid = false;
}

bool PTPParser::IsEqual(const PTPParser &pOther)
{
    if((!isValid) || (!pOther.isValid) || (versionPTP != pOther.versionPTP))
    {
        return false;
    }

    if(versionPTP == 1)
    {
        if((v1.msgType != pOther.v1.msgType) ||
            (v1.seqId != pOther.v1.seqId) ||
            (v1.srcPortId != pOther.v1.srcPortId) ||
            (v1.ctrlField != pOther.v1.ctrlField) ||
            (memcmp(v1.srcUuid, pOther.v1.srcUuid, sizeof(v1.srcUuid)) != 0))
        {
            return false;
        }

        if(v1.ctrlField == PTP_V1_CTRL_FIELD_DLY_RSP)
        {
            return (v1.dlyRsp.dlyRcptTimestampS == pOther.v1.dlyRsp.dlyRcptTimestampS) &&
                (v1.dlyRsp.reqSrcSequId == pOther.v1.dlyRsp.reqSrcSequId) &&
                (memcmp(v1.dlyRsp.reqSrcUuid, pOther.v1.dlyRsp.reqSrcUuid,
                    sizeof(v1.dlyRsp.reqSrcUuid)) == 0);
        }
        else if(v1.ctrlField == PTP_V1_CTRL_FIELD_FUP)
        {
            return (v1.fup.assocSeqId == pOther.v1.fup.assocSeqId) &&
                (v1.fup.preciseOriginTimestampS ==
                    pOther.v1.fup.preciseOriginTimestampS);
        }

        return (v1.dlyReqSync.originTimestampS ==
                    pOther.v1.dlyReqSync.originTimestampS) &&
               (v1.dlyReqSync.gmSequenceId ==
                    pOther.v1.dlyReqSync.gmSequenceId);
    }

    if(versionPTP == 2)
    {
        if((v2.hdr.msgType != pOther.v2.hdr.msgType) ||
            (v2.hdr.seqId != pOther.v2.hdr.seqId) ||
            (v2.hdr.domainNo != pOther.v2.hdr.domainNo) ||
            (v2.hdr.srcPortId != pOther.v2.hdr.srcPortId) ||
            (memcmp(v2.hdr.clockId, pOther.v2.hdr.clockId,
                PTP_V2_CLOCK_ID_LEN) != 0))
        {
            return false;
        }

        switch(v2.hdr.msgType)
        {
            case PTP_V2_MSG_TYPE_SYNC:
            return v2.sync.originTimestampS == pOther.v2.sync.originTimestampS;

            case PTP_V2_MSG_TYPE_FUP:
            return v2.fup.preciseOriginTimestampS ==
                pOther.v2.fup.preciseOriginTimestampS;

            case PTP_V2_MSG_TYPE_PDLY_RSP:
            return (v2.pDlyRsp.requestRcptTimestampS ==
                        pOther.v2.pDlyRsp.requestRcptTimestampS) &&
                   (memcmp(v2.pDlyRsp.requestingPortId,
                        pOther.v2.pDlyRsp.requestingPortId,
                        sizeof(v2.pDlyRsp.requestingPortId)) == 0);

            case PTP_V2_MSG_TYPE_PDLY_RSP_FUP:
            return (v2.pDlyRspFup.responseOriginTimestampS ==
                        pOther.v2.pDlyRspFup.responseOriginTimestampS) &&
                   (memcmp(v2.pDlyRspFup.requestingPortId,
                        pOther.v2.pDlyRspFup.requestingPortId,
                        sizeof(v2.pDlyRspFup.requestingPortId)) == 0);

            case PTP_V2_MSG_TYPE_ANNOUNCE:
            return (memcmp(v2.announce.gmClockIdentity,
                        pOther.v2.announce.gmClockIdentity,
                        PTP_V2_CLOCK_ID_LEN) == 0) &&
                   (v2.announce.locStepsRemoved ==
                        pOther.v2.announce.locStepsRemoved);

            default:
            return true;
        }
    }

    return false;
}

Status_t PTPParser::ParseV1(const uint8_t * const pPacket, 
    uint32_t packetLenBytes)
{
    uint32_t offset = 0;

    //The common v1 header occupies 40 bytes.
    if(!NEED(pPacket, packetLenBytes, offset, 40))
    {
        return STATUS_ERROR;
    }

    v1.versionPTP = PACK_U16_ARR(pPacket, offset);
    offset += 2;
    v1.versionNet = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    strncpy(v1.subdomain, (const char *)&pPacket[offset],
        sizeof(v1.subdomain) - 1);
    v1.subdomain[sizeof(v1.subdomain) - 1] = '\0';
    offset += 16;

    v1.msgType = (PTPv1MsgType)pPacket[offset++];
    v1.srcCommTech = pPacket[offset++];

    if(!NEED(pPacket, packetLenBytes, offset, 6))
    {
        return STATUS_ERROR;
    }
    memcpy(v1.srcUuid, &pPacket[offset], 6);
    offset += 6;

    if(!NEED(pPacket, packetLenBytes, offset, 4))
    {
        return STATUS_ERROR;
    }
    v1.srcPortId = PACK_U16_ARR(pPacket, offset);
    offset += 2;
    v1.seqId = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    if(!NEED(pPacket, packetLenBytes, offset, 4))
    {
        return STATUS_ERROR;
    }
    v1.ctrlField = (PTPv1CtrlFieldType)pPacket[offset++];
    //skip byte
    offset++;
    v1.flags = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    //skip 4 B
    if(!NEED(pPacket, packetLenBytes, offset, 4))
    {
        return STATUS_ERROR;
    }
    offset += 4;

    //sync or delay req
    if(v1.msgType == PTP_V1_MSG_TYPE_EVENT)
    {
        if((v1.ctrlField == PTP_V1_CTRL_FIELD_SYNC) ||
            (v1.ctrlField == PTP_V1_CTRL_FIELD_DLY_REQ))
        {
            if(!NEED(pPacket, packetLenBytes, offset, 8))
            {
                return STATUS_ERROR;
            }
            uint32_t sec = PACK_U32_ARR(pPacket, offset);
            offset += 4;
            uint32_t ns = PACK_U32_ARR(pPacket, offset);
            offset += 4;

            v1.dlyReqSync.originTimestampS = 
                (double)sec + ((double)ns / 1000000000.0);

            if(!NEED(pPacket, packetLenBytes, offset, 4))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.epochNumber = PACK_U16_ARR(pPacket, offset);
            offset += 2;
            v1.dlyReqSync.currentUTCOffset = PACK_U16_ARR(pPacket, offset);
            offset += 2;

            //skip byte
            if(!NEED(pPacket, packetLenBytes, offset, 1))
            {
                return STATUS_ERROR;
            }
            offset++;

            if(!NEED(pPacket, packetLenBytes, offset, 8))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.gmCommTech = pPacket[offset++];
            memcpy(v1.dlyReqSync.gmUuid, &pPacket[offset], 6);
            offset += 6;
            v1.dlyReqSync.gmPortId = PACK_U16_ARR(pPacket, offset);
            offset += 2;

            if(!NEED(pPacket, packetLenBytes, offset, 2))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.gmSequenceId = PACK_U16_ARR(pPacket, offset);
            offset += 2;

            //skip 3 B
            if(!NEED(pPacket, packetLenBytes, offset, 4))
            {
                return STATUS_ERROR;
            }
            offset += 3;
            v1.dlyReqSync.gmClockStratum = pPacket[offset++];

            if(!NEED(pPacket, packetLenBytes, offset, 4))
            {
                return STATUS_ERROR;
            }
            memcpy(v1.dlyReqSync.gmClockId, &pPacket[offset], 4);
            offset += 4;

            //skip 2 B
            if(!NEED(pPacket, packetLenBytes, offset, 4))
            {
                return STATUS_ERROR;
            }
            offset += 2;
            v1.dlyReqSync.gmClockVariance =
                (int16_t)PACK_U16_ARR(pPacket, offset);
            offset += 2;

            //skip 1 B
            if(!NEED(pPacket, packetLenBytes, offset, 3))
            {
                return STATUS_ERROR;
            }
            offset++;
            v1.dlyReqSync.gmPreferred = pPacket[offset++];
            //skip 1 B
            offset++;

            if(!NEED(pPacket, packetLenBytes, offset, 6))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.gmIsBoundaryClock = pPacket[offset++];
            //skip 3 B
            offset += 3;
            v1.dlyReqSync.syncInterval = pPacket[offset++];
            //skip 2 B
            offset += 2;

            if(!NEED(pPacket, packetLenBytes, offset, 9))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.locClockVariance =
                (int16_t)PACK_U16_ARR(pPacket, offset);
            offset += 2;
            //skip 2 B
            offset += 2;
            v1.dlyReqSync.locStepsRemoved = PACK_U16_ARR(pPacket, offset);
            offset += 2;
            //skip 3 B
            offset += 3;

            if(!NEED(pPacket, packetLenBytes, offset, 5))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.locClockStratum = pPacket[offset++];
            memcpy(v1.dlyReqSync.locClockId, &pPacket[offset], 4);
            offset += 4;

            if(!NEED(pPacket, packetLenBytes, offset, 8))
            {
                return STATUS_ERROR;
            }
            //skip byte
            offset++;
            v1.dlyReqSync.parentCommTech = pPacket[offset++];
            memcpy(v1.dlyReqSync.parentUuid, &pPacket[offset], 6);
            offset += 6;

            if(!NEED(pPacket, packetLenBytes, offset, 6))
            {
                return STATUS_ERROR;
            }
            //skip 2 B
            offset += 2;
            v1.dlyReqSync.parentPortField = PACK_U16_ARR(pPacket, offset);
            offset += 2;
            //skip 2 B
            offset += 2;

            if(!NEED(pPacket, packetLenBytes, offset, 9))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.estimatedMasterVariance =
                (int16_t)PACK_U16_ARR(pPacket, offset);
            offset += 2;
            v1.dlyReqSync.estimatedMasterDrift = PACK_U32_ARR(pPacket, offset);
            offset += 4;
            //skip 3 B
            offset += 3;

            if(!NEED(pPacket, packetLenBytes, offset, 1))
            {
                return STATUS_ERROR;
            }
            v1.dlyReqSync.utcReasonable = pPacket[offset++];

            isValid = true;
            return STATUS_OK;
        }
        else
        {
            return STATUS_ERROR;
        }
    }
    else
    {
        //General msg
        if(v1.ctrlField == PTP_V1_CTRL_FIELD_FUP)
        {
            if(!NEED(pPacket, packetLenBytes, offset, 12))
            {
                return STATUS_ERROR;
            }
            //skip 2 B
            offset += 2;
            v1.fup.assocSeqId = PACK_U16_ARR(pPacket, offset);
            offset += 2;

            uint32_t sec = PACK_U32_ARR(pPacket, offset);
            offset += 4;
            uint32_t ns = PACK_U32_ARR(pPacket, offset);
            offset += 4;

            v1.fup.preciseOriginTimestampS = 
                (double)sec + ((double)ns / 1000000000.0);

            isValid = true;
            return STATUS_OK;
        }
        else if(v1.ctrlField == PTP_V1_CTRL_FIELD_DLY_RSP)
        {
            if(!NEED(pPacket, packetLenBytes, offset, 8))
            {
                return STATUS_ERROR;
            }
            uint32_t sec = PACK_U32_ARR(pPacket, offset);
            offset += 4;
            uint32_t ns = PACK_U32_ARR(pPacket, offset);
            offset += 4;

            v1.dlyRsp.dlyRcptTimestampS = 
                (double)sec + ((double)ns / 1000000000.0);

            if(!NEED(pPacket, packetLenBytes, offset, 2))
            {
                return STATUS_ERROR;
            }
            //skip 1B
            offset++;
            v1.dlyRsp.reqSrcCommTech = pPacket[offset++];

            if(!NEED(pPacket, packetLenBytes, offset, 6))
            {
                return STATUS_ERROR;
            }
            memcpy(v1.dlyRsp.reqSrcUuid, &pPacket[offset], 6);
            offset += 6;

            if(!NEED(pPacket, packetLenBytes, offset, 4))
            {
                return STATUS_ERROR;
            }
            v1.dlyRsp.reqSrcPortId = PACK_U16_ARR(pPacket, offset);
            offset += 2;
            v1.dlyRsp.reqSrcSequId = PACK_U16_ARR(pPacket, offset);
            offset += 2;

            isValid = true;
            return STATUS_OK;
        }
        else
        {
            return STATUS_ERROR;
        }
    }

    return STATUS_ERROR;
}


Status_t PTPParser::ParseV2(const uint8_t * const pPacket, 
    uint32_t packetLenBytes)
{
    //Make sure packet is at least long enough for the v2 header
    if(!NEED(pPacket, packetLenBytes, 0, 34))
    {
        return STATUS_ERROR;
    }

    uint32_t offset = 0;
    v2.hdr.majorSdoId = pPacket[offset]>>4;
    v2.hdr.msgType = (PTPv2MsgType)(pPacket[offset] & 0x0f);
    offset++;

    v2.hdr.minorVersionPTP = pPacket[offset]>>4;
    v2.hdr.versionPTP = pPacket[offset] & 0x0f;
    offset++;

    v2.hdr.msgLen = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    v2.hdr.domainNo = pPacket[offset++];

    v2.hdr.minorSdoId = pPacket[offset++];

    v2.hdr.flags = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    uint64_t correctionField = (uint64_t)(PACK_U16_ARR(pPacket, offset)) << 32u;
    offset += 2;
    correctionField += (uint64_t)PACK_U32_ARR(pPacket, offset);
    offset += 4;
    uint16_t subNS = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    //correctionField is a signed 48-bit fixed-point value with a 16-bit
    //fraction. Sign-extend bit 47 before converting the integer nanoseconds.
    if((correctionField & (1ull << 47)) != 0)
    {
        correctionField |= 0xFFFF000000000000ull;
    }
    int64_t correctionFieldNS = (int64_t)correctionField;

    v2.hdr.correctionFieldNS = (double)correctionFieldNS +
        ((double)subNS / (double)(1<<16));

    v2.hdr.msgTypeSpecific = PACK_U32_ARR(pPacket, offset);
    offset += 4;

    memcpy(v2.hdr.clockId, &pPacket[offset], PTP_V2_CLOCK_ID_LEN);
    offset += PTP_V2_CLOCK_ID_LEN;

    v2.hdr.srcPortId = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    v2.hdr.seqId = PACK_U16_ARR(pPacket, offset);
    offset += 2;

    v2.hdr.ctrlField = pPacket[offset++];

    v2.hdr.logMsgPeriod = pPacket[offset++];

    //end of header

    //Use the message length from the header when it is consistent with the
    //number of captured bytes so that truncated frames are rejected.
    uint32_t pktLen = packetLenBytes;
    if((v2.hdr.msgLen >= 34) && (v2.hdr.msgLen < pktLen))
    {
        pktLen = v2.hdr.msgLen;
    }

    if(v2.hdr.msgType == PTP_V2_MSG_TYPE_ANNOUNCE)
    {
        if(pktLen < 64)
        {
            return STATUS_ERROR;
        }

        //reserved
        if(!NEED(pPacket, pktLen, offset, 12))
        {
            return STATUS_ERROR;
        }
        offset += 10;

        v2.announce.originCurrentUTCOffset = PACK_U16_ARR(pPacket, offset);
        offset += 2;

        //skip 1 B reserved
        offset++;

        if(!NEED(pPacket, pktLen, offset, 7))
        {
            return STATUS_ERROR;
        }
        v2.announce.priority1 = pPacket[offset++];
        v2.announce.gmClockClass = pPacket[offset++];
        v2.announce.gmClockAccuracy = pPacket[offset++];
        v2.announce.gmClockVariance = (int16_t)PACK_U16_ARR(pPacket, offset);
        offset += 2;
        v2.announce.priority2 = pPacket[offset++];

        if(!NEED(pPacket, pktLen, offset, PTP_V2_CLOCK_ID_LEN + 2 + 1))
        {
            return STATUS_ERROR;
        }
        memcpy(v2.announce.gmClockIdentity, &pPacket[offset], PTP_V2_CLOCK_ID_LEN);
        offset += PTP_V2_CLOCK_ID_LEN;

        v2.announce.locStepsRemoved = PACK_U16_ARR(pPacket, offset);
        offset += 2;

        v2.announce.timeSource = (PTPv2TimeSource)pPacket[offset++];

        if((offset + 4) <= pktLen)
        {
            //Parse path trace TLV
            v2.announce.tlvType = PACK_U16_ARR(pPacket, offset);
            offset += 2;
            v2.announce.tlvLength = PACK_U16_ARR(pPacket, offset);
            offset += 2;

            if(((uint64_t)offset + v2.announce.tlvLength) > pktLen)
            {
                return STATUS_ERROR;
            }

            for(uint32_t i = 0; (i < (v2.announce.tlvLength / 8)) &&
                    (i < (sizeof(v2.announce.pathTrace) /
                        sizeof(v2.announce.pathTrace[0]))); i++)
            {
                memcpy(v2.announce.pathTrace[i], &pPacket[offset],
                    PTP_V2_CLOCK_ID_LEN);
                offset += PTP_V2_CLOCK_ID_LEN;
            }
        }

        isValid = true;
        return STATUS_OK;
    }
    else if(v2.hdr.msgType == PTP_V2_MSG_TYPE_SIGNALING)
    {
        // targetPortIdentity - 8B
        // message interval request TLV, gPTP-capable TLV, or
        //gPTP-capable message interval request TLV - 16 B

        isValid = true;
        return STATUS_OK;
    }
    else if(v2.hdr.msgType == PTP_V2_MSG_TYPE_SYNC)
    {
        //Header (34 B) + originTimestamp (10 B)
        if(!NEED(pPacket, pktLen, 0, 44))
        {
            return STATUS_ERROR;
        }

        //These following 10 bytes are reserved announce messages
        uint64_t sec = (uint64_t)PACK_U16_ARR(pPacket, offset) << 32;
        offset += 2;
        sec += PACK_U32_ARR(pPacket, offset);
        offset += 4;
        uint32_t ns32 = PACK_U32_ARR(pPacket, offset);
        offset += 4;
        v2.sync.originTimestampS = (double)sec + ((double)ns32 / 1000000000.0);

        //todo follow_up tlv
        isValid = true;
        return STATUS_OK;
    }
    else if(v2.hdr.msgType == PTP_V2_MSG_TYPE_PDLY_REQ)
    {
        isValid = true;
        return STATUS_OK;
    }
    else if(v2.hdr.msgType == PTP_V2_MSG_TYPE_PDLY_RSP)
    {
        //Header (34 B) + requestReceiptTimestamp (10 B) + requestingPortIdentity (10 B)
        if(!NEED(pPacket, pktLen, 0, 54))
        {
            return STATUS_ERROR;
        }

        uint64_t sec = (uint64_t)PACK_U16_ARR(pPacket, offset) << 32;
        offset += 2;
        sec += PACK_U32_ARR(pPacket, offset);
        offset += 4;
        uint32_t ns32 = PACK_U32_ARR(pPacket, offset);
        offset += 4;
        v2.pDlyRsp.requestRcptTimestampS = (double)sec + ((double)ns32 / 1000000000.0);
        if(!NEED(pPacket, pktLen, offset, 10))
        {
            return STATUS_ERROR;
        }
        memcpy(v2.pDlyRsp.requestingPortId, &pPacket[offset], 10);
        offset += 10;

        isValid = true;
        return STATUS_OK;
    }
    else if(v2.hdr.msgType == PTP_V2_MSG_TYPE_FUP)
    {
        //Header (34 B) + preciseOriginTimestamp (10 B)
        if(!NEED(pPacket, pktLen, 0, 44))
        {
            return STATUS_ERROR;
        }

        uint64_t sec = (uint64_t)PACK_U16_ARR(pPacket, offset) << 32;
        offset += 2;
        sec += PACK_U32_ARR(pPacket, offset);
        offset += 4;
        uint32_t ns32 = PACK_U32_ARR(pPacket, offset);
        offset += 4;
        v2.fup.preciseOriginTimestampS = (double)sec + ((double)ns32 / 1000000000.0);

        //todo follow_up tlv
        isValid = true;
        return STATUS_OK;
    }
    else if(v2.hdr.msgType == PTP_V2_MSG_TYPE_PDLY_RSP_FUP)
    {
        //Header (34 B) + responseOriginTimestamp (10 B) + requestingPortIdentity (10 B)
        if(!NEED(pPacket, pktLen, 0, 54))
        {
            return STATUS_ERROR;
        }

        uint64_t sec = (uint64_t)PACK_U16_ARR(pPacket, offset) << 32;
        offset += 2;
        sec += PACK_U32_ARR(pPacket, offset);
        offset += 4;
        uint32_t ns32 = PACK_U32_ARR(pPacket, offset);
        offset += 4;
        v2.pDlyRspFup.responseOriginTimestampS = (double)sec + ((double)ns32 / 1000000000.0);
        if(!NEED(pPacket, pktLen, offset, 10))
        {
            return STATUS_ERROR;
        }
        memcpy(v2.pDlyRspFup.requestingPortId, &pPacket[offset], 10);
        offset += 10;
        isValid = true;
        return STATUS_OK;
    }
    else
    {
        return STATUS_ERROR;
    }
    return STATUS_ERROR;
}

Status_t PTPParser::Parse(const uint8_t * const pPacket, 
    uint32_t packetLenBytes) 
{
    Status_t retval = STATUS_ERROR;

    Clear();

    if(!NEED(pPacket, packetLenBytes, 0, 2))
    {
        return STATUS_ERROR;
    }

    versionPTP = pPacket[1] & 0x0F;

    if(versionPTP == 1)
    {
        retval = ParseV1(pPacket, packetLenBytes);
    }
    else if(versionPTP == 2)
    {
        retval = ParseV2(pPacket, packetLenBytes);
    }
    else
    {
        retval = STATUS_ERROR; 
    }
    return retval;
}

std::string PTPParser::ToString(void)
{
    std::stringstream ss;

    ss.setf(std::ios::fixed);
    ss.precision(8);

    if(versionPTP == 1)
    {
        ss << "1588v1 Message:" << std::endl;
        ss << "\tversionPTP: " << std::dec << v1.versionPTP << std::endl;
        ss << "\tversionNet: " << std::dec << v1.versionNet << std::endl;
        ss << "\tsubdomain:  " << std::string(v1.subdomain) << std::endl;
        ss << "\tmessageType: " << PTPv1MsgTypeToStr(v1.msgType) << std::endl;

        ss << "\tsrcCommTech: " << std::dec << (unsigned)v1.srcCommTech << std::endl;

        ss << "DECODE NOT YET COMPLETED - WIP" << std::endl;
    }
    else if(versionPTP == 2)
    {
        ss << "1588v2 Message:" << std::endl;
        ss << "\tmajorSdoId:        " << std::dec << (unsigned)v2.hdr.majorSdoId << std::endl;
        ss << "\tmsgType:           " << PTPv2MessageTypeToStr(v2.hdr.msgType) << std::endl;
        ss << "\tminorVersionPTP:   " << std::dec << (unsigned)v2.hdr.minorVersionPTP << std::endl;
        ss << "\tversionPTP:        " << std::dec << (unsigned)v2.hdr.versionPTP << std::endl;
        ss << "\tmsgLen:            " << std::dec << v2.hdr.msgLen << std::endl;
        ss << "\tdomainNo:          " << std::dec << (unsigned)v2.hdr.domainNo << std::endl;
        ss << "\tminorSdoId:        " << std::dec << (unsigned)v2.hdr.minorSdoId << std::endl;
        ss << "\tflags:             0x" << std::hex << v2.hdr.flags << std::endl;
        ss << "\tcorrectionFieldNS: " << std::dec << v2.hdr.correctionFieldNS << std::endl;
        ss << "\tmsgTypeSpecific:   " << std::dec << v2.hdr.msgTypeSpecific << std::endl;
        ss << "\tclockId:           " << BufferToHexStr(v2.hdr.clockId,8) << std::endl;
        ss << "\tsrcPortId:         " << std::dec << v2.hdr.srcPortId << std::endl;
        ss << "\tseqId:             " << std::dec << v2.hdr.seqId << std::endl;
        ss << "\tctrlField:         0x" << std::hex << (unsigned)v2.hdr.ctrlField << std::endl;
        ss << "\tlogMsgPeriod:      " << std::dec << (int)v2.hdr.logMsgPeriod << std::endl;

        switch(v2.hdr.msgType)
        {
            case PTP_V2_MSG_TYPE_SYNC:
            ss << "\toriginTimestampS: " << std::dec << v2.sync.originTimestampS << std::endl;
            break;

            case PTP_V2_MSG_TYPE_FUP:
            ss << "\tpreciseOriginTimestampS: " << std::dec << v2.fup.preciseOriginTimestampS << std::endl;
            break;
            case PTP_V2_MSG_TYPE_PDLY_RSP:
            ss << "\trequestRcptTimestampS: " << std::dec << v2.pDlyRsp.requestRcptTimestampS << std::endl;
            ss << "\trequestingPortId:      " << BufferToHexStr(v2.pDlyRsp.requestingPortId,10) << std::endl;
            break;
            case PTP_V2_MSG_TYPE_PDLY_RSP_FUP:
            ss << "\trequestRcptTimestampS: " << std::dec << v2.pDlyRspFup.responseOriginTimestampS << std::endl;
            ss << "\trequestingPortId:      " << BufferToHexStr(v2.pDlyRspFup.requestingPortId,10) << std::endl;
            break;

            case PTP_V2_MSG_TYPE_ANNOUNCE:
            ss << "\toriginCurrentUTCOffset: " << std::dec << v2.announce.originCurrentUTCOffset << std::endl;
            ss << "\tpriority1:              " << std::dec << (unsigned)v2.announce.priority1 << std::endl;
            ss << "\tgmClockClass:           " << std::dec << (unsigned)v2.announce.gmClockClass << std::endl;
            ss << "\tgmClockAccuracy:        " << std::dec << (unsigned)v2.announce.gmClockAccuracy << std::endl;
            ss << "\tgmClockVariance:        " << std::dec << v2.announce.gmClockVariance << std::endl;
            ss << "\tpriority2:              " << std::dec << (unsigned)v2.announce.priority2 << std::endl;
            ss << "\tgmClockIdentity:        " << BufferToHexStr(v2.announce.gmClockIdentity,8) << std::endl;
            ss << "\tlocStepsRemoved:        " << std::dec << v2.announce.locStepsRemoved << std::endl;
            ss << "\ttimeSource:             " << std::dec << v2.announce.timeSource << std::endl;
            ss << "\ttlvType:                " << std::dec << v2.announce.tlvType << std::endl;
            ss << "\ttlvLength:              " << std::dec << v2.announce.tlvLength << std::endl;
            ss << "\tTLV decode not yet implemented" << std::endl;
            break;

            default:
            break;
        }

    }
    
    return ss.str();
}

