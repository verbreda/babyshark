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
#include <net/if.h>


#define COL_IDX_ID 0
#define COL_IDX_NAME 1
#define COL_IDX_DIR 2
#define COL_IDX_BYTES 3
#define COL_IDX_PKTS 4
#define COL_IDX_BW 5
#define COL_IDX_RX_OVERSIZE 6
#define COL_IDX_RX_UNSUPPORTED 7

#define COL_WIDTH_ID 2
#define COL_WIDTH_NAME IFNAMSIZ
#define COL_WIDTH_DIR 3
#define COL_WIDTH_BYTES 9
#define COL_WIDTH_PKTS 9
#define COL_WIDTH_BW 9
#define COL_WIDTH_RX_OVERSIZE 9
#define COL_WIDTH_RX_UNSUPPORTED 9


// Eight columns: 66 cells of content plus seven 2-column gaps (80 columns).
// RX and TX are separate rows per interface so the numeric columns can be
// nine wide while keeping the page at the L2/L3 80-column width.



static const std::string g_colWireHeaders1[] =
{
    "",
    "",
    "",
    "Wire",
    "Packets",
    "BW",
    "Oversz",
    "Unsup"
};

static const std::string g_colDataHeaders1[] =
{
    "",
    "",
    "",
    "Data",
    "Packets",
    "BW",
    "Oversz",
    "Unsup"
};

static const std::string g_colHeaders2[] =
{
    "Id",
    "IF",
    "Dir",
    "Bytes",
    "no.",
    "bps",
    "no.",
    "no."
};

static const uint32_t g_colWidths[] =
{
    COL_WIDTH_ID,
    COL_WIDTH_NAME,
    COL_WIDTH_DIR,
    COL_WIDTH_BYTES,
    COL_WIDTH_PKTS,
    COL_WIDTH_BW,
    COL_WIDTH_RX_OVERSIZE,
    COL_WIDTH_RX_UNSUPPORTED
};


static const Align g_colAlign[] =
{
    AlignRight,
    AlignLeft,
    AlignLeft,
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
    if(GetData().IsWireStats())
    {
        return g_colWireHeaders1[colIdx];
    }
    else
    {
        return g_colDataHeaders1[colIdx];
    }
}

std::string PageStats::GetColumnHeader2(uint32_t colIdx)
{
    return g_colHeaders2[colIdx];
}

uint32_t PageStats::GetColumnCount(void)
{
    return 8;
}

uint32_t PageStats::GetRowCount(void)
{
    return (uint32_t)GetData().InterfaceCount();
}


uint32_t PageStats::GetRowsPerEntry(void)
{
    return 2;
}


std::string PageStats::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
    if(entryIdx >= GetData().InterfaceCount())
    {
        return str;
    }

    const pcap_iface_mgr::InterfaceInfo info = GetData().InterfaceAt(entryIdx);
    const pcap_iface_mgr::InterfaceSession* pSession =
        GetData().SessionAt(entryIdx);
    if((pSession != NULL) && !info.name.empty())
    {
        char tmpStr[32];
        const pcap_iface_mgr::PacketStats& sessionStats = pSession->stats();
        const pcap_iface_mgr::PacketStats& rxStats = GetData().RxStats(entryIdx);

        if(line == 0)
        {
            switch(col)
            {
                case COL_IDX_ID:
                str = std::to_string(entryIdx);
                break;

                case COL_IDX_NAME:
                str = info.name;
                break;

                case COL_IDX_DIR:
                str = "RX";
                break;

                case COL_IDX_BYTES:
                Base10ToSIStr(GetData().IsWireStats() ?
                    rxStats.total_rx_wire_bytes() :
                    rxStats.total_rx_bytes(), tmpStr, sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_PKTS:
                Base10ToSIStr(rxStats.total_rx_packets(), tmpStr, sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_BW:
                Base10ToSIStr(rxStats.rx_bits_per_second(), tmpStr, sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_RX_OVERSIZE:
                Base10ToSIStr(sessionStats.rx_oversize_packets(), tmpStr,
                    sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_RX_UNSUPPORTED:
                Base10ToSIStr(GetData().UnsupportedPkts(entryIdx), tmpStr,
                    sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                default:
                break;
            };
        }
        else
        {
            switch(col)
            {
                case COL_IDX_ID:
                break;

                case COL_IDX_NAME:
                break;

                case COL_IDX_DIR:
                str = "TX";
                break;

                case COL_IDX_BYTES:
                Base10ToSIStr(GetData().IsWireStats() ?
                    sessionStats.total_tx_wire_bytes() :
                    sessionStats.total_tx_bytes(), tmpStr, sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_PKTS:
                Base10ToSIStr(sessionStats.total_tx_packets(), tmpStr,
                    sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_BW:
                Base10ToSIStr(sessionStats.tx_bits_per_second(), tmpStr,
                    sizeof(tmpStr));
                str = std::string(tmpStr);
                break;

                case COL_IDX_RX_OVERSIZE:
                break;

                case COL_IDX_RX_UNSUPPORTED:
                break;

                default:
                break;
            };
        }
    }

    return str;
}


uint32_t PageStats::GetHeaderCount(void)
{
    return 2;
}


ThemeColor PageStats::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(entryIdx >= GetData().InterfaceCount())
    {
        return THEME_COLOR_NORMAL_FG;
    }
    const pcap_iface_mgr::InterfaceSession* pSession =
        GetData().SessionAt(entryIdx);

    if(pSession != NULL)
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
    // Bandwidth is updated by Data::UpdateStats(); hold the interface lock
    // only so the table sees a stable interface list while it draws.
    GetData().LockInterfaces();
    TableDef::DrawData(m_pWin);
    GetData().UnlockInterfaces();
}


void PageStats::DrawHeaders()
{
    TableDef::DrawHeaders(m_pWin);
}

bool PageStats::OnKeyPress(int ch)
{
    switch(ch)
    {
        case KEY_HOME:
        GetData().Home();
        return true;
        break;

        case KEY_END:
        GetData().End();
        return true;
        break;

        case KEY_PPAGE:
        GetData().PageUp();
        return true;
        break;

        case KEY_NPAGE:
        GetData().PageDown();
        return true;
        break;

        case KEY_UP:
        GetData().LineUp();
        return true;
        break;

        case KEY_DOWN:
        GetData().LineDown();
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
    };

    return false;

}

int32_t PageStats::GetSelectedIdx(void)
{
    return (int32_t) GetData().SelectedIdx();
}


bool PageStats::OnMouseEvent(MEVENT event)
{
    if(event.bstate == BUTTON1_CLICKED)
    {
        int32_t idx = GetEntryByRow((uint32_t)event.y);
        if(idx >= 0)
        {
            GetData().SetSelectedIdx((uint32_t)idx);
            return true;
        }
    }

    return false;
}
