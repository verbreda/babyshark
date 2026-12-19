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

#ifndef PAGE_PKTS_H
#define PAGE_PKTS_H

#include "common.h"
#include "draw_common.h"
#include "page_base.h"
#include "data.h"
#include "pkt_parser.h"

#include <vector>
#include <string>


class PagePkts;
struct PktDef;

typedef Status_t (*InputFunc_t)(PktDef &def);
typedef std::string (*DisplayFunc_t)(const PktDef &def);

struct FieldConfig_s
{
    std::string fieldName;
    InputFunc_t inputFunc;
    DisplayFunc_t displayFunc;
};


class PagePkts : public PageBase
{
    typedef enum PacketView_e
    {
        PacketViewEdit,
        PacketViewHex
    } PacketView_t;

    uint32_t m_hexViewRowStartOffset;
    uint32_t m_pktDataRows;
    PacketView_t m_pktView;
public:
    PagePkts(WINDOW *pWin, uint32_t rows, uint32_t cols, Data &data);
    void DrawHeaders() override;
    void DrawData() override;
    bool OnKeyPress(int ch) override;


    void CtrlUp();
    void CtrlDown();
    void CtrlPageUp();
    void CtrlPageDown();
    void CtrlHome();
    void CtrlEnd();

    const std::vector<FieldConfig_s> & GetFields(const PktDef &def) const
    {
        return m_fields[def.def.GetFrameType()];
    }

    std::vector<FieldConfig_s> m_fields[FRAME_TYPE_COUNT];


};

#endif