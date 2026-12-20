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
#include "page_ifaces.h"
#include <net/if.h>
#include <unistd.h>
#include <string>

#define COL_IDX_ID 0
#define COL_IDX_NAME 1
#define COL_IDX_MAC 2
#define COL_IDX_IP 3
#define COL_IDX_RX_STATUS 4
#define COL_IDX_TX_STATUS 5

static const std::string g_colHeaders[] = 
{
    "Id",
    "Interface",
    "MAC Address", 
    "IPv4 Address",
    "RX Status",
    "TX Status"
};

static const uint32_t g_colWidths[] = 
{
    2,
    IFNAMSIZ,
    MAC_ADDRESS_STR_LEN-1,
    IPV4_MAX_STR_LEN-1,
    9,
    9
};

static const Align g_colAlign[] = 
{
    AlignRight,
    AlignLeft,
    AlignLeft,
    AlignLeft,
    AlignLeft,
    AlignLeft
};

PageIfaces::PageIfaces(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data) : 
    PageBase(pWin, rows, cols, data, "IF"), 
    TableDef(data.Config, HEADER_ROW_START, rows-5, cols)
{
}


void PageIfaces::Resize(uint32_t rows, uint32_t cols)
{
    PageBase::Resize(rows, cols);
    TableDef::SetSize(rows-5, cols);
}

uint32_t PageIfaces::GetColumnWidth(uint32_t colIdx)
{
    return g_colWidths[colIdx];
}

Align PageIfaces::GetColumnAlignment(uint32_t colIdx)
{
    return g_colAlign[colIdx];
}

std::string PageIfaces::GetColumnHeader1(uint32_t colIdx)
{
    return g_colHeaders[colIdx];
}

uint32_t PageIfaces::GetColumnCount(void)
{
    return 6;
}

uint32_t PageIfaces::GetRowCount(void)
{
    return (uint32_t)GetData().InterfaceCount();
}

std::string PageIfaces::GetCellStringData(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    std::string str = "";
    const pcap_iface_mgr::InterfaceInfo info = GetData().InterfaceAt(entryIdx);
    const pcap_iface_mgr::InterfaceSession* pSession =
        GetData().SessionAt(entryIdx);
    if((pSession != NULL) && !info.name.empty())
    {
        switch(col)
        {
            case COL_IDX_ID:
            str = std::to_string(entryIdx);
            break;

            case COL_IDX_NAME:
            str = info.name;
            break;

            case COL_IDX_MAC:
            str = MACAddress(info.mac.bytes).ToString();
            break;

            case COL_IDX_IP:
            str = IPv4Address(info.ipv4.bytes[0], info.ipv4.bytes[1],
                info.ipv4.bytes[2], info.ipv4.bytes[3]).ToString();
            break;

            case COL_IDX_RX_STATUS:
            if(pSession->capture_active())
            {
                str = "Active";
            }
            else
            {
                str = "Inactive";
            }
            break;

            case COL_IDX_TX_STATUS:
            if(pSession->transmit_active())
            {
                str = "Active";
            }
            else
            {
                str = "Inactive";
            }
            break;

            default:
            break;
        };
    }

    return str;
}

uint32_t PageIfaces::GetHeaderCount(void)
{
    return 1;
}

ThemeColor PageIfaces::GetCellForeColor(uint32_t entryIdx, uint32_t line, uint32_t col)
{
    const pcap_iface_mgr::InterfaceSession* pSession =
        GetData().SessionAt(entryIdx);

    if(pSession != NULL)
    {
        switch(col)
        {
            case COL_IDX_ID:
            return THEME_COLOR_HEADER_FG;
            break;

            case COL_IDX_RX_STATUS:
            if(pSession->capture_active())
            {
                return THEME_COLOR_ACTIVE_FG;
            }
            else
            {
                return THEME_COLOR_INACTIVE_FG;
            }
            break;

            case COL_IDX_TX_STATUS:
            if(pSession->transmit_active())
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

void PageIfaces::DrawData()
{
    GetData().LockInterfaces();
    TableDef::DrawData(m_pWin);
    GetData().UnlockInterfaces();

    // A startup query can fail before the TUI exists, so surface the stored
    // error here instead of exiting with a broken terminal.
    if(GetData().InterfaceCount() == 0)
    {
        std::string err = GetData().LastQueryError();
        if(!err.empty())
        {
            SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
            mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL,
                "[R]etry interface query; no interfaces: %s", err.c_str());
            return;
        }
    }

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);
    mvwprintw(m_pWin, GetInputRow(), PAGE_INPUT_COL, "[Space] to toggle RX; [R]eload interfaces; Set capture [F]ilter");
}


void PageIfaces::DrawHeaders()
{
    TableDef::DrawHeaders(m_pWin);
}

bool PageIfaces::OnMouseEvent(MEVENT event)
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
    else if(event.bstate == BUTTON1_DOUBLE_CLICKED)
    {
        int32_t idx = GetEntryByRow((uint32_t)event.y);
        if(idx >= 0)
        {
            GetData().SetSelectedIdx((uint32_t)idx);
            return OnKeyPress(' ');
        }
    }
    return false;
}

bool PageIfaces::OnKeyPress(int ch) 
{
    uint32_t selectedPort = GetData().SelectedIdx();

    switch(ch)
    {
    case 'R':
        if(GetData().LoadInterfaces() == STATUS_OK)
        {
            NoticeMsg("Interfaces and addresses reloaded");
        }
        else
        {
            ErrorMsg("ERROR: %s; keeping previous list",
                GetData().LastQueryError().c_str());
        }
    break;

    case ' ':
        if(selectedPort < GetData().InterfaceCount())
        {
            const pcap_iface_mgr::InterfaceSession* pSession =
                GetData().SessionAt(selectedPort);
            if((pSession != NULL) && pSession->capture_active())
            {
                GetData().CloseInterface(selectedPort);
            }
            else
            {
                GetData().OpenInterface(selectedPort);
            }
        }
        return true;
        break;

    case KEY_HOME:
        GetData().Home();
        return true;
        break;

    case KEY_END:
        GetData().End();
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

    case 'F':
        {
            if(selectedPort < GetData().InterfaceCount())
            {
                char tmpStr[128];
                SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
                if(STATUS_OK == InputStr("Set capture filter: ", tmpStr, 64))
                {
                    const pcap_iface_mgr::InterfaceSession* pSession =
                        GetData().SessionAt(selectedPort);
                    if(GetData().SetCaptureFilter(selectedPort, tmpStr) == STATUS_ERROR)
                    {
                        ErrorMsg("ERROR: invalid filter.");
                    }
                    else if((pSession != NULL) && pSession->capture_active())
                    {
                        GetData().CloseInterface(selectedPort);
                        GetData().OpenInterface(selectedPort);
                    }
                }
            }
            else
            {
                ErrorMsg("ERROR: select inteface first.");
            }
            return true;
        }

        default:
        break;
    };

    return false;

}


int32_t PageIfaces::GetSelectedIdx(void)
{
    return (int32_t) GetData().SelectedIdx();
}
