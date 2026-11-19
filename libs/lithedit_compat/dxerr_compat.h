#pragma once

#include <stdio.h>
#include <winerror.h>

// lithedit: format the HRESULT without the legacy DXErr library.
inline const char* DXGetErrorString9(HRESULT result)
{
    static thread_local char text[11];
    snprintf(text, sizeof(text), "0x%08lX", static_cast<unsigned long>(result));
    return text;
}

inline const char* DXGetErrorString8(HRESULT result) { return DXGetErrorString9(result); }
inline const char* DXGetErrorDescription9(HRESULT result) { return DXGetErrorString9(result); }
