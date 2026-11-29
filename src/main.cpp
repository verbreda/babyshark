/*
  Copyright 2023 David A. Verbree (david@verbree.org)
  
  Permission is hereby granted, free of charge, to any person obtaining a copy 
  of this software and associated documentation files (the "Software"), to deal 
  in the Software without restriction, including without limitation the rights 
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell 
  copies of the Software, and to permit persons to whom the Software is 
  furnished to do so, subject to the following conditions:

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

#include <iostream>
#include <string>
#include <thread>
#include <csignal>
#include <cstdlib>
#include <exception>
#include "port.h"
#include <unistd.h>
#include "common.h"
#include "streamlist.h"
#include "arpdata.h"
#include "pkt_parser.h"
#include "port_list.h"
#include "data.h"
#include "pages.h"
#include "draw_common.h"


#ifndef VERSION
#define VERSION "unknown"
#endif


static void printUsage(const char *pProgName)
{
    std::cout << "Usage: " << pProgName << " [options] [config-file]\n"
              << "Options:\n"
              << "  -h, --help        show this help and exit\n"
              << "  -v, --version     show the version and exit\n"
              << "      --no-color    disable terminal colors\n"
              << "  config-file       optional XML configuration file to load\n";
}


static std::terminate_handler g_previousTerminateHandler = nullptr;


static void OnTerminate()
{
    RestoreTerminal();

    if(g_previousTerminateHandler != nullptr)
    {
        g_previousTerminateHandler();
    }
    std::abort();
}


static void OnTerminateSignal(int sig)
{
    RestoreTerminal();

    std::signal(sig, SIG_DFL);
    std::raise(sig);

    // Do not return to the GUI if the signal was blocked somehow.
    _exit(128 + sig);
}


int main(int argc, char *argv[])
{
    std::string configPath;
    bool endOfOptions = false;

    for(int i=1; i<argc; i++)
    {
        std::string arg = argv[i];
        if (!endOfOptions && (arg == "--"))
        {
            endOfOptions = true;
        }
        else if (!endOfOptions && ((arg == "-h") || (arg == "--help")))
        {
            printUsage(argv[0]);
            return 0;
        }
        else if (!endOfOptions && ((arg == "-v") || (arg == "--version")))
        {
            std::cout << VERSION << std::endl;
            return 0;
        }
        else if (!endOfOptions &&
                 ((arg == "--no-color") || (arg == "--no-colors")))
        {
            SetColorsEnabled(false);
        }
        else if (!endOfOptions && !arg.empty() && (arg[0] == '-'))
        {
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
        else if (!configPath.empty())
        {
            std::cerr << "Unexpected argument: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
        else
        {
            configPath = arg;
        }
    }

    // Install after argument parsing so help/version are unaffected, and
    // before ncurses takes over the terminal.
    g_previousTerminateHandler = std::set_terminate(OnTerminate);
    std::signal(SIGTERM, OnTerminateSignal);
    std::signal(SIGHUP, OnTerminateSignal);
    std::signal(SIGINT, OnTerminateSignal);

    Data g_data(configPath);
    Pages pages(g_data);

    std::thread guiThread(&Pages::GuiThread, &pages);

    guiThread.join();

    return 0;
}
