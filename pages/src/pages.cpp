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


#include "pages.h"
#include "draw_common.h"
#include "page_l2.h"
#include "page_l3.h"
#include "page_raw.h"
#include "page_igmp.h"
#include "page_protos.h"
#include "page_stats.h"
#include "page_help.h"
#include "page_ifaces.h"
#include "page_gen.h"
#include "page_pkts.h"
#include "page_list.h"
#include "page_log.h"
#include "page_options.h"
#include "data.h"
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <csignal>
#include <cstring>

// Signal handlers may only perform async-signal-safe work. They record the
// signal and post a byte to this pipe; the GUI thread performs the ncurses
// shutdown from its normal loop.
static int g_signalPipe[2] = {-1, -1};
static volatile sig_atomic_t g_terminationSignal = 0;
static const int g_handledSignals[] = {SIGTERM, SIGHUP, SIGINT};
static struct sigaction g_previousSignalActions[
    sizeof(g_handledSignals) / sizeof(g_handledSignals[0])];
static size_t g_installedSignalCount = 0;

static void OnTerminationSignal(int sig)
{
    int savedErrno = errno;

    g_terminationSignal = sig;

    if(g_signalPipe[1] >= 0)
    {
        uint8_t byte = (uint8_t)sig;
        ssize_t ignored = write(g_signalPipe[1], &byte, sizeof(byte));
        (void)ignored;
    }

    errno = savedErrno;
}

bool InstallTerminationSignalHandlers()
{
    const size_t signalCount =
        sizeof(g_handledSignals) / sizeof(g_handledSignals[0]);
    if(g_installedSignalCount == signalCount)
    {
        return true;
    }

    if(g_signalPipe[0] < 0 && pipe(g_signalPipe) != 0)
    {
        return false;
    }

    for(int i = 0; i < 2; i++)
    {
        int statusFlags = fcntl(g_signalPipe[i], F_GETFL, 0);
        int descriptorFlags = fcntl(g_signalPipe[i], F_GETFD, 0);
        if(statusFlags < 0 || descriptorFlags < 0 ||
            fcntl(g_signalPipe[i], F_SETFL, statusFlags | O_NONBLOCK) < 0 ||
            fcntl(g_signalPipe[i], F_SETFD, descriptorFlags | FD_CLOEXEC) < 0)
        {
            close(g_signalPipe[0]);
            close(g_signalPipe[1]);
            g_signalPipe[0] = g_signalPipe[1] = -1;
            return false;
        }
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = OnTerminationSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    g_terminationSignal = 0;
    uint8_t staleByte = 0;
    while(read(g_signalPipe[0], &staleByte, sizeof(staleByte)) > 0)
    {
        // Drain stale signals before installing handlers.
    }

    for(size_t i = 0; i < signalCount; i++)
    {
        if(sigaction(g_handledSignals[i], &action,
            &g_previousSignalActions[i]) != 0)
        {
            while(g_installedSignalCount > 0)
            {
                --g_installedSignalCount;
                sigaction(g_handledSignals[g_installedSignalCount],
                    &g_previousSignalActions[g_installedSignalCount], NULL);
            }
            return false;
        }
        ++g_installedSignalCount;
    }

    return true;
}

int ConsumeTerminationSignal()
{
    if(g_signalPipe[0] >= 0)
    {
        uint8_t byte = 0;
        while(read(g_signalPipe[0], &byte, sizeof(byte)) > 0)
        {
            // Drain the pipe; the sig_atomic_t stores the last signal.
        }
    }

    return (int)g_terminationSignal;
}

int TerminationSignal()
{
    return (int)g_terminationSignal;
}

void ShutdownTerminationSignalHandlers()
{
    while(g_installedSignalCount > 0)
    {
        --g_installedSignalCount;
        sigaction(g_handledSignals[g_installedSignalCount],
            &g_previousSignalActions[g_installedSignalCount], NULL);
    }
    // Keep the pipe descriptors open: a handler that was already running on
    // another thread may still be writing to the pipe while dispositions are
    // restored. The process reclaims them at exit.
}

WINDOW *NcursesSession::Begin()
{
    if(m_active)
    {
        return stdscr;
    }

    WINDOW *pWin = initscr();
    m_active = (pWin != NULL);
    return pWin;
}

void NcursesSession::End()
{
    if(!m_active)
    {
        return;
    }
    m_active = false;
    RestoreTerminal();
}

void RestoreTerminal()
{
    // Function-local flag keeps repeated calls from ending ncurses more than
    // once. This is only called from normal code, never from a signal handler.
    static bool restored = false;
    if(restored)
    {
        return;
    }
    restored = true;
    endwin();
}


static const char * g_shark =
    " ____          ______     __   _____ _    _          _____  _  __\n"
    "|  _ \\   /\\   |  _ \\ \\   / /  / ____| |  | |   /\\   |  __ \\| |/ /\n"
    "| |_) | /  \\  | |_) \\ \\_/ /  | (___ | |__| |  /  \\  | |__) | ' / \n"
    "|  _ < / /\\ \\ |  _ < \\   /    \\___ \\|  __  | / /\\ \\ |  _  /|  <  \n"
    "| |_) / ____ \\| |_) | | |     ____) | |  | |/ ____ \\| | \\ \\| . \\ \n"
    "|____/_/    \\_\\____/  |_|    |_____/|_|  |_/_/    \\_\\_|  \\_\\_|\\_\\\n";

void Pages::ShowSplash(void)
{
    wclear(m_pWin);
    wmove(m_pWin, 0, 0);

#if 0
    int c = 0;
    int r = 0;

    wprintw(m_pWin, "Colors: %d ColorPairs %d", COLORS, COLOR_PAIRS);
    r++;

    for (int bg = 0; bg < 8; bg++)
    {
        if(bg % 2 ==0)
        {
            c = 0;
            r++;
        }

        wmove(m_pWin, r, c);
        for (int fg = 0; fg < 8; fg++)
        {
            wattron(m_pWin, COLOR_PAIR(colornum(fg, bg)));
            wprintw(m_pWin, "%02d", colornum(fg, bg));
            c+=2;
            wattroff(m_pWin, COLOR_PAIR(colornum(fg, bg)));
            waddch(m_pWin, ' ');
            c++;
        }
    }
    r++;

    wattron(m_pWin, A_BOLD);
    for (int bg = 0; bg < 8; bg++)
    {
        if(bg % 2 ==0)
        {
            c = 0;
            r++;
        }

        wmove(m_pWin, r, c);
        for (int fg = 0; fg < 8; fg++)
        {
            wattron(m_pWin, COLOR_PAIR(colornum(fg, bg)));
            wprintw(m_pWin, "%02d", colornum(fg, bg));
            c+=2;
            wattroff(m_pWin, COLOR_PAIR(colornum(fg, bg)));
            waddch(m_pWin, ' ');
            c++;
        }
    }
    r++;

    wattroff(m_pWin, A_BOLD);

    while(getch() == -1)
    {
        sleep(1);
    }
#endif

    char msg[1024];

    snprintf(msg, sizeof(msg),
        "%s\n"
        "\n"
        "Network Sniffer\n"
        "Version %s\n"
        "Config: %s\n"
        "Rows: %02u Cols: %02u\n"
        "\n"
        "Copyright (c) 2023 David Verbree\n"
        "\n"
        "MIT License. See LICENSE file for full license text.\n",
        g_shark,
        VERSION,
        m_data.GetConfigFilePath().c_str(),
        m_pageRows,
        m_pageCols
        );


    uint32_t row = 0;
    uint32_t col = 0;

    SetThemeColor(THEME_COLOR_HEADER_FG, THEME_COLOR_PRIMARY_BG);

    for(uint32_t i =0; i< strlen(msg); i++)
    {
        switch(msg[i])
        {
            default:
            if((row < m_pageRows) && (col < m_pageCols))
            {
                mvwaddch(m_pWin, row, col, msg[i]);
            }
            col++;
            break;
            case '\n':
            row++;
            col = 0;
            break;
        }
    }

    wrefresh(m_pWin);
    sleep(1);

}

#define WIDTH 80
#define HEIGHT 25


// ncurses assigns the numeric codes for kUP5/kDN5/kHOM5/... dynamically from
// the terminfo entry (and they differ by build and by terminal). Hard-coded
// values therefore only work on the machine they were captured on. Bind the
// escape sequences to our own stable codes instead; define_key() overrides
// ncurses' built-in mappings, so modified navigation keys work with any TERM.
static void DefineControlKeys(void)
{
    define_key("\033[1;5A", KEY_CTRL_UP);
    define_key("\033[1;5B", KEY_CTRL_DN);
    define_key("\033[1;5H", KEY_CTRL_HOME);
    define_key("\033[1;5F", KEY_CTRL_END);
    define_key("\033[5;5~", KEY_CTRL_PGUP);
    define_key("\033[6;5~", KEY_CTRL_PGDN);

    // Older terminals omit the "1;" modifier on modified cursor keys.
    define_key("\033[5A", KEY_CTRL_UP);
    define_key("\033[6B", KEY_CTRL_DN);
}


Pages::Pages(Data &data) : m_data(data)
{
    m_pWin = m_session.Begin();

    if(ColorsEnabled())
    {
        use_default_colors();
        start_color ();
        init_colorpairs();

        setbackground(m_pWin,
            GetConfig().GetThemeColor(THEME_COLOR_NORMAL_FG),
            GetConfig().GetThemeColor(THEME_COLOR_PRIMARY_BG));
    }

    //raw();  //instead of cbreak(); so we can capture ctrl-c and exit gracefully
    raw();
    //cbreak();
    noecho();
    meta(m_pWin, TRUE);

    keypad(m_pWin, TRUE);
    nodelay(m_pWin, TRUE);

    DefineControlKeys();

    //Restore normal stdout functionality
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    mousemask(ALL_MOUSE_EVENTS, NULL);

    m_pageCols = COLS;
    m_pageRows = LINES;

    ShowSplash();

    m_pages[MODE_IFACES] = new PageIfaces(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_L2] = new PageL2(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_L3] = new PageL3(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_RAW] = new PageRaw(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_LIST] = new PageList(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_PROTOS] = new PageProtos(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_STATS] = new PageStats(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_GEN] = new PageGen(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_PKTS] = new PagePkts(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_LOG] = new PageLog(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_OPTIONS] = new PageOptions(m_pWin, m_pageRows, m_pageCols, m_data);
    m_pages[MODE_HELP] = new PageHelp(m_pWin, m_pageRows, m_pageCols, m_data);

    m_mode = MODE_IFACES;
    m_pCurrentPage = m_pages[MODE_IFACES];
    m_refreshPage = true;
}

Pages::~Pages()
{
    for(Mode_e m = MODE_IFACES; m < MODE_COUNT; ++m)
    {
        delete m_pages[m];
    }
}

void Pages::Resize(uint32_t rows, uint32_t cols)
{
    m_pageRows = rows;
    m_pageCols = cols;

    for(Mode_e m = MODE_IFACES; m < MODE_COUNT; ++m)
    {
        m_pages[m]->Resize(rows, cols);
    }
}

void Pages::DrawStatusBar()
{
    SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);
    mvwprintw(m_pWin, GetStatusRow(), 0, "%-*s", m_pageCols, " ");


    SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);
    mvwprintw(m_pWin, GetStatusRow(), 0, "RX: ");

    if(m_data.CapturingCount() > 0 )
    {
        SetThemeColor(THEME_COLOR_STATUS_ENABLE_FG, THEME_COLOR_STATUS_BG);
        wprintw(m_pWin, "%-3s", "on");
    }
    else
    {
        SetThemeColor(THEME_COLOR_STATUS_DISABLE_FG, THEME_COLOR_STATUS_BG);
        wprintw(m_pWin, "%-3s", "off");
    }
    SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);

    //SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);
    wprintw(m_pWin, " TX: ");

    if(m_data.TransmittingCount() > 0)
    {
        SetThemeColor(THEME_COLOR_STATUS_ENABLE_FG, THEME_COLOR_STATUS_BG);
        wprintw(m_pWin, "%-3s", "on");
    }
    else
    {
        SetThemeColor(THEME_COLOR_STATUS_DISABLE_FG, THEME_COLOR_STATUS_BG);
        wprintw(m_pWin, "%-3s", "off");
    }
    SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);

    //SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);
    wprintw(m_pWin, " Mouse: ");
    if(m_data.IsMouseEnabled())
    {
        SetThemeColor(THEME_COLOR_STATUS_ENABLE_FG, THEME_COLOR_STATUS_BG);
        wprintw(m_pWin, "%-3s", "on");
    }
    else
    {
        SetThemeColor(THEME_COLOR_STATUS_DISABLE_FG, THEME_COLOR_STATUS_BG);
        wprintw(m_pWin, "%-3s", "off");
    }
    SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);

    if(m_data.IsPaused())
    {
        setcolor(m_pWin,
            COLOR_BRIGHT_RED,
            GetConfig().GetThemeColor(THEME_COLOR_PRIMARY_BG));
            wattron(m_pWin, A_BLINK);
        const char str[] = " Screen updates paused ";
        int pauseX = (int)(m_pageCols/2) - (int)strlen(str)/2;
        if(pauseX < 0)
        {
            pauseX = 0;
        }
        mvwprintw(m_pWin, GetInputRow(), pauseX, "%s", str);
    }


    SetThemeColor(THEME_COLOR_STATUS_FG, THEME_COLOR_STATUS_BG);
}

bool Pages::OnModeBarClicked(int c)
{
    int col = MENU_BAR_START_COL;

    for(Mode_e m = MODE_IFACES; m < MODE_COUNT; ++m)
    {
        if((c >= col) && (c < (col + MENU_BAR_SLOT_WIDTH)))
        {
            ChangeMode(m);
            return true;
        }
        col += MENU_BAR_SLOT_WIDTH;
    }
    return false;
}

void Pages::DrawModeBar()
{
    int row = MAIN_MODE_ROW;

    // Clear the whole row with the menu background, then draw one fixed-size
    // slot per mode. This keeps the visible labels and mouse hitboxes aligned.
    SetThemeColor(THEME_COLOR_MENU_FG, THEME_COLOR_MENU_BG);
    mvwhline(m_pWin, row, 0, ' ', m_pageCols);

    int col = MENU_BAR_START_COL;
    for(Mode_e m = MODE_IFACES; m < MODE_COUNT; ++m)
    {
        if(m_mode == m)
        {
            SetThemeColor(THEME_COLOR_MENU_SELECTED_FG, THEME_COLOR_MENU_SELECTED_BG);
        }
        else
        {
            SetThemeColor(THEME_COLOR_MENU_FG, THEME_COLOR_MENU_BG);
        }

        std::string item = MenuBarItemText(m_pages[m]->Title());
        mvwprintw(m_pWin, row, col, "%s", item.c_str());
        col += MENU_BAR_SLOT_WIDTH;
    }

    SetThemeColor(THEME_COLOR_NORMAL_FG, THEME_COLOR_PRIMARY_BG);
}


bool Pages::OnMouseEvent(MEVENT event)
{
    if(m_data.IsMouseEnabled())
    {

        if((event.y == MAIN_MODE_ROW)&&(event.bstate == BUTTON1_CLICKED))
        {
            return OnModeBarClicked(event.x);
        }
        if(m_pCurrentPage->OnMouseEvent(event))
        {
            return true;
        }

        //m_pCurrentPage->NoticeMsg("Row: %d Col: %d Event: 0x%x", event.y, event.x, event.bstate);
    }

    return false;
}


bool Pages::OnKeyPress(int ch)
{
    bool retval = false;
    //If consumed by the page, do not do further processing
    if(m_pCurrentPage->OnKeyPress(ch))
    {
        m_refreshPage = true;
    }
    else
    {
        switch(ch)
        {
            case 'U':
            if(m_data.IsMouseEnabled())
            {
                m_data.SetMouseDisabled();
            }
            else
            {
                m_data.SetMouseEnabled();
            }
            break;

            case KEY_RESIZE:
            Resize(LINES, COLS);
            m_refreshPage = true;
            break;

            case ctrl('c'):
            case 'Q':
            case 'q':
            m_data.StopThreads();
            break;

            case '?':
            ChangeMode(MODE_HELP);
            m_refreshPage = true;
            break;

            case KEY_LEFT:
            ChangeMode(m_mode-1);
            m_refreshPage = true;
            break;

            case KEY_RIGHT:
            ChangeMode(m_mode+1);
            m_refreshPage = true;
            break;

            case 'L':
            if(m_data.LoadConfig() == STATUS_OK)
            {
                m_pCurrentPage->NoticeMsg("(Re)loaded config from file");
            }
            else
            {
                m_pCurrentPage->ErrorMsg("ERROR: unable to load config from file");
            }
            break;

            case 'S':
            if(m_data.SaveConfig() == STATUS_OK)
            {
                m_pCurrentPage->NoticeMsg("Saved config to file");
            }
            else
            {
                m_pCurrentPage->ErrorMsg("ERROR: unable to save config to file");
            }
            break;

            case 'p':
            case 'P':
            m_data.Pause();
            break;

            default:
            //m_pCurrentPage->NoticeMsg("Unknown command: %d", ch);
            break;
        }
    }

    retval = m_refreshPage;
    return retval;
}

static bool IsEscapeKeyComplete(const int *keySeq, int seqCnt)
{
    if((seqCnt <= 0) || (keySeq[0] != ASCII_KEY_ESC))
    {
        return false;
    }
    if(seqCnt < 2)
    {
        //A lone ESC may just be the first byte of a longer sequence. Keep
        //reading until a full sequence is recognised (or getch() returns ERR
        //in nodelay mode); a genuine lone ESC is still dispatched as-is once
        //input stops.
        return false;
    }
    if(keySeq[1] != ASCII_KEY_LBRACK)
    {
        return true;
    }
    if(seqCnt == 2)
    {
        return false;
    }
    if(seqCnt == 3)
    {
        int key = keySeq[2];
        return (key == 'A') || (key == 'B') ||
            (key == 'H') || (key == 'F') || (key == 48) || (key == 46);
    }

    //Modifier sequences are only complete once the final character arrived.
    return seqCnt >= 6;
}

static int EscapeKeyToSpecial(const int *keySeq, int seqCnt)
{
    int key = keySeq[seqCnt-1];

    if(keySeq[0] != ASCII_KEY_ESC)
    {
        return 0;
    }
    if(keySeq[1] != ASCII_KEY_LBRACK)
    {
        return 0;
    }

    if((seqCnt == 3) ||
        ((seqCnt >= 6) && (keySeq[2] == '1') && (keySeq[3] == ';') &&
         ((keySeq[4] == '5') || (keySeq[4] == '6'))))
    {
        switch(key)
        {
            case 'B':
            return KEY_CTRL_DN;
            case 'A':
            return KEY_CTRL_UP;
            case 'H':
            case 48:
            return KEY_CTRL_HOME;
            case 'F':
            case 46:
            return KEY_CTRL_END;
            default:
            break;
        };
    }

    return 0;
}


void Pages::GuiThread(void)
{
    m_refreshPage = true;

    ChangeMode(MODE_IFACES);

    while(m_data.IsRunning())
    {
        if(ConsumeTerminationSignal() != 0)
        {
            m_data.StopThreads();
            break;
        }

        int seqCnt = 0;
        int keySeq[6]={0};

        int ch;
        while(ERR != (ch = getch()))
        {
            keySeq[seqCnt++] = ch;
            //printf("Seq: %u Key: 0x%04x ", seqCnt, ch);

            if(seqCnt >= 6)
            {
                //Max sequence length reached; consume what we have.
                int specialKey = EscapeKeyToSpecial(keySeq, seqCnt);
                if(specialKey != 0)
                {
                    keySeq[0] = specialKey;
                    seqCnt = 1;
                }
                break;
            }

            //Only stop once a complete sequence has been consumed, so that
            //6-byte modifier sequences (e.g. ESC [ 1 ; 5 A) are reachable.
            if(IsEscapeKeyComplete(keySeq, seqCnt))
            {
                int specialKey = EscapeKeyToSpecial(keySeq, seqCnt);
                if(specialKey != 0)
                {
                    keySeq[0] = specialKey;
                    seqCnt = 1;
                }
                break;
            }
        }

        for(int i = 0; i < seqCnt; i++)
        {
            if(keySeq[i] == KEY_MOUSE)
            {
                MEVENT event;
                if(getmouse(&event) == OK)
                {
                    if(OnMouseEvent(event))
                    {
                        m_refreshPage = true;
                    }
                }
            }
            else
            {
                if(OnKeyPress(keySeq[i]))
                {
                    m_refreshPage = true;
                }
            }
        }

        if(!m_data.IsPaused())
        {
            m_data.Streams.RemoveOld(ENTRY_EXPIRE_MS);
            m_data.UpdateStats();
        }

        if(m_refreshPage)
        {
            m_refreshPage = false;
            wclear(m_pWin);
            setbackground(m_pWin,
             GetConfig().GetThemeColor(THEME_COLOR_NORMAL_FG),
             GetConfig().GetThemeColor(THEME_COLOR_PRIMARY_BG));

            DrawModeBar();
            m_pCurrentPage->DrawHeaders();
        }

        m_pCurrentPage->DrawData();
        DrawStatusBar();

        wrefresh(m_pWin);

        usleep(50000);
    }
    m_session.End();
}


void Pages::ChangeMode(Mode_e newmode)
{
    if((newmode >= MODE_IFACES) && (newmode <= MODE_HELP))
    {
        m_pCurrentPage = m_pages[newmode];
        m_mode = newmode;
    }
}


void Pages::SetThemeColor(ThemeColor fg, ThemeColor bg)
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
            case THEME_COLOR_HIGHLIGHTED_FG:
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

