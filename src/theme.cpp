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

#include "theme.h"
#include "draw_common.h"


const char * ThemeColorEnumToString(ThemeColor tc)
{
    switch(tc)
    {
        case THEME_COLOR_PRIMARY_BG:
        return "PRIMARY_BG";
        break;
        case THEME_COLOR_MENU_FG:
        return "MENU_FG";
        break;
        case THEME_COLOR_MENU_BG:
        return "MENU_BG";
        break;
        case THEME_COLOR_STATUS_ENABLE_FG:
        return "STATUS_ENABLE_FG";
        break;
        case THEME_COLOR_STATUS_DISABLE_FG:
        return "STATUS_DISABLE_FG";
        break;
        case THEME_COLOR_MENU_SELECTED_FG:
        return "MENU_SELECTED_FG";
        break;
        case THEME_COLOR_MENU_SELECTED_BG:
        return "MENU_SELECTED_BG";
        break;
        case THEME_COLOR_SELECTED_FG:
        return "SELECTED_FG";
        break;
        case THEME_COLOR_SELECTED_BG:
        return "SELECTED_BG";
        break;
        case THEME_COLOR_STATUS_FG:
        return "STATUS_FG";
        break;
        case THEME_COLOR_STATUS_BG:
        return "STATUS_BG";
        break;
        case THEME_COLOR_HEADER_FG:
        return "HEADER_FG";
        break;
        case THEME_COLOR_NORMAL_FG:
        return "NORMAL_FG";
        break;
        case THEME_COLOR_ERROR_FG:
        return "ERROR_FG";
        break;
        case THEME_COLOR_OLD_FG:
        return "OLD_FG";
        break;
        case THEME_COLOR_HIGHLIGHTED_FG:
        return "HIGHLIGHTED_FG";
        break;
        case THEME_COLOR_ACTIVE_FG:
        return "ACTIVE_FG";
        break;
        case THEME_COLOR_INACTIVE_FG:
        return "INACTIVE_FG";
        break;

        default:
        return "UNKNOWN";
    };

    return "UNKNOWN";
}
