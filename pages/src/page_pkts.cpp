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

#include "draw_common.h"
#include "page_pkts.h"
#include "data.h"
#include "port.h"
#include <cstdio>

#define PAGE_PKTS_COL_LIST_START (COL_S + COL_S_WIDTH + COL_GAP)

#define PAGE_PKTS_COL_LIST_WIDTH 20

#define PAGE_PKTS_COL_FIELD_START PAGE_PKTS_COL_LIST_START + PAGE_PKTS_COL_LIST_WIDTH + COL_GAP
#define PAGE_PKTS_COL_FIELD_WIDTH 24
#define PAGE_PKTS_COL_VALUE_START PAGE_PKTS_COL_FIELD_START + PAGE_PKTS_COL_FIELD_WIDTH + COL_GAP
#define PAGE_PKTS_COL_VALUE_WIDTH 18

#define PAGE_PKTS_COL_HEX_START 22

#define DATA_ROW_START 3

#define PKT_VIEW_START (DATA_ROW_START)
#define PKT_VIEW_ROWS (GetInputRow()-PKT_VIEW_START-1)





static Status_t inputName(PktDef &def)
{
    char tmpStr[32];
    Status_t retval = InputStr("Rename pkt def: ", tmpStr, 32);
    if(retval == STATUS_OK)
    {
        def.name = std::string(tmpStr);
    }
    return retval;
}
static Status_t inputDstMac(PktDef &def)
{
    return InputMACAddress("Dst MAC address: ", def.def.ethHdr.dstMac);
}
static Status_t inputSrcMac(PktDef &def)
{
    return InputMACAddress("Src MAC address: ", def.def.ethHdr.srcMac);
}
static Status_t inputFrameType(PktDef &def)
{
    uint8_t selection = (uint8_t)def.def.GetFrameType() + 1;
    Status_t retval = InputU8(
        "Frame type [1=Raw Ethernet, 2=Raw IPv4, 3=UDP/IPv4]: ",
        &selection, 1, FRAME_TYPE_COUNT);
    if(retval != STATUS_OK)
    {
        return retval;
    }

    def.def.SetFrameType((FrameType_t)(selection - 1));

    // Header overhead differs per frame type, so keep the total frame length
    // within the valid range for the newly selected layout.
    def.def.pktLenB = MIN(MAX(def.def.pktLenB, def.def.GetPktMinLen()),
        def.def.GetPktMaxLen());
    def.def.PktLenToPayloadLen();
    return STATUS_OK;
}
static Status_t inputIPv4Protocol(PktDef &def)
{
    uint8_t protocol = def.def.ipHdr.protocol;
    Status_t retval = InputU8("IPv4 protocol [0-255]: ", &protocol, 0, 255);
    if(retval != STATUS_OK)
    {
        return retval;
    }

    // In raw-payload mode UDP/TCP would require an additional header.
    if(def.def.isIPv4RawPayload &&
        ((protocol == IP_PROTOCOL_UDP) || (protocol == IP_PROTOCOL_TCP)))
    {
        return STATUS_ERROR;
    }
    def.def.ipHdr.protocol = protocol;
    return STATUS_OK;
}
static Status_t inputVlanTagged(PktDef &def)
{
    def.def.ethHdr.isCTagged = !def.def.ethHdr.isCTagged;
    return STATUS_OK;
}
static Status_t inputVID(PktDef &def)
{
    return InputU16("Enter VID [0-4095]: ", &def.def.ethHdr.vid, 0, 4095);
}
static Status_t inputDSCP(PktDef &def)
{
    return InputU8("Enter DSCP (ToS) [0-63]: ", &def.def.ipHdr.DSCP, 0, 63);
}
static Status_t inputECN(PktDef &def)
{
    return InputU8("Enter ECN [0-3]: ", &def.def.ipHdr.ECN, 0, 3);
}

static Status_t inputPCP(PktDef &def)
{
    return InputU8("Enter PCP [0-7]: ", &def.def.ethHdr.pcp, 0, 7);
}
static Status_t inputDstIp(PktDef &def)
{
    Status_t retval = InputIPv4Address("Dst IPv4 address: ", def.def.ipHdr.dstAddress);
    if(retval == STATUS_OK)
    {
        if(def.def.ipHdr.dstAddress.IsMulticast())
        {
            def.def.ethHdr.dstMac = def.def.ipHdr.dstAddress.ToMulticastMac();
        }
    }
    return retval;
}
static Status_t inputSrcIp(PktDef &def)
{
    return InputIPv4Address("Src IPv4 address: ", def.def.ipHdr.srcAddress);
}
static Status_t inputDstUdpPort(PktDef &def)
{
    return InputU16("Dst UDP port: ", &def.def.udpHdr.dstPort, 0, UINT16_MAX);
}
static Status_t inputSrcUdpPort(PktDef &def)
{
    return InputU16("Src UDP port: ", &def.def.udpHdr.srcPort, 0, UINT16_MAX);
}
static Status_t inputPktLenB(PktDef &def)
{
    char tmpStr[32];
    sprintf(tmpStr, "Pkt len (B) [%u-%u]: ",
        def.def.GetPktMinLen(), def.def.GetPktMaxLen());

    Status_t retval = InputU32(tmpStr, &def.def.pktLenB, 
        def.def.GetPktMinLen(), def.def.GetPktMaxLen());
    if(retval == STATUS_OK)
    {
        def.def.PktLenToPayloadLen();
    }
    return retval;
}
static Status_t inputPayLenB(PktDef &def)
{
    char tmpStr[32];
    sprintf(tmpStr, "Payload len (B) [%u-%u]: ", def.def.GetPayloadMinLen(), 
        def.def.GetPayloadMaxLen());
    Status_t retval = InputU32(tmpStr, &def.def.payloadLen,
        def.def.GetPayloadMinLen(), def.def.GetPayloadMaxLen());
    if(retval == STATUS_OK)
    {
        def.def.PayloadLenToPktLen();
    }
    return retval;
}
static Status_t inputPeriodUs(PktDef &def)
{
    // 0 disables the sleep and transmits at maximum rate.
    return InputU32("Period (us) [0=no sleep]: ", &def.periodUS, 0, 10000000u);
}
static Status_t inputNoThreads(PktDef &def)
{
    char prompt[64];
    snprintf(prompt, sizeof(prompt), "No threads [1-%u]: ", MaxTxThreads());
    return InputU32(prompt, &def.noThreads, 1, MaxTxThreads());
}
static Status_t inputRTagged(PktDef &def)
{
    def.def.ethHdr.isRTagged = ! def.def.ethHdr.isRTagged;
    return STATUS_OK;
}

static std::string displayName(const PktDef &def)
{
    return def.name;
}
static std::string displayDstMac(const PktDef &def)
{
    return def.def.ethHdr.dstMac.ToString();
}
static std::string displaySrcMac(const PktDef &def)
{
    return def.def.ethHdr.srcMac.ToString();
}
static std::string displayFrameType(const PktDef &def)
{
    switch(def.def.GetFrameType())
    {
        case FRAME_TYPE_RAW_ETHERNET:
            return "Raw Ethernet";
        case FRAME_TYPE_RAW_IPV4:
            return "Raw IPv4";
        case FRAME_TYPE_UDP_IPV4:
            return "UDP/IPv4";
        default:
            return "unknown";
    }
}
static std::string displayRTagged(const PktDef &def)
{
    return (def.def.ethHdr.isRTagged)? "true" : "false";
}
static std::string displayVlanTagged(const PktDef &def)
{
    return (def.def.ethHdr.isCTagged)? "true" : "false";
}
static std::string displayVID(const PktDef &def)
{
    return std::to_string(def.def.ethHdr.vid);
}
static std::string displayPCP(const PktDef &def)
{
    return std::to_string(def.def.ethHdr.pcp);
}
static std::string displaySrcIp(const PktDef &def)
{
    return def.def.ipHdr.srcAddress.ToString();
}
static std::string displayDstIp(const PktDef &def)
{
    return def.def.ipHdr.dstAddress.ToString();
}
static std::string displayIPv4Protocol(const PktDef &def)
{
    return IPProtoToStr(def.def.ipHdr.protocol);
}
static std::string displayDSCP(const PktDef &def)
{
    return std::to_string(def.def.ipHdr.DSCP);
}
static std::string displayECN(const PktDef &def)
{
    return std::to_string(def.def.ipHdr.ECN);
}
static std::string displaySrcUdpPort(const PktDef &def)
{
    return std::to_string(def.def.udpHdr.srcPort);
}
static std::string displayDstUdpPort(const PktDef &def)
{
    return std::to_string(def.def.udpHdr.dstPort);
}
static std::string displayPktLenB(const PktDef &def)
{
    return std::to_string(def.def.pktLenB);
}
static std::string displayPayLenB(const PktDef &def)
{
    return std::to_string(def.def.payloadLen);
}
static std::string displayPeriodUS(const PktDef &def)
{
    return std::to_string(def.periodUS);
}
static std::string displayNoThreads(const PktDef &def)
{
    return std::to_string(def.noThreads);
}


PagePkts::PagePkts(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) :
    PageBase(pWin, rows, cols, data, "Pkts")
{
    m_pktView = PacketViewEdit;
    m_hexViewRowStartOffset = 0;
    m_pktDataRows = 0;

    auto addCommonFields = [this](std::vector<FieldConfig_s> &fields)
    {
        fields.push_back({"Frame type", &inputFrameType, &displayFrameType});
        fields.push_back({"Name", &inputName, &displayName});
        fields.push_back({"Dst MAC address", &inputDstMac, &displayDstMac});
        fields.push_back({"Src MAC address", &inputSrcMac, &displaySrcMac});
        fields.push_back({"R-tagged", &inputRTagged, &displayRTagged});
        fields.push_back({"VLAN-tagged", &inputVlanTagged, &displayVlanTagged});
        fields.push_back({"VLAN ID", &inputVID, &displayVID});
        fields.push_back({"PCP [0-7]", &inputPCP, &displayPCP});
        fields.push_back({"Packet len (B)", &inputPktLenB, &displayPktLenB});
        fields.push_back({"Payload len (B)", &inputPayLenB, &displayPayLenB});
        fields.push_back({"Period (us)", &inputPeriodUs, &displayPeriodUS});
        fields.push_back({"No. threads", &inputNoThreads, &displayNoThreads});
    };

    // Raw Ethernet: only Ethernet and payload framing options.
    addCommonFields(m_fields[FRAME_TYPE_RAW_ETHERNET]);

    // Raw IPv4: IPv4 addresses, protocol and DSCP/ECN, but no UDP ports.
    addCommonFields(m_fields[FRAME_TYPE_RAW_IPV4]);
    m_fields[FRAME_TYPE_RAW_IPV4].push_back({"Src IPv4 address", &inputSrcIp, &displaySrcIp});
    m_fields[FRAME_TYPE_RAW_IPV4].push_back({"Dst IPv4 address", &inputDstIp, &displayDstIp});
    m_fields[FRAME_TYPE_RAW_IPV4].push_back({"IPv4 protocol", &inputIPv4Protocol, &displayIPv4Protocol});
    m_fields[FRAME_TYPE_RAW_IPV4].push_back({"DSCP (ToS) [0-63]", &inputDSCP, &displayDSCP});
    m_fields[FRAME_TYPE_RAW_IPV4].push_back({"ECN [0-3]", &inputECN, &displayECN});

    // UDP/IPv4: full IPv4 and UDP configuration.
    addCommonFields(m_fields[FRAME_TYPE_UDP_IPV4]);
    m_fields[FRAME_TYPE_UDP_IPV4].push_back({"Src IPv4 address", &inputSrcIp, &displaySrcIp});
    m_fields[FRAME_TYPE_UDP_IPV4].push_back({"Dst IPv4 address", &inputDstIp, &displayDstIp});
    m_fields[FRAME_TYPE_UDP_IPV4].push_back({"Src UDP port", &inputSrcUdpPort, &displaySrcUdpPort});
    m_fields[FRAME_TYPE_UDP_IPV4].push_back({"Dst UDP port", &inputDstUdpPort, &displayDstUdpPort});
    m_fields[FRAME_TYPE_UDP_IPV4].push_back({"DSCP (ToS) [0-63]", &inputDSCP, &displayDSCP});
    m_fields[FRAME_TYPE_UDP_IPV4].push_back({"ECN [0-3]", &inputECN, &displayECN});
}


void PagePkts::DrawHeaders()
{
    int row = HEADER_ROW_START;

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);

    mvwprintw(m_pWin, row, PAGE_PKTS_COL_LIST_START, "%-*s", PAGE_PKTS_COL_LIST_WIDTH, "Packet List");
    mvwhline(m_pWin, row+1, PAGE_PKTS_COL_LIST_START, 0, PAGE_PKTS_COL_LIST_WIDTH);

    if(m_pktView == PacketViewEdit)
    {
        mvwprintw(m_pWin, row, PAGE_PKTS_COL_FIELD_START, "%-*s", PAGE_PKTS_COL_FIELD_WIDTH, "Fields");
        mvwhline(m_pWin, row+1, PAGE_PKTS_COL_FIELD_START, 0, PAGE_PKTS_COL_FIELD_WIDTH);
        mvwprintw(m_pWin, row, PAGE_PKTS_COL_VALUE_START, "%-*s", PAGE_PKTS_COL_VALUE_WIDTH, "Values");
        mvwhline(m_pWin, row+1, PAGE_PKTS_COL_VALUE_START, 0, PAGE_PKTS_COL_VALUE_WIDTH);
    }

    else if(m_pktView == PacketViewHex)
    {

        mvwprintw(m_pWin, row, PAGE_PKTS_COL_HEX_START, "%-*s",  m_pageCols-PAGE_PKTS_COL_LIST_WIDTH-COL_GAP, "Hex View");
        mvwhline(m_pWin, row+1, PAGE_PKTS_COL_HEX_START, 0, m_pageCols-PAGE_PKTS_COL_LIST_WIDTH-COL_GAP);
    }
}


void PagePkts::DrawData()
{
    uint32_t row = DATA_ROW_START;

    uint32_t selectedIdx = GetConfig().PacketDefs.SelectedIdx();

    for(uint32_t i = 0; i < GetConfig().PacketDefs.size(); i++)
    {
        SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
        mvwprintw(m_pWin, row, COL_S, "%u", i);

        if(i == selectedIdx)
        {
            SetThemeColor(THEME_COLOR_SELECTED_FG, THEME_COLOR_SELECTED_BG);
        }
        else
        {
            SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
        }

        mvwprintw(m_pWin, row, PAGE_PKTS_COL_LIST_START, "%-*s", PAGE_PKTS_COL_LIST_WIDTH,
                GetConfig().PacketDefs.at(i).name.c_str());

        row++;
    }

    row = DATA_ROW_START;

    if(m_pktView == PacketViewEdit)
    {
        if(selectedIdx < GetConfig().PacketDefs.size())
        {
            PktDef &pkt = GetConfig().PacketDefs.at(selectedIdx);
            const std::vector<FieldConfig_s> &fields = GetFields(pkt);

            for(size_t i = 0; i < fields.size(); i++)
            {
                char ch = 'a' + i;

                SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
                mvwprintw(m_pWin, row, PAGE_PKTS_COL_FIELD_START, "%c. %-*s", ch,
                    PAGE_PKTS_COL_FIELD_WIDTH, fields[i].fieldName.c_str());
                
                SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
                mvwprintw(m_pWin, row, PAGE_PKTS_COL_VALUE_START, "%-*s", PAGE_PKTS_COL_VALUE_WIDTH, 
                    fields[i].displayFunc(pkt).c_str());

                row++;
            }
        }

        SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
        mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[TAB] preview/edit; [N]ew pkt def; [C]opy pkt def; [S]ave config");
    }
    else if(m_pktView == PacketViewHex)
    {
        if(selectedIdx < GetConfig().PacketDefs.size())
        {
            //Preview on a local copy so that drawing never mutates the
            //stored packet definition.
            PktParser preview = GetConfig().PacketDefs.at(selectedIdx).def;

            uint32_t overheadB = MIN(preview.GetPktOverhead(),
                (uint32_t)ETH_MAX_PKT_LEN_B);
            if(preview.pktLenB < overheadB)
            {
                preview.pktLenB = overheadB;
            }
            if(preview.pktLenB > ETH_MAX_PKT_LEN_B)
            {
                preview.pktLenB = ETH_MAX_PKT_LEN_B;
            }
            preview.payloadLen = preview.pktLenB - overheadB;

            static uint32_t seqNo = 0;
            uint8_t payload[ETH_MAX_PKT_LEN_B];
            UNPACK_U32_ARR(payload, 0, seqNo);

            for(uint32_t i = 4; (i < sizeof(payload)) && (i < preview.payloadLen); i++)
            {
                payload[i] = (uint8_t)((seqNo+i) & 0xFF);
            }
            uint32_t builtLen = preview.Build(preview.lastPacket, payload);

            if(builtLen > 0)
            {
                m_pktDataRows = HexViewRowCount(builtLen);

                DrawPacketHexView(preview, PKT_VIEW_START, PAGE_PKTS_COL_HEX_START,
                    PKT_VIEW_ROWS,
                    m_pageCols - PAGE_PKTS_COL_HEX_START,
                    m_hexViewRowStartOffset, false);
            }
            else
            {
                m_pktDataRows = 0;
            }
        }
        SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
        mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[TAB] preview/edit; Ctrl+up/down to scroll");
    }

    


}

bool PagePkts::OnKeyPress(int ch)
{
    char tmpStr[32];

    ConfigData &cfg = GetConfig();
    PktDef newDef;

    uint32_t selectedIdx = cfg.PacketDefs.SelectedIdx();
    if(selectedIdx < cfg.PacketDefs.size())
    {
        PktDef *pDef = &cfg.PacketDefs.at(selectedIdx);

        SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);

        const std::vector<FieldConfig_s> &fields = GetFields(*pDef);
        for(size_t i = 0; i < fields.size(); i++)
        {
            if(ch == (int)('a' + i))
            {
                if(STATUS_OK != fields[i].inputFunc(*pDef))
                {
                    ErrorMsg("ERROR: invalid parameter.");
                }
                return true;
            }
        }

        switch(ch)
        {
            case '\t':
            if(m_pktView==PacketViewHex)
            {
                m_pktView = PacketViewEdit;
            }
            else if(m_pktView == PacketViewEdit)
            {
                m_pktView = PacketViewHex;
            }
            else
            {
                m_pktView = PacketViewEdit;
            }
            return true;
            break;

            case 'C':
            SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
            newDef = *pDef;
            if(STATUS_OK == InputStr("Copied pkt def description: ", tmpStr, 32))
            {
                newDef.name = std::string(tmpStr);
                cfg.PacketDefs.push_back(newDef);
            }
            else
            {
                ErrorMsg("ERROR: invalid pkt description");
            }
            return true;
            break;

            case 'D':
            cfg.PacketDefs.erase(std::next(cfg.PacketDefs.begin(), selectedIdx));
            cfg.PacketDefs.ClampSelection();
            return true;
            break;

            case KEY_CTRL_UP:
            case KEY_CTRL_UP_2:
                CtrlUp();
                return true;
                break;

            case KEY_CTRL_DN:
            case KEY_CTRL_DN_2:
                CtrlDown();
                return true;
                break;

            case KEY_CTRL_HOME:
            case KEY_CTRL_HOME_2:
                CtrlHome();
                return true;
                break;

            case KEY_CTRL_END:
            case KEY_CTRL_END_2:
                CtrlEnd();
                return true;
                break;

            case KEY_CTRL_PGUP:
            case KEY_CTRL_PGUP_2:
                CtrlPageUp();
                return true;
                break;

            case KEY_CTRL_PGDN:
            case KEY_CTRL_PGDN_2:
                CtrlPageDown();
                return true;
                break;

            default:
            break;
        };
    }

    switch(ch)
    {
        case KEY_UP:
        cfg.PacketDefs.LineUp();
        return true;
        break;

        case KEY_DOWN:
        cfg.PacketDefs.LineDown();
        return true;
        break;

        case 'N':
        SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
        if(STATUS_OK == InputStr("New pkt def description: ", tmpStr, 32))
        {
            newDef.name = std::string(tmpStr);
            cfg.PacketDefs.push_back(newDef);
        }
        else
        {
            ErrorMsg("ERROR: invalid pkt description");
        }
        return true;
        break;

        default:
        break;
    };


    return false;

}



void PagePkts::CtrlUp()
{
    if(m_hexViewRowStartOffset > 0)
    {
        m_hexViewRowStartOffset--;
    }
}

void PagePkts::CtrlDown()
{
    if(m_hexViewRowStartOffset+PKT_VIEW_ROWS < m_pktDataRows)
    {
        m_hexViewRowStartOffset++;
    }
}

void PagePkts::CtrlPageUp()
{
    if(m_hexViewRowStartOffset > PKT_VIEW_ROWS)
    {
        m_hexViewRowStartOffset -= PKT_VIEW_ROWS;
    }
    else
    {
        m_hexViewRowStartOffset = 0;
    }
}

void PagePkts::CtrlPageDown()
{
    if(m_hexViewRowStartOffset + PKT_VIEW_ROWS < m_pktDataRows)
    {
        m_hexViewRowStartOffset += PKT_VIEW_ROWS;
    }
}

void PagePkts::CtrlHome()
{
    m_hexViewRowStartOffset = 0;
}

void PagePkts::CtrlEnd()
{
    if(m_pktDataRows >= PKT_VIEW_ROWS)
    {
        m_hexViewRowStartOffset = m_pktDataRows - PKT_VIEW_ROWS;
    }
    else
    {
        m_hexViewRowStartOffset = 0;
    }
}
