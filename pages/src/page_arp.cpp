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
#include "page_arp.h"
#include "data.h"


#define COL_IDX_ID 0
#define COL_IDX_IP 1
#define COL_IDX_MAC 2
#define COL_IDX_REQ_CNT 3
#define COL_IDX_RESP_CNT 4
#define COL_IDX_AGE 5


static const std::string g_colHeaders[6][2] =
{
    {"", "Id"},
    {"Requested IP", "Requester IP"},
    {"Response MAC", ""},
    {"Req", "Count"},
    {"Resp", "Count"},
    {"Req Age (s)", "Resp Age (s)"}
};

static const uint32_t g_colWidths[6] =
{
    2,
    (IPV4_MAX_STR_LEN-1),
    (MAC_ADDRESS_STR_LEN-1),
    8,
    8,
    13
};

static const Align g_colAlign[6] =
{
    AlignRight,
    AlignLeft,
    AlignLeft,
    AlignRight,
    AlignRight,
    AlignRight
};


PageARP::PageARP(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) : 
    PageBase(pWin, rows, cols, data, "ARP"), TableDef(data.Config, SUBPAGE_HEADER_ROW, rows-6, cols)
{
}


uint32_t PageARP::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageARP::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageARP::GetColumnHeader1(uint32_t colIdx)
{
    return g_colHeaders[colIdx][0];
}

std::string PageARP::GetColumnHeader2(uint32_t colIdx)
{
    return g_colHeaders[colIdx][1];
}

uint32_t PageARP::GetColumnCount(void)
{
    return 6;
}

uint32_t PageARP::GetHeaderCount(void)
{
    return 2;
}


uint32_t PageARP::GetRowsPerEntry(void)
{
    return 2;
}

uint32_t PageARP::GetRowCount(void)
{
    return GetData().ARP.size();
}

void PageARP::DrawHeaders()
{
    GetData().ARP.Lock();
    TableDef::DrawHeaders(m_pWin);
    GetData().ARP.Unlock();
}


void PageARP::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);
    TableDef::SetSize(rows-5, cols);
}

std::string PageARP::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
    
    ARPEntry arpEntry = GetData().ARP[entryIdx];

    uint64_t nowUS = getTimeUS();

    uint32_t requestAgeS;
    uint32_t responseAgeS;
        
    if(line == 0)
    {
        switch(col)
        {
            case COL_IDX_ID:
            str = std::to_string(entryIdx);
            break;

            case COL_IDX_IP:
            str = arpEntry.requestedIP.ToString();
            break;
            case COL_IDX_MAC:
            if(arpEntry.responseValid)
            {
                str = arpEntry.responseMAC.ToString();
            }
            break;
            case COL_IDX_REQ_CNT:
            str = std::to_string(arpEntry.requestCount);
            break;
            case COL_IDX_RESP_CNT:
            str = std::to_string(arpEntry.responseCount);
            break;
            case COL_IDX_AGE:
            requestAgeS  = (arpEntry.lastRequestTimeUS == 0) ? 0:
                (nowUS - arpEntry.lastRequestTimeUS) /1000000ull;
            str = std::to_string(requestAgeS);
            break;

            default:
            break;
        };
    }
    else
    {
        switch(col)
        {
            case COL_IDX_IP:
            str = arpEntry.requesterIP.ToString();
            break;
            case COL_IDX_MAC:
            break;
            
            case COL_IDX_AGE:
            responseAgeS  = (arpEntry.lastResponseTimeUS == 0) ? 0:
                (nowUS - arpEntry.lastResponseTimeUS) /1000000ull;
            str = std::to_string(responseAgeS);
            break;
            
            default:
            break;
        };
    }

    return str;
}

ThemeColor PageARP::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(col == 0)
    {
        return THEME_COLOR_HEADER_FG;
    }
    else
    {
        ARPEntry arpEntry = GetData().ARP[entryIdx];

        uint64_t nowUS = getTimeUS();
        uint32_t requestAgeS  = (arpEntry.lastRequestTimeUS == 0) ? 0:
            (nowUS - arpEntry.lastRequestTimeUS) /1000000ull;

        if(requestAgeS > 5)
        {
            return THEME_COLOR_OLD_FG;
        }
        else
        {
            return THEME_COLOR_NORMAL_FG;
        }
    }
}


void PageARP::DrawData()
{
    GetData().ARP.Lock();
    TableDef::DrawData(m_pWin);
    GetData().ARP.Unlock();

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[C]lear data");
}


bool PageARP::OnKeyPress(int ch) 
{
    bool retval = false;

    GetData().ARP.Lock();
    switch(ch)
    {
        case KEY_PPAGE:
        GetData().ARP.PageUp();
        retval = true;
        break;

        case KEY_NPAGE:
        GetData().ARP.PageDown();
        retval = true;
        break;

        case KEY_UP:
        GetData().ARP.LineUp();
        retval = true;
        break;

        case KEY_DOWN:
        GetData().ARP.LineDown();
        retval = true;
        break;

        case 'C':
        GetData().ARP.clear();
        retval = true;
        break;

        default:
        break;
    }
    GetData().ARP.Unlock();
    
    return retval;
}


int32_t PageARP::GetSelectedIdx(void)
{
    GetData().ARP.Lock();
    int32_t selectedIdx = (int32_t)GetData().ARP.SelectedIdx();
    GetData().ARP.Unlock();

    return selectedIdx;
}
