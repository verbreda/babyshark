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

#include "page_base.h"
#include "data.h"
#include "draw_common.h"
#include <string>
#include <vector>
#include <unistd.h>
#include <stdio.h>
#include <stdarg.h>
#include <algorithm>


static uint32_t FillHdrColors(uint8_t *hdrColors, uint32_t hdrOffset,
    uint8_t color, uint32_t len)
{
    if(hdrOffset >= ETH_MAX_PKT_LEN_B)
    {
        return 0;
    }

    uint32_t copyLen = std::min(len, ETH_MAX_PKT_LEN_B - hdrOffset);
    if(copyLen > 0)
    {
        memset(&hdrColors[hdrOffset], color, copyLen);
    }
    return copyLen;
}


PageBase::PageBase(WINDOW *pWin, uint32_t rows, uint32_t cols, Data & data, const std::string &title) :
    m_pWin(pWin), m_pageRows(rows), m_pageCols(cols), m_data(data), m_title(title)
{
}


void PageBase::ErrorMsg(const char *fmt, ...)
{
    //Heap-allocated so the buffer size follows the current page width without
    //relying on a non-standard variable-length array.
    std::vector<char> buf((size_t)m_pageCols + 1);
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf.data(), buf.size(), fmt, args);
    va_end(args);

    int height = std::min(5, LINES);
    int width = std::min((int)strlen(buf.data()) + 4, COLS);

    if((height < 4) || (width < 4))
    {
        return;
    }

    int startY = std::max((LINES - height)/2, 0);
    int startX = std::max((COLS - width)/2, 0);

    WINDOW *pTmpWin = newwin(height, width, startY, startX);
    if(pTmpWin == NULL)
    {
        return;
    }
    setbackground(pTmpWin, COLOR_WHITE, COLOR_RED);
    box(pTmpWin, 0 , 0);
    mvwprintw(pTmpWin, 2, 2, "%s", buf.data());

    wrefresh(pTmpWin);
    sleep(2);
    delwin(pTmpWin);
}

void PageBase::NoticeMsg(const char *fmt, ...)
{
    std::vector<char> buf((size_t)m_pageCols + 1);
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf.data(), buf.size(), fmt, args);
    va_end(args);

    int height = std::min(5, LINES);
    int width = std::min((int)strlen(buf.data()) + 4, COLS);

    if((height < 4) || (width < 4))
    {
        return;
    }

    int startY = std::max((LINES - height)/2, 0);
    int startX = std::max((COLS - width)/2, 0);

    WINDOW *pTmpWin = newwin(height, width, startY, startX);
    if(pTmpWin == NULL)
    {
        return;
    }
    setbackground(pTmpWin, COLOR_BLACK, COLOR_WHITE);
    box(pTmpWin, 0 , 0);
    mvwprintw(pTmpWin, 2, 2, "%s", buf.data());

    wrefresh(pTmpWin);
    sleep(2);
    delwin(pTmpWin);
}

void PageBase::SetThemeColor(ThemeColor fg, ThemeColor bg)
{
    if(ColorsEnabled())
    {
        setcolor(m_pWin,
            GetConfig().GetThemeColor(fg),
            GetConfig().GetThemeColor(bg));
    }
    else
    {
        switch(fg)
        {
            case THEME_COLOR_MENU_SELECTED_FG:
            case THEME_COLOR_SELECTED_FG:
            wattron(m_pWin, A_STANDOUT);
            break;

            default:
            wattroff(m_pWin, A_STANDOUT);
            break;
        };
    }
}

void PageBase::DrawPacketHexView(PktParser & pkt,
    uint32_t startRow, uint32_t startCol,
    uint32_t rowCount, uint32_t colCount,
    uint32_t dataRowStartOffset, bool ascii)
{
    uint8_t hdrColors[ETH_MAX_PKT_LEN_B];
    memset(hdrColors, COLOR_BRIGHT_WHITE, sizeof(hdrColors));

    uint32_t row = startRow;
    uint64_t lastRow = (uint64_t)startRow + rowCount;
    if(lastRow > (uint32_t)getmaxy(m_pWin))
    {
        lastRow = (uint32_t)getmaxy(m_pWin);
    }

    uint32_t hdrOffset = 0;

    bool securePayload = false;

    if(pkt.ethHdr.isValid)
    {
        if(pkt.ethHdr.isCTagged)
        {
            hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_CYAN,
                ETH_MIN_HDR_LEN_B + ETH_VLAN_TAG_LEN_B);
        }
        else
        {
            hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_CYAN,
                ETH_MIN_HDR_LEN_B);

            if(pkt.ethHdr.ethType == ETH_TYPE_MACSEC)
            {
                hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_RED,
                    ETH_HDR_OFF_SECTAG);
                securePayload = true;
            }
        }
    }

    if(pkt.ipHdr.isValid)
    {
        hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_YELLOW,
            pkt.ipHdr.IHL*4);
    }
    if(pkt.ipv6Hdr.isValid)
    {
        hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_YELLOW, 40);
    }

    if(pkt.udpHdr.isValid)
    {
        hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_GREEN, 8);
    }

    if(pkt.tcpHdr.isValid)
    {
        hdrOffset += FillHdrColors(hdrColors, hdrOffset, COLOR_BRIGHT_MAGENTA,
            pkt.tcpHdr.dataOffset*4);
    }

    uint8_t *pPtr = pkt.lastPacket;

    int col = startCol;
    uint32_t copyLen = MIN(pkt.pktLenB, ETH_MAX_PKT_LEN_B);

    //for each row
    uint64_t startByte = (uint64_t)dataRowStartOffset * HEX_BYTES_PER_ROW;
    for(uint64_t b = startByte; b < copyLen; b += HEX_BYTES_PER_ROW)
    {
        if((uint64_t)row >= lastRow)
        {
            break;
        }

        //Print offset
        col = startCol;
        wmove(m_pWin, row, col);
        SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
        mvwprintw(m_pWin, row, col, "%4u ", (uint32_t)b);

        if(securePayload)
        {
            setcolor(m_pWin, COLOR_BRIGHT_RED,
                GetConfig().GetThemeColor(THEME_COLOR_PRIMARY_BG));
        }

        //Print hex data
        for(uint32_t i = 0; i < HEX_BYTES_PER_ROW; i++)
        {
            if(b + i >= copyLen)
            {
                break;
            }

            if(!securePayload)
            {
                if(b + i < ETH_MAX_PKT_LEN_B)
                {
                    setcolor(m_pWin, hdrColors[b+i],
                        GetConfig().GetThemeColor(THEME_COLOR_PRIMARY_BG));
                }
                else
                {
                    SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
                }
            }

            wprintw(m_pWin, "%02x ", pPtr[b+i]);

            //Add gap
            if(i == 7)
            {
                wprintw(m_pWin, "  ");
            }
        }

        col=startCol + 56;
        wmove(m_pWin, row, col);


        setcolor(m_pWin, COLOR_WHITE,
            GetConfig().GetThemeColor(THEME_COLOR_PRIMARY_BG));

        if(ascii)
        {
            //Print ascii data
            for(uint32_t i = 0; i < HEX_BYTES_PER_ROW; i++)
            {
                if(b + i >= copyLen)
                {
                    break;
                }


                char ch = (char)pPtr[b+i];
                if((ch <= 31) || (ch == 127))
                {
                    ch = '.';
                }

                waddch(m_pWin, ch);

                //Add gap
                if(i == 7)
                {
                    wprintw(m_pWin, "  ");
                }
            }
        }

        row++;
    }
}

void PageBase::DrawPacketDecodeView(PktParser & pkt, uint32_t startRow, uint32_t rowCount,
    uint32_t dataRowStartOffset)
{
    uint32_t col = 2;

    uint32_t row = startRow;

    wmove(m_pWin, row, col);

    SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);

    std::string str = pkt.ToString();

    uint32_t dataRow = 0;

    for(uint32_t i = 0; i < str.size(); i++)
    {
        if(dataRow >= dataRowStartOffset)
        {
            waddch(m_pWin, str[i]);

            if(str[i] == '\n')
            {
                row++;
                wmove(m_pWin, row, col);
            }
        }

        if(str[i] == '\n')
        {
            dataRow++;

            if(dataRow >= dataRowStartOffset + rowCount)
            {
                break;
            }
        }
    }
}

void PageBase::Resize(uint32_t rows, uint32_t cols)
{
    m_pageRows = rows;
    m_pageCols = cols;
}
