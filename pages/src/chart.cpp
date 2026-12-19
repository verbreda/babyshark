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


#include "chart.h"
#include <tgmath.h>
#include <algorithm>
#include <cmath>
#include "draw_common.h"

#define CHART_CHARS_PER_MARK 2
#define CHART_MIN_ROWS 6
#define CHART_MIN_COLS 12
#define CHART_MAX_X_INTERVALS 256


static uint32_t ClampChartSize(uint32_t value, uint32_t minValue)
{
    return (value < minValue) ? minValue : value;
}

// Convert a data value to a clamped row inside the plot area. Returning a
// signed row keeps values above the Y range from wrapping into a huge loop.
static int32_t ValToChartRow(double val, double yScaleRowToVal,
    uint32_t plotBottomRow, uint32_t plotTopRow)
{
    if(!std::isfinite(val) || (yScaleRowToVal <= 0.0))
    {
        return (int32_t)plotBottomRow;
    }

    int64_t row = (int64_t)plotBottomRow -
        (int64_t)llround(val / yScaleRowToVal);

    if(row < (int64_t)plotTopRow)
    {
        row = (int64_t)plotTopRow;
    }
    if(row > (int64_t)plotBottomRow)
    {
        row = (int64_t)plotBottomRow;
    }

    return (int32_t)row;
}

void DrawMark(WINDOW *pWin, int32_t rprev, int32_t r, int32_t rnext, int32_t c)
{
    if(rprev < r)
    {
        if(r < rnext)
        {
            //down down
            mvwaddch(pWin, r, c++, '\\');
        }
        else if(r > rnext)
        {
            //down up
            mvwaddch(pWin, r, c++, '\\');
            mvwaddch(pWin, r, c++, '/');
        }
        else
        {
            //down straight
            mvwaddch(pWin, r, c++, '\\');
            mvwaddch(pWin, r, c++, ACS_HLINE);
        }
    }
    else if(rprev > r)
    {
        if(r < rnext)
        {
            //up down
            mvwaddch(pWin, r, c++, '/');
            mvwaddch(pWin, r, c++, '\\');
        }
        else if(r > rnext)
        {
            //up up
            mvwaddch(pWin, r, c++, '/');
        }
        else
        {
            //up straight
            mvwaddch(pWin, r, c++, '/');
            mvwaddch(pWin, r, c++, ACS_HLINE);
        }
    }
    else
    {
        if(r < rnext)
        {
            //straight down
            mvwaddch(pWin, r, c++, ACS_HLINE);
            mvwaddch(pWin, r, c++, '\\');
        }
        else if(r > rnext)
        {
            //straight up
            mvwaddch(pWin, r, c++, ACS_HLINE);
            mvwaddch(pWin, r, c++, '/');
        }
        else
        {
            //straight straight
            mvwaddch(pWin, r, c++, ACS_HLINE);
            mvwaddch(pWin, r, c++, ACS_HLINE);
        }
    }

}



Chart::Chart(
    const std::string &_title,
    const std::string &_xTitle,
    const std::string &_yTitle,
    uint32_t _startRow, uint32_t _startCol, uint32_t _rows, uint32_t _cols) :
    title(_title),
    xTitle(_xTitle),
    yTitle(_yTitle),
    bgColor(0),
    titleColor(0),
    axisTitleColor(0),
    axisColor(0),
    dataColor(0)
{
    chartTopRow = _startRow;
    chartRows = ClampChartSize(_rows, CHART_MIN_ROWS);
    chartLeftCol = _startCol;
    chartCols = ClampChartSize(_cols, CHART_MIN_COLS);

    yMinVal = 0;
    yMaxVal = 1000;
    yIntervalVal = 200;
    yIntervalCnt = 1 + (yMaxVal - yMinVal)/yIntervalVal;

    uint32_t plotRowCount = chartRows - 4;
    uint32_t rem = plotRowCount % yIntervalCnt;
    chartRows = ClampChartSize(chartRows - rem, CHART_MIN_ROWS);

    titleRow = chartTopRow;

    xTitleRow = chartTopRow + chartRows - 1;
    xLabelRow = xTitleRow - 1;
    xAxisRow = xLabelRow - 1;
    
    plotBottomRow = xAxisRow - 1;
    plotRows = (plotBottomRow > titleRow) ? plotBottomRow - titleRow : 1;

    yTitleCol = chartLeftCol;
    yLabelCols = 6;
    yLabelLeftCol = yTitleCol + 1;
    yAxisCol = yLabelLeftCol + 1 + yLabelCols;

    plotLeftCol = yAxisCol+1;
    plotCols = (chartLeftCol + chartCols > plotLeftCol) ?
        chartLeftCol + chartCols - 1 - plotLeftCol : 1;
    plotCenterCol = plotLeftCol + plotCols/2;
    plotCenterRow = plotBottomRow - plotRows/2;
    
    double yRange = (double)yIntervalCnt * (double)yIntervalVal;
    yScaleRowToVal = yRange / (double)plotRows;
    if(yScaleRowToVal <= 0.0)
    {
        yScaleRowToVal = 1.0;
    }
    
    xIntervalCnt = plotCols / CHART_CHARS_PER_MARK;
    if(xIntervalCnt == 0)
    {
        xIntervalCnt = 1;
    }
    if(xIntervalCnt > CHART_MAX_X_INTERVALS)
    {
        xIntervalCnt = CHART_MAX_X_INTERVALS;
    }

    xMinVal = 0;
    xMaxVal = 0;
}


void Chart::AutoScaleY(const double *pSeries, uint32_t seriesCnt)
{
    if((pSeries == NULL) || (seriesCnt == 0))
    {
        return;
    }

    double maxVal = 0.0;
    for(uint32_t i = 0; i < seriesCnt; i++)
    {
        if(std::isfinite(pSeries[i]) && (pSeries[i] > maxVal))
        {
            maxVal = pSeries[i];
        }
    }

    // Keep the scale bounded so the integer axis fields cannot overflow.
    if(maxVal > 4.0e9)
    {
        maxVal = 4.0e9;
    }

    // A little headroom keeps the highest sample just below the top line.
    maxVal *= 1.05;

    const uint32_t targetIntervals = 5;
    uint64_t maxRounded = (uint64_t)std::ceil(maxVal);
    if(maxRounded < targetIntervals)
    {
        maxRounded = targetIntervals;
    }

    uint64_t rawStep =
        (maxRounded + targetIntervals - 1) / targetIntervals;
    if(rawStep < 1)
    {
        rawStep = 1;
    }

    // Round the step up to the next 1, 2, 5 or 10 times a power of ten.
    uint64_t magnitude = 1;
    while((magnitude <= 1000000000ull) &&
        ((magnitude * 10) <= rawStep))
    {
        magnitude *= 10;
    }

    uint64_t norm = (rawStep + magnitude - 1) / magnitude;
    uint64_t niceNorm;

    if(norm <= 1)
    {
        niceNorm = 1;
    }
    else if(norm <= 2)
    {
        niceNorm = 2;
    }
    else if(norm <= 5)
    {
        niceNorm = 5;
    }
    else
    {
        niceNorm = 10;
    }

    uint64_t step = niceNorm * magnitude;
    uint64_t intervals = (maxRounded + step - 1) / step;
    if(intervals < 1)
    {
        intervals = 1;
    }

    uint64_t yMax = step * intervals;
    const uint64_t maxU32 = 0xFFFFFFFFull;

    if(step > maxU32)
    {
        step = maxU32;
    }
    if(intervals > maxU32)
    {
        intervals = maxU32;
    }
    if(yMax > maxU32)
    {
        yMax = maxU32;
    }

    yMinVal = 0;
    yIntervalVal = (uint32_t)step;
    yIntervalCnt = (uint32_t)intervals;
    yMaxVal = (uint32_t)yMax;

    yScaleRowToVal = (plotRows > 0) ?
        (double)yMaxVal / (double)plotRows : 1.0;
    if(yScaleRowToVal <= 0.0)
    {
        yScaleRowToVal = 1.0;
    }
}


void Chart::Draw(WINDOW *pWin, const double *pSeries, uint32_t seriesCnt)
{
    AutoScaleY(pSeries, seriesCnt);

    int32_t plotTopRow = (int32_t)plotBottomRow - (int32_t)plotRows;
    if(plotTopRow < 0)
    {
        plotTopRow = 0;
    }
    
    setcolor(pWin, titleColor, bgColor);

    //Draw graph title
    int64_t titleCol = (int64_t)plotCenterCol - (int64_t)(title.size()/2);
    if(titleCol >= 0)
    {
        mvwprintw(pWin, titleRow, (int)titleCol, "%s", title.c_str());
    }

    setcolor(pWin, axisTitleColor, bgColor);

    //Draw X title
    int64_t xTitleCol = (int64_t)plotCenterCol - (int64_t)(xTitle.size()/2);
    if(xTitleCol >= 0)
    {
        mvwprintw(pWin, xTitleRow, (int)xTitleCol, "%s", xTitle.c_str());
    }

    //Draw y title
    int64_t r = (int64_t)plotCenterRow - (int64_t)(yTitle.size()/2);
    if(r < 0)
    {
        r = 0;
    }
    for(uint32_t i = 0; i < yTitle.size(); i++)
    {
        mvwaddch(pWin, (int)r, yTitleCol, yTitle[i]);
        r++;
    }
    
    setcolor(pWin, axisColor, bgColor);

    //Draw y axis
    mvwvline(pWin, titleRow+1, yAxisCol, 0, plotRows);

    //Draw x axis
    mvwhline(pWin, xAxisRow, yAxisCol, 0, chartCols);
    mvwaddch(pWin, xAxisRow, yAxisCol, ACS_PLUS);

    //Draw y labels
    if(yIntervalVal > 0)
    {
        for(int64_t yVal = (int64_t)yMinVal;
            yVal <= (int64_t)yMaxVal; yVal += (int64_t)yIntervalVal)
        {
            int32_t row = ValToChartRow((double)yVal, yScaleRowToVal,
                plotBottomRow, (uint32_t)plotTopRow);
            mvwprintw(pWin, row, yLabelLeftCol, "%*lld", yLabelCols, (long long)yVal);
            mvwaddch(pWin, row, yAxisCol, ACS_PLUS);
        }
    }

    //Draw x labels, spread across the configured relative range.
    //The axis always starts at xMinVal (normally 0) and ends at xMaxVal.

    int32_t c = (int32_t)plotLeftCol;

    int64_t xSpan = (xMaxVal > xMinVal) ? (xMaxVal - xMinVal) : 0;
    uint32_t xDiv = (xIntervalCnt > 1) ? (xIntervalCnt - 1) : 1;

    for(uint32_t i = 0; i < xIntervalCnt; i++)
    {
        if(i % 5 == 0)
        {
            int64_t labelCol = (int64_t)c - 2;
            int64_t xVal = xMinVal +
                (xSpan * (int64_t)i) / (int64_t)xDiv;
            if(labelCol < 0)
            {
                labelCol = 0;
            }
            mvwaddch(pWin, xAxisRow, c, ACS_PLUS);
            mvwprintw(pWin, xLabelRow, (int)labelCol, "%lld", (long long)xVal);
        }
        c += CHART_CHARS_PER_MARK;

        if(c >= (int32_t)plotLeftCol + (int32_t)plotCols)
        {
            break;
        }
    }

    //Draw series data

    setcolor(pWin, dataColor, bgColor);

    c = (int32_t)plotLeftCol;

    uint32_t drawCnt = (pSeries != NULL) ? std::min(xIntervalCnt, seriesCnt) : 0;

    for(uint32_t i = 0; i < drawCnt; i++)
    {
        int32_t row = ValToChartRow(pSeries[i], yScaleRowToVal,
            plotBottomRow, (uint32_t)plotTopRow);
        int32_t rnext = row;
        int32_t rprev = row;

        if(i + 1 < drawCnt)
        {
            rnext = ValToChartRow(pSeries[i+1], yScaleRowToVal,
                plotBottomRow, (uint32_t)plotTopRow);
        }
        if(i > 0)
        {
            rprev = ValToChartRow(pSeries[i-1], yScaleRowToVal,
                plotBottomRow, (uint32_t)plotTopRow);
        }

        // Values outside the Y range are already clamped by ValToChartRow(),
        // so spikes are drawn at the top/bottom row instead of disappearing.
        if(c + CHART_CHARS_PER_MARK <= (int32_t)plotLeftCol + (int32_t)plotCols)
        {
            DrawMark(pWin, rprev, row, rnext, c);

            if(c > (int32_t)plotLeftCol)
            {
                for(int32_t r2 = rprev+1; r2 < row; r2++)
                {
                    if((r2 >= plotTopRow) && (r2 <= (int32_t)plotBottomRow))
                    {
                        mvwaddch(pWin, r2, c-1, ACS_VLINE);
                    }
                }
                for(int32_t r2 = rprev-1; r2 > row; r2--)
                {
                    if((r2 >= plotTopRow) && (r2 <= (int32_t)plotBottomRow))
                    {
                        mvwaddch(pWin, r2, c, ACS_VLINE);
                    }
                }
            }
        }
        c += CHART_CHARS_PER_MARK;
    }
}
