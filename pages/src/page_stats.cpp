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
#include "page_stats.h"
#include "port.h"
#include "port_list.h"


#define COL_IDX_ID 0
#define COL_IDX_NAME 1
#define COL_IDX_RX_BYTES 2
#define COL_IDX_TX_BYTES 3
#define COL_IDX_RX_PKTS 4
#define COL_IDX_TX_PKTS 5
#define COL_IDX_RX_BW 6
#define COL_IDX_TX_BW 7
#define COL_IDX_RX_OVERSIZE 8
#define COL_IDX_RX_UNSUPPORTED 9

#define COL_WIDTH_ID 2
#define COL_WIDTH_NAME IFNAMSIZ
#define COL_WIDTH_RX_BYTES 8
#define COL_WIDTH_TX_BYTES 8
#define COL_WIDTH_RX_PKTS 7
#define COL_WIDTH_TX_PKTS 7
#define COL_WIDTH_RX_BW 8
#define COL_WIDTH_TX_BW 8
#define COL_WIDTH_RX_OVERSIZE 6
#define COL_WIDTH_RX_UNSUPPORTED 6


// Ten columns: 76 cells of content plus nine 2-column gaps (94 columns).
// This page is wider than the 80-column L2/L3 layouts because it includes
// the RX error counters.


// Format a cumulative packet/error counter in at most six columns. Raw
// values are used below one million; larger counts switch to a whole-number
// SI suffix so cumulative interface totals never overflow their column.
static void FormatCount(uint64_t cnt, char *buf, size_t size)
{
    if(cnt < 1000000ull)
    {
        snprintf(buf, size, "%" PRIu64, cnt);
    }
    else if(cnt < 1000000000ull)
    {
        snprintf(buf, size, "%.0f M", (double)cnt / 1000000.0);
    }
    else if(cnt < 1000000000000ull)
    {
        snprintf(buf, size, "%.0f G", (double)cnt / 1000000000.0);
    }
    else
    {
        snprintf(buf, size, "%.0f T", (double)cnt / 1000000000000.0);
    }
}


#define COL_WIDTH_DEFS 20
#define COL_DEFS_START (m_pageCols-COL_WIDTH_DEFS-1)

static const std::string g_colHeaders[] =
{
    "Id",
    "Interface",
    "RX Bytes",
    "TX Bytes",
    "RX Pkts",
    "TX Pkts",
    "RX BW",
    "TX BW",
    "Oversz",
    "Unsup"
};

static const uint32_t g_colWidths[] =
{
    COL_WIDTH_ID,
    COL_WIDTH_NAME,
    COL_WIDTH_RX_BYTES,
    COL_WIDTH_TX_BYTES,
    COL_WIDTH_RX_PKTS,
    COL_WIDTH_TX_PKTS,
    COL_WIDTH_RX_BW,
    COL_WIDTH_TX_BW,
    COL_WIDTH_RX_OVERSIZE,
    COL_WIDTH_RX_UNSUPPORTED
};


static const Align g_colAlign[] =
{
    AlignRight,
    AlignLeft,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight,
    AlignRight
};


PageStats::PageStats(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) :
    PageBase(pWin, rows, cols, data, "Stats"),
    TableDef(data.Config, HEADER_ROW_START, rows-5, cols)
{
}



void PageStats::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);
    TableDef::SetSize(rows-5, cols);
}

uint32_t PageStats::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageStats::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageStats::GetColumnHeader1(uint32_t colIdx)
{
    return g_colHeaders[colIdx];
}

uint32_t PageStats::GetColumnCount(void)
{
    return 10;
}

uint32_t PageStats::GetRowCount(void)
{
    return GetData().Ports.size();
}



std::string PageStats::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
    char tmpStr[32];
    if(entryIdx >= GetData().Ports.size())
    {
        return str;
    }
    PortPCAP *pEntry = GetData().Ports.at(entryIdx);
    if(pEntry != NULL)
    {
        switch(col)
        {
            case COL_IDX_ID:
            str = std::to_string(entryIdx);
            break;

            case COL_IDX_NAME:
            str = std::string(pEntry->ifName);
            break;

            case COL_IDX_RX_BYTES:
            Base10ToSIStr(pEntry->RxStats.TotalDataBytes(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_TX_BYTES:
            Base10ToSIStr(pEntry->TxStats.TotalDataBytes(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_RX_PKTS:
            Base10ToSIStr(pEntry->RxStats.TotalPkts(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_TX_PKTS:
            Base10ToSIStr(pEntry->TxStats.TotalPkts(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_RX_BW:
            Base10ToSIStr(pEntry->RxStats.WireBandwidth(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_TX_BW:
            Base10ToSIStr(pEntry->TxStats.WireBandwidth(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_RX_OVERSIZE:
            FormatCount(pEntry->RxStats.OversizePkts(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            case COL_IDX_RX_UNSUPPORTED:
            FormatCount(pEntry->RxStats.UnsupportedPkts(), tmpStr, sizeof(tmpStr));
            str = std::string(tmpStr);
            break;

            default:
            break;
        };
    }

    return str;
}


uint32_t PageStats::GetHeaderCount(void)
{
    return 1;
}


ThemeColor PageStats::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(entryIdx >= GetData().Ports.size())
    {
        return THEME_COLOR_NORMAL_FG;
    }
    PortPCAP *pEntry = GetData().Ports.at(entryIdx);

    if(pEntry != NULL)
    {
        switch(col)
        {
            case COL_IDX_ID:
            return THEME_COLOR_HEADER_FG;
            break;

            default:
            break;
        };
    }

    return THEME_COLOR_NORMAL_FG;
}

void PageStats::DrawData()
{
    GetData().Ports.LockPortList();

    GetData().Ports.UpdateStats();
    TableDef::DrawData(m_pWin);
    GetData().Ports.UnlockPortList();

}


void PageStats::DrawHeaders()
{
    TableDef::DrawHeaders(m_pWin);
}

bool PageStats::OnKeyPress(int ch)
{
    switch(ch)
    {
        case KEY_UP:
        GetData().Ports.LineUp();
        return true;
        break;

        case KEY_DOWN:
        GetData().Ports.LineDown();
        return true;
        break;

        default:
        break;
    };

    return false;

}

int32_t PageStats::GetSelectedIdx(void)
{
    return (int32_t) GetData().Ports.SelectedIdx();
}


bool PageStats::OnMouseEvent(MEVENT event)
{
    if(event.bstate == BUTTON1_CLICKED)
    {
        int32_t idx = GetEntryByRow((uint32_t)event.y);
        if(idx >= 0)
        {
            GetData().Ports.SetSelectedIdx((uint32_t)idx);
            return true;
        }
    }
    
    return false;
}
