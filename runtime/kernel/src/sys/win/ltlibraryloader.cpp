// *********************************************************************** //
//
// MODULE  : ltlibraryloader.cpp
//
// PURPOSE : Win32 implementation of LTLibraryLoader.
//
// CREATED : 05/21/04
//
// (c) 2004 Monolith Productions, Inc.  All Rights Reserved
//
// *********************************************************************** //

#include "bdefs.h"
#include "syslibraryloader.h"

HLTMODULE LTLibraryLoader::OpenLibrary(const char* pszFileName)
{
#ifdef LITHEDIT
    // lithedit: game module dependencies may use only the module directory and Windows.
    const char* name = strrchr(pszFileName, '\\');
    if (name && (!_stricmp(name, "\\cshell.dll") || !_stricmp(name, "\\object.lto") ||
                 !_stricmp(name, "\\cres.dll") || !_stricmp(name, "\\sres.dll")))
    {
        HMODULE module = LoadLibraryExA(pszFileName, NULL,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module)
            fprintf(stderr, "lithedit: failed loading %s (Win32 error %lu)\n", pszFileName, GetLastError());
        else
        {
            char loaded[MAX_PATH] = {};
            GetModuleFileNameA(module, loaded, MAX_PATH);
            fprintf(stderr, "lithedit: loaded module %s\n", loaded);
        }
        return (HLTMODULE)module;
    }
#endif
    return (HLTMODULE)::LoadLibrary(pszFileName);
}

void LTLibraryLoader::CloseLibrary(const HLTMODULE hModule)
{
	::FreeLibrary((HMODULE)hModule);
}

bool LTLibraryLoader::IsLibraryLoaded(const char* pszFileName)
{
	HMODULE hModule = ::GetModuleHandle(pszFileName);
	return !!hModule;
}

HLTMODULE LTLibraryLoader::GetLibraryHandle(const char* pszFileName)
{
	return ::GetModuleHandle(pszFileName);
}

HLTMODULE LTLibraryLoader::GetMainHandle()
{
	return ::GetModuleHandle(NULL);
}

HLTPROC LTLibraryLoader::GetProcAddress(HLTMODULE hModule, const char* pszProcName)
{
	return ::GetProcAddress((HMODULE)hModule, pszProcName);
}