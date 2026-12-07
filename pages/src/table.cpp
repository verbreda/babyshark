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

#include "table.h"
#include <array>

TableDef::TableDef(ConfigData &config, uint32_t startRow, uint32_t rows, uint32_t cols) : m_config(config)
{
    m_startRow = startRow;
    SetSize(rows, cols);

    m_scrollStartIdx = 0;
}

void TableDef::SetSize(uint32_t rows, uint32_t cols)
{
    m_viewRowCount = rows;
    m_viewColCount = cols;
}


uint32_t TableDef::GetColumnStartPos(uint32_t idx)
{
    uint32_t startPos = 0;

    for(uint32_t c = 0; c < idx; c++)
    {
        startPos += GetColumnWidth(c);
        startPos += COL_GAP;
    }
    
    return startPos;
}


uint32_t TableDef::GetTableWidth(void)
{
    uint32_t GetTableWidth = 0;
    for(uint32_t c = 0; c < GetColumnCount(); c++)
    {
        if(c>0)
        {
            GetTableWidth += COL_GAP;
        }
        GetTableWidth += GetColumnWidth(c);
    }
    return GetTableWidth;
}

void TableDef::DrawHeaders(WINDOW *pWin)
{
    uint32_t row = m_startRow;
    wmove(pWin, row, COL_S);
    wclrtobot(pWin);

    setcolor(pWin, 
        m_config.GetSelectedTheme().colors[THEME_COLOR_HEADER_FG], 
        m_config.GetSelectedTheme().colors[THEME_COLOR_PRIMARY_BG]); 
    
    if(COLS <  (int)GetTableWidth())
    {
        mvwprintw(pWin, 2, 0, "Terminal too small to show table");
        return;
    }

    for(uint32_t colIdx = 0; colIdx < GetColumnCount(); colIdx++)
    {
        uint32_t width = GetColumnWidth(colIdx);
        size_t hdrLen = GetColumnHeader1(colIdx).length();
        uint32_t indent = (width > hdrLen) ? (uint32_t)((width - hdrLen)/2) : 0;

        mvwprintw(pWin, row, 
            GetColumnStartPos(colIdx)+indent, 
            "%s", 
            GetColumnHeader1(colIdx).c_str());
        
        if(GetHeaderCount() == 2)
        {
            hdrLen = GetColumnHeader2(colIdx).length();
            indent = (width > hdrLen) ? (uint32_t)((width - hdrLen)/2) : 0;

            mvwprintw(pWin, row+1, 
                GetColumnStartPos(colIdx)+indent, 
                "%s", 
                GetColumnHeader2(colIdx).c_str());
            
            mvwhline(pWin, row+2, 
                GetColumnStartPos(colIdx), 0, 
                GetColumnWidth(colIdx));
        }
        else
        {
            mvwhline(pWin, row+1, 
                GetColumnStartPos(colIdx), 0, 
                GetColumnWidth(colIdx));
        }
    }
}

void TableDef::DrawEntry(WINDOW *pWin, uint32_t entryIdx, uint32_t row)
{
    for(uint32_t line = 0; line < GetRowsPerEntry(); line++)
    {
        wattroff(pWin, A_STANDOUT);

        if(GetSelectedIdx() == (int32_t)entryIdx)
        {
            if(ColorsEnabled())
            {
                setcolor(pWin, 
                    m_config.GetSelectedTheme().colors[THEME_COLOR_SELECTED_FG], 
                    m_config.GetSelectedTheme().colors[THEME_COLOR_SELECTED_BG]); 
            }
            else
            {
                wattron(pWin, A_STANDOUT);
            }
            mvwprintw(pWin, row, 0, "%*s", GetTableWidth(), " ");
        }

        for(uint32_t colIdx = 0; colIdx < GetColumnCount(); colIdx++)
        {
            wattroff(pWin, A_STANDOUT);
            
            if(GetSelectedIdx() == (int32_t)entryIdx)
            {
                if(ColorsEnabled())
                {
                    setcolor(pWin, 
                        m_config.GetSelectedTheme().colors[THEME_COLOR_SELECTED_FG], 
                        m_config.GetSelectedTheme().colors[THEME_COLOR_SELECTED_BG]); 
                }
                else
                {
                    wattron(pWin, A_STANDOUT);
                }
            }
            else
            {
                setcolor(pWin, 
                    m_config.GetSelectedTheme().colors[GetCellForeColor(entryIdx, line, colIdx)], 
                    m_config.GetSelectedTheme().colors[GetCellBackColor(entryIdx, line, colIdx)]); 
            }

            std::string str = GetCellStringData(entryIdx, line, colIdx);
            Align align = GetColumnAlignment(colIdx);


            if(align == AlignLeft)
            {
                mvwprintw(pWin, row, GetColumnStartPos(colIdx), "%-*s", 
                    GetColumnWidth(colIdx), str.c_str());
            }
            else if(align == AlignRight)
            {
                mvwprintw(pWin, row, GetColumnStartPos(colIdx), "%*s", 
                    GetColumnWidth(colIdx), str.c_str());
            }
            else
            {
                uint32_t width = GetColumnWidth(colIdx);
                uint32_t leftPad = (width > str.size()) ?
                    (uint32_t)((width - str.size())/2) : 0;
                mvwprintw(pWin, row, GetColumnStartPos(colIdx)+leftPad, "%-s", 
                    str.c_str());
            }
        }
        row++;
    }
}

int32_t TableDef::GetEntryByRow(uint32_t r)
{
    uint32_t row = GetHeaderCount() + 1 + m_startRow;
    uint32_t rowsPerEntry = GetRowsPerEntry();
    uint32_t entriesPerView = (rowsPerEntry > 0) ? m_viewRowCount/rowsPerEntry : 0;

    for(uint32_t entryIdx = m_scrollStartIdx; entryIdx < m_scrollStartIdx + entriesPerView; entryIdx ++)
    {
        if(entryIdx < GetRowCount())
        {
            if((r >= row) && (r <= row + (GetRowsPerEntry()-1)))
            {
                return (int32_t)entryIdx;
            }
            row += GetRowsPerEntry();
        }
        else
        {
            break;
        }
    }

    return -1;
}

void TableDef::DrawData(WINDOW *pWin)
{
    uint32_t row = GetHeaderCount() + 1 + m_startRow;

    wmove(pWin, row, COL_S);
    wclrtobot(pWin);

    int32_t selectedIdx = GetSelectedIdx();
    if(selectedIdx < 0)
    {
        selectedIdx = 0;
    }
    uint32_t selected = (uint32_t)selectedIdx;

    uint32_t rowsPerEntry = GetRowsPerEntry();
    uint32_t entriesPerView = (rowsPerEntry > 0) ? m_viewRowCount/rowsPerEntry : 0;

    uint32_t scrollStart = m_scrollStartIdx;
    if(selected < scrollStart)
    {
        scrollStart = selected;
    }
    else if(entriesPerView > 0 && selected >= scrollStart + entriesPerView)
    {
        scrollStart = (selected + 1 > entriesPerView) ?
            selected + 1 - entriesPerView : 0;
    }

    uint32_t rowCount = GetRowCount();
    uint32_t maxScrollStart = (rowCount > entriesPerView) ?
        rowCount - entriesPerView : 0;
    if(scrollStart > maxScrollStart)
    {
        scrollStart = maxScrollStart;
    }
    m_scrollStartIdx = scrollStart;

    if(COLS <  (int)GetTableWidth())
    {
        mvwprintw(pWin, 2, 0, "Terminal too small to show table");
        return;
    }

    for(uint32_t entryIdx = m_scrollStartIdx; entryIdx < m_scrollStartIdx + entriesPerView; entryIdx ++)
    {
        if(entryIdx < GetRowCount())
        {
            DrawEntry(pWin, entryIdx, row);
            row+= GetRowsPerEntry();
        }
        else
        {
            break;
        }
    }
}

