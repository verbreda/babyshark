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

#ifndef CHART_H
#define CHART_H

#include "common.h"
#include <string>
#include <ncurses.h>
#include "page_base.h"


struct Chart
{
    std::string title;
    uint32_t chartLeftCol;
    uint32_t chartCols;
    uint32_t chartTopRow;
    uint32_t chartRows;

    uint32_t titleRow;

    uint32_t plotLeftCol;
    uint32_t plotBottomRow;
    uint32_t plotCols;
    uint32_t plotRows;
    uint32_t plotCenterCol;
    uint32_t plotCenterRow;

    std::string xTitle;
    uint32_t xTitleRow;
    uint32_t xLabelRow;
    uint32_t xAxisRow;
    uint32_t xIntervalCnt;
    int64_t xMinVal;
    int64_t xMaxVal;
    
    std::string yTitle;
    uint32_t yTitleCol;
    uint32_t yLabelCols;
    uint32_t yLabelLeftCol;
    uint32_t yAxisCol;

    uint32_t yMinVal;
    uint32_t yMaxVal;
    uint32_t yIntervalVal;
    uint32_t  yIntervalCnt;

    double yScaleRowToVal;


    int bgColor;
    int titleColor;
    int axisTitleColor;
    int axisColor;
    int dataColor;

    Chart(
        const std::string &title,
        const std::string &xTitle,
        const std::string &yTitle,
        uint32_t startRow, uint32_t startCol, uint32_t rows, uint32_t cols);

    void Draw(WINDOW *pWin, const double *pSeries, uint32_t seriesCnt);
    void AutoScaleY(const double *pSeries, uint32_t seriesCnt);
};








#endif
