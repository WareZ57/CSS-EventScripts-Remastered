#ifndef ES_DEFINES_H
#define ES_DEFINES_H

#ifdef _WIN32
#pragma once
#endif 
// This file should only contain global defines that are useful project-wide.

#ifndef MAX_COMMAND_STRING
#define MAX_COMMAND_STRING 2048
#endif
#ifndef MAX_FORMATTED
#define MAX_FORMATTED 1024
#endif

// Addresses that EventScripts writes into console commands (es__ep, es__ip, _mexecl, es_x_foreach*) and reads back.
// They must keep all their bits on 64-bit builds: written with ES_PTR_FMT, read with ES_ARG_TO_PTR.
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#define ES_PTR_FMT "%llu"
#define ES_PTR_TO_ARG(p) ((unsigned long long)(uintptr_t)(p))
#define ES_ARG_TO_PTR(type, s) ((type)(uintptr_t)strtoull((s), NULL, 10))

// Paths are built with formats such as "%s/%s/es_%s_db.txt"; an empty part leaves "//" in the result, which the
// current engine filesystem refuses ("cfg//es_x_db.txt"). Collapse repeated slashes in place before using a path.
inline char *ES_CollapseSlashes(char *szPath)
{
    char *pOut = szPath;
    for (const char *pIn = szPath; *pIn; ++pIn)
    {
        if (*pIn == '/' && pOut > szPath && pOut[-1] == '/')
            continue;
        *pOut++ = *pIn;
    }
    *pOut = '\0';
    return szPath;
}

// The same for a path that must not be changed (a Python string, a const argument): copies it into szBuffer.
inline const char *ES_CleanPath(const char *szPath, char *szBuffer, size_t nSize)
{
    snprintf(szBuffer, nSize, "%s", szPath);
    return ES_CollapseSlashes(szBuffer);
}

#endif


