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
#include "page_gen.h"
#include "port.h"
#include "port_list.h"


#define COL_IDX_ID 0
#define COL_IDX_NAME 1
#define COL_IDX_TX_STATUS 2
#define COL_IDX_TX_PKT 3
#define COL_IDX_TX_SEQ 4

#define COL_WIDTH_ID 2
#define COL_WIDTH_NAME IFNAMSIZ
#define COL_WIDTH_TX_STATUS 9
#define COL_WIDTH_TX_PKT 20
#define COL_WIDTH_TX_SEQ 5


#define COL_WIDTH_DEFS 20
#define COL_DEFS_START (m_pageCols-COL_WIDTH_DEFS-1)

static const std::string g_colHeaders[] =
{
    "Id",
    "Interface",
    "TX Status",
    "TX Pkt",
    "SeqNo"
};

static const uint32_t g_colWidths[] =
{
    COL_WIDTH_ID,
    COL_WIDTH_NAME,
    COL_WIDTH_TX_STATUS,
    COL_WIDTH_TX_PKT,
    COL_WIDTH_TX_SEQ
};


static const Align g_colAlign[] =
{
    AlignRight,
    AlignLeft,
    AlignLeft,
    AlignLeft,
    AlignRight
};


PageGen::PageGen(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) :
    PageBase(pWin, rows, cols, data, "Gen"),
    TableDef(data.Config, HEADER_ROW_START, rows-5, cols)
{
}



void PageGen::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);
    TableDef::SetSize(rows-5, cols);
}

uint32_t PageGen::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageGen::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageGen::GetColumnHeader1(uint32_t colIdx)
{
    return g_colHeaders[colIdx];
}

uint32_t PageGen::GetColumnCount(void)
{
    return 5;
}

uint32_t PageGen::GetRowCount(void)
{
    return GetData().Ports.size();
}



std::string PageGen::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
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

            case COL_IDX_TX_STATUS:
            if(pEntry->isTxActive)
            {
                str = "Active";
            }
            else
            {
                str = "Inactive";
            }
            break;

            case COL_IDX_TX_PKT:
            str = pEntry->TxPacket().name;
            break;

            case COL_IDX_TX_SEQ:
            str = std::to_string(pEntry->TxPacket().def.ethHdr.seqNo);
            break;

            default:
            break;
        };
    }

    return str;
}


uint32_t PageGen::GetHeaderCount(void)
{
    return 1;
}


ThemeColor PageGen::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    if(entryIdx >= GetData().Ports.size())
    {
        return THEME_COLOR_NORMAL_FG;
    }
    const PortPCAP *pEntry = GetData().Ports.at(entryIdx);

    if(pEntry != NULL)
    {
        switch(col)
        {
            case COL_IDX_ID:
            return THEME_COLOR_HEADER_FG;
            break;

            case COL_IDX_TX_STATUS:
            if(pEntry->isTxActive)
            {
                return THEME_COLOR_ACTIVE_FG;
            }
            else
            {
                return THEME_COLOR_INACTIVE_FG;
            }
            break;

            default:
            break;
        };
    }

    return THEME_COLOR_NORMAL_FG;
}

void PageGen::DrawData()
{
    GetData().Ports.LockPortList();
    TableDef::DrawData(m_pWin);
    GetData().Ports.UnlockPortList();


    int32_t row = HEADER_ROW_START;
    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, row++, COL_DEFS_START, "Definitions");
    mvwhline(m_pWin, row++, COL_DEFS_START, 0, COL_WIDTH_DEFS);

    SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);

    char ch = 'a';

    for(uint32_t idx = 0; idx < GetConfig().PacketDefs.size(); idx++)
    {
        PktDef def = GetConfig().PacketDefs.at(idx);
        mvwprintw(m_pWin, row, COL_DEFS_START, "%c. %-s", ch, def.name.c_str());
        row++;
        ch++;
    }


    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[Space] transmit; [R]eset seq no; Reset [A]ll seq nos; [+/-] seq");

}


void PageGen::DrawHeaders()
{
    TableDef::DrawHeaders(m_pWin);
}

bool PageGen::OnKeyPress(int ch)
{
    uint32_t selectedPort = GetData().Ports.SelectedIdx();
    PortPCAP *pSelectedPort = NULL;

    if((selectedPort < GetData().Ports.size()) &&
        (GetData().Ports.at(selectedPort) != NULL))
    {
        pSelectedPort = GetData().Ports.at(selectedPort);
    }


    if((ch >= 'a') && (ch < ('a' + (int)GetConfig().PacketDefs.size())))
    {
        if(pSelectedPort != NULL)
        {
            int pktDefIdx = ch - 'a';
            pSelectedPort->SetTxPacket(GetConfig().PacketDefs[pktDefIdx]);
            return true;
        }
    }
    else
    {
        switch(ch)
        {
            case ' ':
            if(pSelectedPort != NULL)
            {
                if(!pSelectedPort->isActive)
                {
                    pSelectedPort->PortOpen();
                }

                if(!pSelectedPort->isTxActive)
                {
                    if(pSelectedPort->TxPacket().name == "undefined")
                    {
                        ErrorMsg("ERROR: need to assign packet definition to interface");
                    }
                    else if(pSelectedPort->StartTransmit() != STATUS_OK)
                    {
                        ErrorMsg("ERROR: unable to start transmit");
                    }
                }
                else
                {
                    pSelectedPort->StopTransmit();
                }
            }

            return true;
            break;

            case 'R':
            case '+':
            case '-':
            if(pSelectedPort != NULL)
            {
                //TX thread owns the live definition; modify a copy and let
                //SetTxPacket() install it under the TX-definition mutex.
                PktDef def = pSelectedPort->TxPacket();
                if(ch == 'R')
                {
                    def.def.ethHdr.seqNo = 0;
                }
                else if(ch == '+')
                {
                    def.def.ethHdr.seqNo++;
                }
                else
                {
                    def.def.ethHdr.seqNo--;
                }
                pSelectedPort->SetTxPacket(def);
            }
            break;

            case 'A':
                for (size_t i = 0; i < GetData().Ports.size(); i++)
                {
                    PortPCAP *pPort = GetData().Ports.at(i);
                    if(pPort == NULL)
                    {
                        continue;
                    }
                    PktDef def = pPort->TxPacket();
                    if(def.def.ethHdr.isRTagged)
                    {
                        def.def.ethHdr.seqNo = 0;
                        pPort->SetTxPacket(def);
                    }
                }
                break;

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
    }

    return false;

}

int32_t PageGen::GetSelectedIdx(void)
{
    return (int32_t) GetData().Ports.SelectedIdx();
}


bool PageGen::OnMouseEvent(MEVENT event)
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
    else if(event.bstate == BUTTON1_DOUBLE_CLICKED)
    {
        int32_t idx = GetEntryByRow((uint32_t)event.y);
        if(idx >= 0)
        {
            GetData().Ports.SetSelectedIdx((uint32_t)idx);
            return OnKeyPress(' ');
        }
    }
    return false;
}
