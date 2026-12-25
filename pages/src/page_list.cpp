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
#include "page_list.h"
#include "data.h"

enum Cols
{
    COL_IDX_NO = 0,
    COL_IDX_IF,
    COL_IDX_TIME,
    COL_IDX_SRC,
    COL_IDX_DST,
    COL_IDX_PROTO,
    COL_IDX_LEN
};

PageList::PageList(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) :
    PageBase(pWin, rows, cols, data, "List"),
    TableDef(data.Config, HEADER_ROW_START, (rows-5)/2, cols)
{
    m_selectedIdx = 0;
    m_hexViewRowStartOffset = 0;
    m_pktDataRows = 0;
    // Qualified call avoids virtual dispatch from the constructor.
    PageList::Resize(rows, cols);

    m_pktView = PacketViewHex;
}


void PageList::Resize(uint32_t rows, uint32_t cols)
{
    assert((int)rows<=LINES);
    assert((int)cols<=COLS);

    PageBase::Resize(rows, cols);

    m_dividerRow = ((rows-5)/2 + 3);
    m_pktViewStartRow = m_dividerRow + 1;
    m_pktViewRowCount = GetInputRow()-m_pktViewStartRow-1;

    TableDef::SetSize((rows-5)/2, cols);
}


static const std::string g_colHeaders[] =
{
    "No",
    "IF",
    "Time",
    "Source",
    "Destination",
    "Proto",
    "LenB"
};


static const uint32_t g_colWidths[] =
{
    6, 2, 17, MAC_ADDRESS_STR_LEN-1, MAC_ADDRESS_STR_LEN-1, 5, 4
};

static const Align g_colAlign[] =
{
    AlignRight, AlignRight, AlignLeft, AlignLeft, AlignLeft, AlignLeft, AlignRight
};


uint32_t PageList::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageList::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageList::GetColumnHeader1(uint32_t colIdx)
{
    return g_colHeaders[colIdx];
}

void PageList::DrawHeaders()
{
    GetData().PktLog.LockList();
    TableDef::DrawHeaders(m_pWin);
    GetData().PktLog.UnlockList();
}


uint32_t PageList::GetColumnCount(void)
{
    return 7;
}

uint32_t PageList::GetRowCount(void)
{
    return GetData().PktLog.Count();
}


std::string PageList::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";

    PktEntry *pEntry = GetData().PktLog.GetItemFromHead(entryIdx);
    if(pEntry != NULL)
    {
        switch(col)
        {
            case COL_IDX_NO:
            str = std::to_string(pEntry->pktNo);
            break;
            case COL_IDX_IF:
            str = std::to_string(pEntry->pkt.portId);
            break;
            case COL_IDX_TIME:
            {
                char tmpStr[32];
                sprintf(tmpStr, "%ld.%06ld", pEntry->ts.tv_sec, pEntry->ts.tv_usec);
                str = std::string(tmpStr);
            }
            break;
            case COL_IDX_SRC:
            str = pEntry->pkt.ethHdr.srcMac.ToString();
            break;
            case COL_IDX_DST:
            str = pEntry->pkt.ethHdr.dstMac.ToString();
            break;
            case COL_IDX_PROTO:
            if(pEntry->pkt.ethHdr.ethType == ETH_TYPE_IPV4)
            {
                str = IPProtoToStr(pEntry->pkt.ipHdr.protocol);
            }
            else
            {
                str = pEntry->pkt.ethHdr.GetTypeStr();
            }
            break;
            case COL_IDX_LEN:
            str = std::to_string(pEntry->pkt.pktLenB);
            break;
            default:
            break;
        };
    }

    return str;
}


ThemeColor PageList::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(col == 0)
    {
        return THEME_COLOR_HEADER_FG;
    }
    else
    {
        const PktEntry *pEntry = GetData().PktLog.GetItemFromHead(entryIdx);
        if(pEntry == NULL)
        {
            return THEME_COLOR_HEADER_FG;
        }
        else
        {
            if((col == COL_IDX_DST) &&
                GetData().IsMACMe(pEntry->pkt.ethHdr.dstMac))
            {
                return THEME_COLOR_HIGHLIGHTED_FG;
            }
            else if((col == COL_IDX_SRC) &&
                GetData().IsMACMe(pEntry->pkt.ethHdr.srcMac))
            {
                return THEME_COLOR_HIGHLIGHTED_FG;
            }
            else
            {
                return THEME_COLOR_NORMAL_FG;
            }
        }
    }
}

int32_t PageList::GetSelectedIdx(void)
{
    return m_selectedIdx;
}


void PageList::DrawData()
{
    GetData().PktLog.LockList();
    TableDef::DrawData(m_pWin);

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwhline(m_pWin, m_dividerRow, 0, 0, m_pageCols);

    PktEntry *pEntry = GetData().PktLog.GetItemFromHead(m_selectedIdx);

    if(pEntry != NULL)
    {
        if(GetPacketView() == PacketViewHex)
        {
            m_pktDataRows = HexViewRowCount(pEntry->pkt.pktLenB);
        }
        else if(GetPacketView() == PacketViewDecode)
        {
            m_pktDataRows = StrNewlineCount(pEntry->pkt.ToString());
        }

        if(m_hexViewRowStartOffset + m_pktViewRowCount > m_pktDataRows)
        {
            m_hexViewRowStartOffset = 0;
        }

        if(GetPacketView() == PacketViewHex)
        {
            DrawPacketHexView(pEntry->pkt, m_pktViewStartRow, 0,
                m_pktViewRowCount, m_pageCols, m_hexViewRowStartOffset, true);
        }
        else if(GetPacketView() == PacketViewDecode)
        {
            DrawPacketDecodeView(pEntry->pkt, m_pktViewStartRow,
                m_pktViewRowCount, m_hexViewRowStartOffset);
        }

    }
    else
    {
        m_pktDataRows = 0;
    }

    GetData().PktLog.UnlockList();

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL,
        "[C]lear; Ctrl+up/down to scroll; [TAB] toggle hex/decode view");

}

bool PageList::OnKeyPress(int ch)
{
    switch(ch)
    {
        case '\t':
        if(m_pktView==PacketViewHex)
        {
            m_pktView = PacketViewDecode;
        }
        else if(m_pktView == PacketViewDecode)
        {
            m_pktView = PacketViewHex;
        }
        return true;
        break;
        case KEY_HOME:
        Home();
        return true;
        break;
        case KEY_END:
        End();
        return true;
        break;
        case KEY_PPAGE:
        PageUp();
        return true;
        break;
        case KEY_NPAGE:
        PageDown();
        return true;
        break;
        case KEY_UP:
        LineUp();
        return true;
        break;
        case KEY_DOWN:
        LineDown();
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

        case 'C':
        GetData().PktLog.Clear();
        return true;
        break;

        default:
        break;
    };

    return false;
}

void PageList::Home()
{
    m_selectedIdx = 0;
}

void PageList::End()
{
    uint32_t cnt = GetData().PktLog.Count();
    if(cnt > 0)
    {
        m_selectedIdx = cnt - 1;
    }
    else
    {
        m_selectedIdx = 0;
    }
}

void PageList::PageUp()
{
    m_selectedIdx =
        (m_selectedIdx >= PAGE_SCROLL_DEFAULT_COUNT) ?
        m_selectedIdx - PAGE_SCROLL_DEFAULT_COUNT :
        0;
}

void PageList::PageDown()
{
    uint32_t cnt = GetData().PktLog.Count();
    if(cnt == 0)
    {
        m_selectedIdx = 0;
    }
    else
    {
        m_selectedIdx =
            (m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT < cnt) ?
            m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT :
            cnt - 1;
    }
}

void PageList::LineUp()
{
    m_selectedIdx =
        (m_selectedIdx > 0) ?
        m_selectedIdx - 1 :
        0;
}

void PageList::LineDown()
{
    uint32_t cnt = GetData().PktLog.Count();
    if(cnt > 0)
    {
        m_selectedIdx =
            (m_selectedIdx + 1 < cnt) ?
            m_selectedIdx + 1 :
            cnt - 1;
    }
    else
    {
        m_selectedIdx = 0;
    }
}

void PageList::CtrlUp()
{
    if(m_hexViewRowStartOffset > 0)
    {
        m_hexViewRowStartOffset--;
    }
}

void PageList::CtrlDown()
{
    if(m_hexViewRowStartOffset + m_pktViewRowCount < m_pktDataRows)
    {
        m_hexViewRowStartOffset++;
    }
}

void PageList::CtrlPageUp()
{
    if(m_hexViewRowStartOffset > m_pktViewRowCount)
    {
        m_hexViewRowStartOffset -= m_pktViewRowCount;
    }
    else
    {
        m_hexViewRowStartOffset = 0;
    }
}

void PageList::CtrlPageDown()
{
    if(m_hexViewRowStartOffset + m_pktViewRowCount < m_pktDataRows)
    {
        m_hexViewRowStartOffset += m_pktViewRowCount;
    }
}

void PageList::CtrlHome()
{
    m_hexViewRowStartOffset = 0;
}

void PageList::CtrlEnd()
{
    if(m_pktDataRows >= m_pktViewRowCount)
    {
        m_hexViewRowStartOffset = m_pktDataRows - m_pktViewRowCount;
    }
    else
    {
        m_hexViewRowStartOffset = 0;
    }
}


bool PageList::OnMouseEvent(MEVENT event)
{
    if(event.bstate == BUTTON1_CLICKED)
    {
        int32_t idx = GetEntryByRow((uint32_t)event.y);
        if(idx >= 0)
        {
            m_selectedIdx = (uint32_t)idx;
            return true;
        }
    }
    else if(event.bstate == MOUSE_SCROLL_UP)
    {
        LineUp();
        return true;
    }
    else if(event.bstate == MOUSE_SCROLL_DOWN)
    {
        LineDown();
        return true;
    }
    return false;
}