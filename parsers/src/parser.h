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

#ifndef PARSER_H
#define PARSER_H

#include "common.h"

// Bounds check for protocol parsers: verifies that the buffer is present and
// that [offset, offset + n) lies entirely inside it, without underflowing.
#define NEED(pBuffer, bufLen, offset, n) \
    (((pBuffer) != NULL) && \
     ((uint64_t)(offset) <= (uint64_t)(bufLen)) && \
     ((uint64_t)(n) <= (uint64_t)(bufLen) - (uint64_t)(offset)))

struct Parser
{
    virtual void Clear(void) = 0;
    
    // Default implementations reject everything. Parameter names are omitted
    // so derived classes are not forced to mirror this interface's names.
    virtual Status_t Parse(const uint8_t * const,
        uint32_t, const uint8_t **, uint32_t *)
    {
        return STATUS_ERROR;
    }

    virtual Status_t Parse(const uint8_t * const,
        uint32_t)
    {
        return STATUS_ERROR;
    }

    
    virtual uint32_t Build(uint8_t *, uint32_t,
        uint8_t *, uint32_t)
    {
        return 0;
    }

    virtual std::string ToString(void) = 0;
};

#endif
