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

#ifndef PAGES_H
#define PAGES_H

#include "common.h"

//#include "draw_common.h"
#include <ncurses.h>
#include "data.h"

class PageBase;

enum Mode_e
{
    MODE_IFACES = 0,
    MODE_L2,
    MODE_L3,
    MODE_RAW,
    MODE_LIST,
    MODE_STATS,
    MODE_PROTOS,
    MODE_GEN,
    MODE_PKTS,
    MODE_LOG,
    MODE_OPTIONS,
    MODE_HELP,
    MODE_COUNT
};

inline Mode_e operator+(Mode_e eDOW, int add)
{
   const int i = static_cast<int>(eDOW);
   if(i < MODE_COUNT)
   {
        eDOW = static_cast<Mode_e>(i+add);
   }
   return eDOW;
}

inline Mode_e operator-(Mode_e eDOW, int sub)
{
   const int i = static_cast<int>(eDOW);
   if(i > 0)
   {
        eDOW = static_cast<Mode_e>(i-sub);
   }
   return eDOW;
}

inline Mode_e& operator++(Mode_e& eDOW)
{
   const int i = static_cast<int>(eDOW);
   if(i < MODE_COUNT)
   {
        eDOW = static_cast<Mode_e>(i+1);
   }
   return eDOW;
}


// RAII wrapper around the ncurses screen: restores the terminal even when
// the GUI exits through stack unwinding.
class NcursesSession
{
    bool m_active;
public:
    NcursesSession() : m_active(false) {}
    ~NcursesSession() { End(); }

    WINDOW *Begin();
    void End();
};

// Safe to call repeatedly from normal code paths. Signal handlers only post a
// byte to a self-pipe; the GUI thread calls this after consuming that byte.
void RestoreTerminal();

// Installs async-signal-safe SIGTERM/SIGHUP/SIGINT handlers that post to a
// self-pipe. Returns false when the pipe or handlers cannot be installed.
bool InstallTerminationSignalHandlers();

// Non-blocking check used by the GUI loop to consume a posted termination
// signal. Returns 0 when no signal is pending.
int ConsumeTerminationSignal();

// Last termination signal seen (0 when none), for the process exit status.
int TerminationSignal();

// Restores the signal dispositions saved by InstallTerminationSignalHandlers().
// Safe to call after the GUI thread has finished.
void ShutdownTerminationSignalHandlers();


class Pages
{
    NcursesSession m_session;
    WINDOW *m_pWin;
    uint32_t m_pageRows;
    uint32_t m_pageCols;
    Data & m_data;
    Mode_e m_mode;
    PageBase * m_pages[MODE_COUNT];
    PageBase *m_pCurrentPage;

    bool m_refreshPage;
public:
    explicit Pages(Data &data);
    ~Pages();


    uint32_t GetInputRow() { return m_pageRows-2; }
    uint32_t GetStatusRow() { return m_pageRows-1; }

    void ShowSplash(void);
    void DrawModeBar(void);
    void DrawStatusBar(void);
    void ChangeMode(Mode_e newmode);
    bool OnModeBarClicked(int c);
    void GuiThread(void);

    bool OnMouseEvent(MEVENT event);
    bool OnKeyPress(int key);

    void Resize(uint32_t rows, uint32_t cols);

    void SetThemeColor(ThemeColor fg, ThemeColor bg);

    Data & GetData() { return m_data; }
    ConfigData & GetConfig() { return m_data.Config; }

};

#endif