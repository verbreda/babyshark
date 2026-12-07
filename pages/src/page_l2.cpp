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
#include "page_l2.h"
#include "streamlist.h"
#include "data.h"
#include <string>

enum Col
{
    COL_IDX_ID = 0,
    COL_IDX_IF,
    COL_IDX_MAC,
    COL_IDX_TYPE,
    COL_IDX_VID,
    COL_IDX_PKTS,
    COL_IDX_BYTES,
    COL_IDX_BW,
    COL_IDX_PEAK_BW
};

#define COL_WIDTH_ID 2
#define COL_WIDTH_IF 2
#define COL_WIDTH_MAC (MAC_ADDRESS_STR_LEN - 1)
#define COL_WIDTH_TYPE 6
#define COL_WIDTH_VID 5
#define COL_WIDTH_PKTS 7
#define COL_WIDTH_BYTES 8
#define COL_WIDTH_BW 8
#define COL_WIDTH_PEAK_BW 8

static const std::string g_colWireHeaders1[] =
{
    "",
    "",
    "Dst MAC",
    "Type",
    "VID",
    "Packets",
    "Wire",
    "BW",
    "Peak BW"
};

static const std::string g_colDataHeaders1[] =
{
    "",
    "",
    "Dst MAC",
    "Type",
    "VID",
    "Packets",
    "Data",
    "BW",
    "Peak BW"
};


static const std::string  g_colHeaders2[] =
{
    "Id",
    "IF",
    "Src MAC",
    "RSeq",
    "PCP",
    "no.",
    "Bytes",
    "bps",
    "bps"
};

static const uint32_t g_colWidths[] =
{
    COL_WIDTH_ID,
    COL_WIDTH_IF,
    COL_WIDTH_MAC,
    COL_WIDTH_TYPE,
    COL_WIDTH_VID,
    COL_WIDTH_PKTS,
    COL_WIDTH_BYTES,
    COL_WIDTH_BW,
    COL_WIDTH_PEAK_BW
};

static const Align g_colAlign[] =
{
    AlignRight,
    AlignRight,
    AlignLeft,
    AlignLeft,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight
};

PageL2::PageL2(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) :
    PageBase(pWin, rows, cols, data, "L2"), TableDef(data.Config, HEADER_ROW_START, rows-5, cols)
{
}

uint32_t PageL2::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageL2::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageL2::GetColumnHeader1(uint32_t colIdx)
{
    if(GetData().IsWireStats())
    {
        return g_colWireHeaders1[colIdx];
    }
    else
    {
        return g_colDataHeaders1[colIdx];
    }
}

void PageL2::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);
    TableDef::SetSize(rows-5, cols);
}

void PageL2::DrawHeaders()
{
    GetData().Streams.LockList();
    TableDef::DrawHeaders(m_pWin);
    GetData().Streams.UnlockList();
}

std::string PageL2::GetColumnHeader2(uint32_t colIdx)
{
    return g_colHeaders2[colIdx];
}

uint32_t PageL2::GetColumnCount(void)
{
    return 9;
}

uint32_t PageL2::GetRowCount(void)
{
    return STREAM_MAX_COUNT;
}

uint32_t PageL2::GetHeaderCount(void)
{
    return 2;
}


uint32_t PageL2::GetRowsPerEntry(void)
{
    return 2;
}


std::string PageL2::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
    char tmpStr[32];

    struct StreamItem *pItem = GetData().Streams.GetItem(entryIdx);

    if(pItem == NULL)
    {
        str = "";
    }
    else if(pItem->IsInUse())
    {
        PktParser pkt = pItem->ParsedPkt();

        if(line == 0)
        {
            switch(col)
            {
                case COL_IDX_ID:
                if(pItem->IsLocked())
                {
                    str = "*" + std::to_string(entryIdx);
                }
                else
                {
                    str = std::to_string(entryIdx);
                }
                break;
                case COL_IDX_IF:
                str = std::to_string(pkt.portId);
                break;
                case COL_IDX_MAC:
                str = pkt.ethHdr.dstMac.ToString();
                break;
                case COL_IDX_TYPE:
                str = pkt.ethHdr.GetTypeStr();
                break;
                case COL_IDX_VID:
                if(pkt.ethHdr.isCTagged)
                {
                    str = std::to_string(pkt.ethHdr.vid);
                }
                else if(pkt.ethHdr.isSTagged)
                {
                    str = std::to_string(pkt.ethHdr.svid);
                }
                else
                {
                    //Untagged frames have no VLAN id: leave the cell blank
                    //rather than showing a misleading zero.
                    str = "";
                }
                break;
                case COL_IDX_PKTS:
                str = std::to_string(pItem->TotalPkts());
                break;
                case COL_IDX_BYTES:
                if(GetData().IsWireStats())
                {
                    Base10ToSIStr(pItem->TotalWireBytes(), tmpStr, sizeof(tmpStr));
                    str = std::string(tmpStr);
                }
                else
                {
                    Base10ToSIStr(pItem->TotalDataBytes(), tmpStr, sizeof(tmpStr));
                    str = std::string(tmpStr);
                }
                break;
                case COL_IDX_BW:
                if(GetData().IsWireStats())
                {
                    Base10ToSIStr(pItem->WireBandwidth(), tmpStr, sizeof(tmpStr));
                    str = std::string(tmpStr);
                }
                else
                {
                    Base10ToSIStr(pItem->DataBandwidth(), tmpStr, sizeof(tmpStr));
                    str = std::string(tmpStr);
                }
                break;
                case COL_IDX_PEAK_BW:
                if(GetData().IsWireStats())
                {
                    Base10ToSIStr(pItem->PeakWireBandwidth(), tmpStr, sizeof(tmpStr));
                    str = std::string(tmpStr);
                }
                else
                {
                    Base10ToSIStr(pItem->PeakDataBandwidth(), tmpStr, sizeof(tmpStr));
                    str = std::string(tmpStr);
                }
                break;
                default:
                break;
            }
        }
        else
        {
            switch(col)
            {
                case COL_IDX_TYPE:
                if(pkt.ethHdr.isRTagged)
                {
                    str = std::to_string(pkt.ethHdr.seqNo);
                }
                else
                {
                    str = "";
                }
                break;
                case COL_IDX_MAC:
                str = pkt.ethHdr.srcMac.ToString();
                break;
                case COL_IDX_VID:
                if(pkt.ethHdr.isCTagged)
                {
                    str = std::to_string(pkt.ethHdr.pcp);
                }
                else if(pkt.ethHdr.isSTagged)
                {
                    str = std::to_string(pkt.ethHdr.spcp);
                }
                else
                {
                    //Untagged frames have no priority code point: leave the
                    //cell blank rather than showing a misleading zero.
                    str = "";
                }
                break;
                default:
                break;
            };
        }
    }
    else if(line == 0)
    {
        switch(col)
        {
            case COL_IDX_MAC:
            str = "(slot empty)";
            break;
            case COL_IDX_ID:
            str = std::to_string(entryIdx);
            break;
            default:
            break;
        };
    }

    return str;
}


ThemeColor PageL2::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(col == 0)
    {
        return THEME_COLOR_HEADER_FG;
    }
    else
    {
        struct StreamItem *pItem = GetData().Streams.GetItem(entryIdx);

        if(pItem && pItem->IsInUse())
        {
            PktParser pkt = pItem->ParsedPkt();

            bool old = (pItem->AgeMS() > ENTRY_EXPIRE_MS/2);

            if(old)
            {
                return THEME_COLOR_OLD_FG;
            }
            else if((col == COL_IDX_MAC) && (line == 0) && GetData().IsMACMe(pkt.ethHdr.dstMac))
            {
                return THEME_COLOR_HIGHLIGHTED_FG;
            }
            else if((col == COL_IDX_MAC) && (line == 1) && GetData().IsMACMe(pkt.ethHdr.srcMac))
            {
                return THEME_COLOR_HIGHLIGHTED_FG;
            }
            else
            {
                return THEME_COLOR_NORMAL_FG;
            }
        }
        return THEME_COLOR_HEADER_FG;
    }
}

void PageL2::DrawData()
{
    GetData().Streams.LockList();
    TableDef::DrawData(m_pWin);
    GetData().Streams.UnlockList();

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[C]lear all; Clear [S]tats; Sort [B]W, dst [M]AC; Toggle [W]ire stats");
}

bool PageL2::OnKeyPress(int ch)
{
    struct StreamItem *pItem;

    switch(ch)
    {
        case KEY_HOME:
        GetData().Streams.Home();
        return true;
        break;

        case KEY_END:
        GetData().Streams.End();
        return true;
        break;

        case KEY_PPAGE:
        GetData().Streams.PageUp();
        return true;
        break;

        case KEY_NPAGE:
        GetData().Streams.PageDown();
        return true;
        break;

        case KEY_UP:
        GetData().Streams.LineUp();
        return true;
        break;

        case KEY_DOWN:
        GetData().Streams.LineDown();
        return true;
        break;

        case 'B':
        GetData().Streams.Sort(SORT_BANDWIDTH);
        return true;
        break;

        case 'M':
        GetData().Streams.Sort(SORT_DST_MAC);
        return true;
        break;

        case 'S':
        GetData().Streams.ClearStats();
        return true;
        break;

        case 'C':
        GetData().Streams.Clear();
        return true;
        break;

        case 'F':
        pItem = GetData().Streams.GetSelectedItem();
        pItem->SetLocked(!pItem->IsLocked());
        return true;
        break;

        case 'W':
        if(GetData().IsWireStats())
        {
            GetData().SetDataStats();
        }
        else
        {
            GetData().SetWireStats();
        }
        return true;
        break;

        default:
        break;
    }

    return false;
}



int32_t PageL2::GetSelectedIdx(void)
{
    return (int32_t)GetData().Streams.SelectedIdx();
}


bool PageL2::OnMouseEvent(MEVENT event)
{
    if(event.bstate == BUTTON1_CLICKED)
    {
        int32_t idx = GetEntryByRow((uint32_t)event.y);
        if(idx >= 0)
        {
            GetData().Streams.SetSelectedIdx((uint32_t)idx);
            return true;
        }
    }
    else if(event.bstate == MOUSE_SCROLL_UP)
    {
        GetData().Streams.LineUp();
        return true;
    }
    else if(event.bstate == MOUSE_SCROLL_DOWN)
    {
        GetData().Streams.LineDown();
        return true;
    }
    return false;
}