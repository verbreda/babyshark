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

#include "draw_common.h"
#include "page_protos.h"
#include "data.h"
#include "page_arp.h"
#include "page_igmp.h"
#include "page_icmp.h"



PageProtos::PageProtos(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) : 
    PageBase(pWin, rows, cols, data, "Protos")
{
    m_subPages.push_back(new PageARP(m_pWin, m_pageRows, m_pageCols, m_data));
    m_subPages.push_back(new PageIGMP(m_pWin, m_pageRows, m_pageCols, m_data));
    m_subPages.push_back(new PageICMP(m_pWin, m_pageRows, m_pageCols, m_data));

    m_currentPageIdx = 0;
}

PageProtos::~PageProtos()
{
    for(size_t i =0; i<m_subPages.size(); i++)
    {
        delete m_subPages[i];
    }
    m_subPages.clear();
}


void PageProtos::DrawSubModeBar()
{
    int row = SUBPAGE_MODE_ROW;

    // Match the main mode bar's fixed-size slots so clicks land on the
    // visible label.
    SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
    mvwhline(m_pWin, row, 0, ' ', m_pageCols);

    int col = MENU_BAR_START_COL;
    for(uint32_t i = 0; i < m_subPages.size(); i++)
    {
        if(m_currentPageIdx == i)
        {
            SetThemeColor(THEME_COLOR_SELECTED_FG, THEME_COLOR_SELECTED_BG);
        }
        else
        {
            SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
        }

        std::string item = MenuBarItemText(m_subPages[i]->Title());
        mvwprintw(m_pWin, row, col, "%s", item.c_str());
        col += MENU_BAR_SLOT_WIDTH;
    }

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    col += 4;
    mvwprintw(m_pWin, row, col, " %-s", "(Tab to change)");
}


bool PageProtos::OnSubModeBarClicked(int c)
{
    int col = MENU_BAR_START_COL;

    for(uint32_t i = 0; i < m_subPages.size(); i++)
    {
        if((c >= col) && (c < (col + MENU_BAR_SLOT_WIDTH)))
        {
            m_currentPageIdx = i;
            return true;
        }
        col += MENU_BAR_SLOT_WIDTH;
    }
    return false;
}

void PageProtos::DrawHeaders()
{

    DrawSubModeBar();

    m_subPages[m_currentPageIdx]->DrawHeaders();
}


void PageProtos::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);

    for(size_t i =0; i<m_subPages.size(); i++)
    {
        m_subPages[i]->Resize(rows, cols);
    }
}

void PageProtos::DrawData()
{
    m_subPages[m_currentPageIdx]->DrawData();
}


bool PageProtos::OnKeyPress(int ch) 
{
    if(ch == '\t')
    {
        m_currentPageIdx = (m_currentPageIdx+1)%m_subPages.size();
        return true;
    }
    else
    {
        return m_subPages[m_currentPageIdx]->OnKeyPress(ch);
    }
}

bool PageProtos::OnMouseEvent(MEVENT event)
{
    if((event.y == SUBPAGE_MODE_ROW)&&(event.bstate == BUTTON1_CLICKED))
    {
        return OnSubModeBarClicked(event.x);
    }
    if(m_subPages[m_currentPageIdx]->OnMouseEvent(event))
    {
        return true;
    }
    return false;
}