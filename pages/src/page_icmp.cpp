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
#include "page_icmp.h"
#include "data.h"


#define COL_IDX_ID 0
#define COL_IDX_IP 1
#define COL_IDX_RESP_IP 2
#define COL_IDX_REQ_CNT 3
#define COL_IDX_RESP_CNT 4
#define COL_IDX_AGE 5


static const std::string g_colHeaders[6][2] =
{
    {"", "Id"},
    {"Requested IP", "Requester IP"},
    {"Responder IP", ""},
    {"Req", "Count"},
    {"Resp", "Count"},
    {"Req Age (s)", "Resp Age (s)"}
};

static const uint32_t g_colWidths[6] =
{
    2,
    (IPV4_MAX_STR_LEN-1),
    (IPV4_MAX_STR_LEN-1),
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


PageICMP::PageICMP(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) : 
    PageBase(pWin, rows, cols, data, "ICMP"), TableDef(data.Config, SUBPAGE_HEADER_ROW, rows-6, cols)
{
}


uint32_t PageICMP::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageICMP::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageICMP::GetColumnHeader1(uint32_t colIdx)
{
    return g_colHeaders[colIdx][0];
}

std::string PageICMP::GetColumnHeader2(uint32_t colIdx)
{
    return g_colHeaders[colIdx][1];
}

uint32_t PageICMP::GetColumnCount(void)
{
    return 6;
}

uint32_t PageICMP::GetHeaderCount(void)
{
    return 2;
}


uint32_t PageICMP::GetRowsPerEntry(void)
{
    return 2;
}

uint32_t PageICMP::GetRowCount(void)
{
    return GetData().ICMP.size();
}

void PageICMP::DrawHeaders()
{
    GetData().ICMP.Lock();
    TableDef::DrawHeaders(m_pWin);
    GetData().ICMP.Unlock();
}


void PageICMP::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);
    TableDef::SetSize(rows-5, cols);
}

std::string PageICMP::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
    
    ICMPEntry icmpEntry = GetData().ICMP[entryIdx];

    uint64_t nowUS = getTimeUS();

    uint32_t requestAgeS;
    uint32_t responseAgeS;
        
    if(line == 0)
    {
        switch(col)
        {
            case COL_IDX_ID:
            str = std::to_string(icmpEntry.id);
            break;

            case COL_IDX_IP:
            str = icmpEntry.requestedIP.ToString();
            break;
            case COL_IDX_RESP_IP:
            if(icmpEntry.responseValid)
            {
                str = icmpEntry.responderIP.ToString();
            }
            break;
            case COL_IDX_REQ_CNT:
            str = std::to_string(icmpEntry.requestCount);
            break;
            case COL_IDX_RESP_CNT:
            str = std::to_string(icmpEntry.responseCount);
            break;
            case COL_IDX_AGE:
            requestAgeS  = (icmpEntry.lastRequestTimeUS == 0) ? 0:
                (nowUS - icmpEntry.lastRequestTimeUS) /1000000ull;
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
            str = icmpEntry.requesterIP.ToString();
            break;
            case COL_IDX_RESP_IP:
            break;
            
            case COL_IDX_AGE:
            responseAgeS  = (icmpEntry.lastResponseTimeUS == 0) ? 0:
                (nowUS - icmpEntry.lastResponseTimeUS) /1000000ull;
            str = std::to_string(responseAgeS);
            break;
            
            default:
            break;
        };
    }

    return str;
}

ThemeColor PageICMP::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(col == 0)
    {
        return THEME_COLOR_HEADER_FG;
    }
    else
    {
        ICMPEntry icmpEntry = GetData().ICMP[entryIdx];

        uint64_t nowUS = getTimeUS();
        uint32_t requestAgeS  = (icmpEntry.lastRequestTimeUS == 0) ? 0:
            (nowUS - icmpEntry.lastRequestTimeUS) /1000000ull;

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


void PageICMP::DrawData()
{
    GetData().ICMP.Lock();
    TableDef::DrawData(m_pWin);
    GetData().ICMP.Unlock();

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[C]lear data");
}


bool PageICMP::OnKeyPress(int ch) 
{
    bool retval = false;

    GetData().ICMP.Lock();
    switch(ch)
    {
        case KEY_PPAGE:
        GetData().ICMP.PageUp();
        retval = true;
        break;

        case KEY_NPAGE:
        GetData().ICMP.PageDown();
        retval = true;
        break;

        case KEY_UP:
        GetData().ICMP.LineUp();
        retval = true;
        break;

        case KEY_DOWN:
        GetData().ICMP.LineDown();
        retval = true;
        break;

        case 'C':
        GetData().ICMP.clear();
        retval = true;
        break;

        default:
        break;
    }
    GetData().ICMP.Unlock();
    
    return retval;
}


int32_t PageICMP::GetSelectedIdx(void)
{
    GetData().ICMP.Lock();
    int32_t selectedIdx = (int32_t)GetData().ICMP.SelectedIdx();
    GetData().ICMP.Unlock();

    return selectedIdx;
}
