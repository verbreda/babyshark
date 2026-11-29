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
#include "data.h"


#define COL_0 (COL_S)
#define COL_0_WIDTH 32
#define COL_1 (COL_0 + COL_0_WIDTH + COL_GAP)
#define COL_1_WIDTH 9

#define DATA_ROW_START 3

PageStats::PageStats(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data): 
    PageBase(pWin, rows, cols, data, "Stat")
{
}

void PageStats::DrawHeaders()
{
    int row = HEADER_ROW_START;

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, row, COL_0, "%s", "Cummulative Statistic");
    mvwhline(m_pWin, row+1, COL_0, 0, COL_0_WIDTH);

    mvwprintw(m_pWin, row, COL_1, "%s", "Value");
    mvwhline(m_pWin, row+1, COL_1, 0, COL_1_WIDTH);
}


void PageStats::DrawData()
{
    int row = DATA_ROW_START;

    char tmpStr[10];

    SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);

    mvwprintw(m_pWin, row, COL_0, "%s", "Packets");
    mvwprintw(m_pWin, row++, COL_1, "%*" PRIu64, COL_1_WIDTH, GetData().Stats.TotalPkts());

	mvwprintw(m_pWin, row, COL_0, "%s", "Data bytes");
    mvwprintw(m_pWin, row++, COL_1, "%*" PRIu64, COL_1_WIDTH, GetData().Stats.TotalDataBytes());

    mvwprintw(m_pWin, row, COL_0, "%s", "Wire bytes");
    mvwprintw(m_pWin, row++, COL_1, "%*" PRIu64, COL_1_WIDTH, GetData().Stats.TotalWireBytes());


    mvwprintw(m_pWin, row, COL_0, "%s", "Data Bandwidth (bps)");
    Base10ToSIStr(GetData().Stats.DataBandwidth(), tmpStr, sizeof(tmpStr));
    mvwprintw(m_pWin, row++, COL_1, "%*s", COL_1_WIDTH, tmpStr);

    mvwprintw(m_pWin, row, COL_0, "%s", "Wire Bandwidth (bps)");
    Base10ToSIStr(GetData().Stats.WireBandwidth(), tmpStr, sizeof(tmpStr));
    mvwprintw(m_pWin, row++, COL_1, "%*s", COL_1_WIDTH, tmpStr);


    mvwprintw(m_pWin, row, COL_0, "%s", "Peak Data Bandwidth (bps)");
    Base10ToSIStr(GetData().Stats.PeakDataBandwidth(), tmpStr, sizeof(tmpStr));
    mvwprintw(m_pWin, row++, COL_1, "%*s", COL_1_WIDTH, tmpStr);

    mvwprintw(m_pWin, row, COL_0, "%s", "Peak Wire Bandwidth (bps)");
    Base10ToSIStr(GetData().Stats.PeakWireBandwidth(), tmpStr, sizeof(tmpStr));
    mvwprintw(m_pWin, row++, COL_1, "%*s", COL_1_WIDTH, tmpStr);
}
