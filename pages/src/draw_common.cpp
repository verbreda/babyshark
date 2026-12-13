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
#include "data.h"
#include <unistd.h>
#include <ncurses.h>
#include <ctype.h>
#include <stdlib.h>
#include <limits.h>

static bool g_colorsEnabled = true;

bool ColorsEnabled()
{
    return g_colorsEnabled && has_colors();
}

uint32_t HexViewRowCount(uint32_t pktLenB)
{
    return (pktLenB + (HEX_BYTES_PER_ROW - 1)) / HEX_BYTES_PER_ROW;
}

std::string MenuBarItemText(const std::string &title)
{
    std::string text = title.substr(0, MENU_BAR_TEXT_WIDTH);
    size_t leftPad = (MENU_BAR_TEXT_WIDTH - text.size()) / 2;
    size_t rightPad = MENU_BAR_TEXT_WIDTH - text.size() - leftPad;

    return " " + std::string(leftPad, ' ') + text +
        std::string(rightPad, ' ');
}

void SetColorsEnabled(bool enabled)
{
    g_colorsEnabled = enabled;
}

void init_colorpairs(void)
{
    if(!ColorsEnabled())
    {
        return;
    }

    for (int bg = 0; bg < 8; bg++)
    {
        for (int fg = 0; fg < 8; fg++)
        {
            init_pair(colornum(fg, bg), fg, bg);
        }
    }
}

int colornum(int fg, int bg)
{
    return 8*(bg & (8-1)) + (fg & (8-1));
}

void setbackground(WINDOW *win, int fg, int bg)
{
    if(!ColorsEnabled())
    {
        wbkgd(win, ' ');
        return;
    }
    wbkgd(win, COLOR_PAIR(colornum(fg, bg)));
}

void setcolor(WINDOW *win, int fg, int bg)
{
    wattroff(win, A_BLINK);
    if(!ColorsEnabled())
    {
        wattroff(win, A_BOLD);
        return;
    }
    wattron(win, COLOR_PAIR(colornum(fg, bg)));
    if (fg & COLOR_BRIGHT)
    {
        wattron(win, A_BOLD);
    }
    else
    {
        wattroff(win, A_BOLD);
    }
}

Status_t InputMACAddress(const char * promptStr, MACAddress & mac)
{
    char str[MAC_ADDRESS_STR_LEN]={0};

    if(STATUS_OK == InputStr(promptStr, str, MAC_ADDRESS_STR_LEN))
    {
        if(STATUS_OK == mac.FromString(str))
        {
            return STATUS_OK;
        }
    }
    return STATUS_ERROR;
}

static bool IsValidChar(int ch)
{
    if((ch < 0) || (ch > 255))
    {
        return false;
    }

    if((ch >= 32 && ch <= 127))
    {
        return true;
    }
    else
    {
        return false;
    }
}

Status_t InputStr(const char * promptStr, char * str, uint32_t maxLen)
{
    int n = 0;

    if((str == NULL) || (maxLen == 0))
    {
        return STATUS_ERROR;
    }
    str[0] = '\0';

    uint32_t height = 5;
    uint32_t width = MAX(maxLen, strlen(promptStr)) + 4;

    if((LINES > 0) && ((uint32_t)LINES < height))
    {
        height = (uint32_t)LINES;
    }
    if((COLS > 0) && ((uint32_t)COLS < width))
    {
        width = (uint32_t)COLS;
    }
    if((height < 5) || (width < 5))
    {
        return STATUS_ERROR;
    }

    int startY = (LINES/2 - height/2);
    int startX = (COLS/2 - width/2);
    if(startY < 0)
    {
        startY = 0;
    }
    if(startX < 0)
    {
        startX = 0;
    }

    WINDOW *pTmpWin = newwin(height, width, startY, startX);
    if(pTmpWin == NULL)
    {
        return STATUS_ERROR;
    }
    setbackground(pTmpWin, COLOR_BLACK, COLOR_WHITE);
    box(pTmpWin, 0 , 0);
    mvwprintw(pTmpWin, 1, 2, "%s", promptStr);
    setcolor(pTmpWin, COLOR_BRIGHT_WHITE, COLOR_BLACK);
    mvwprintw(pTmpWin, 3, 2, "%-*s", width-4, " ");

    wmove(pTmpWin, 3, 2);

	wrefresh(pTmpWin);

    Status_t retval = STATUS_ERROR;

    for(;;)
    {
        int ch = wgetch(pTmpWin);

        if((ch == '\n') || (ch == KEY_ENTER))
        {
            retval = STATUS_OK;
            break;
        }
        else if((ch == 0x8)||(ch == KEY_BACKSPACE)|| (ch ==0x7f))
        {
            if(n > 0)
            {
                n--;
                str[n]=0;

                int x,y;
                getyx(pTmpWin,y,x);
                mvwaddch(pTmpWin, y, x-1, ' ');
                wmove(pTmpWin, y, x-1);
            }
        }
        else if(ch == 0x1b) //escape
        {
            break;
        }
        else if(IsValidChar(ch))
        {
            if(n < (int)maxLen-1)
            {
                waddch(pTmpWin, ch);
                str[n++]=(char)ch;
                str[n]=0;
            }
        }
    }

    delwin(pTmpWin);

    return retval;
}

Status_t InputIPv4Address(const char * promptStr, IPv4Address & ip)
{
    char str[IPV4_MAX_STR_LEN]={0};

    if(STATUS_OK == InputStr(promptStr, str, IPV4_MAX_STR_LEN))
    {
        if(STATUS_OK == ip.FromString(str))
        {
            return STATUS_OK;
        }
    }
    return STATUS_ERROR;
}

Status_t InputS32(const char * promptStr, int32_t *pNum, int32_t min, int32_t max)
{
    char str[16]={0};
    if(STATUS_OK == InputStr(promptStr, str, sizeof(str)))
    {
        char *pEnd = NULL;
        long val = strtol(str, &pEnd, 10);
        if((pEnd != str) && (*pEnd == '\0') && (val >= min) && (val <= max))
        {
            *pNum = (int32_t) val;
            return STATUS_OK;
        }
    }

    return STATUS_ERROR;
}

Status_t InputU32(const char * promptStr, uint32_t *pNum, uint32_t min, uint32_t max)
{
    int32_t val =0;
    if(STATUS_OK == InputS32(promptStr, &val, (int32_t)min, (int32_t)max))
    {
        *pNum = (uint32_t)val;
        return STATUS_OK;
    }
    return STATUS_ERROR;
}

Status_t InputU8(const char * promptStr, uint8_t *pNum, uint8_t min, uint8_t max)
{
    int32_t val =0;
    if(STATUS_OK == InputS32(promptStr, &val, (int32_t)min, (int32_t)max))
    {
        *pNum = (uint8_t)val;
        return STATUS_OK;
    }
    return STATUS_ERROR;
}

Status_t InputU16(const char * promptStr, uint16_t *pNum, uint16_t min, uint16_t max)
{
    int32_t val =0;
    if(STATUS_OK == InputS32(promptStr, &val, (int32_t)min, (int32_t)max))
    {
        *pNum = (uint16_t)val;
        return STATUS_OK;
    }
    return STATUS_ERROR;
}
