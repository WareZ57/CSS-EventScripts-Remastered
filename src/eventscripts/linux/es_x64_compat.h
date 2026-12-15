// Force-included first in every C++ file of the Linux x86_64 build (see build/Makefile).
#ifndef ES_X64_COMPAT_H
#define ES_X64_COMPAT_H
#ifdef __cplusplus
// Python.h must come before the system headers (it sets _POSIX_C_SOURCE/_XOPEN_SOURCE).
#include <Python.h>
// The standard C++ headers are parsed before the SDK and EventScripts define their min/max macros.
#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <iostream>
#include <list>
#include <locale>
#include <map>
#include <memory>
#include <sstream>
#include <stack>
#include <string>
#include <vector>
#include <stdint.h>
#include <inttypes.h>
// EventScripts writes some ConVar and KeyValues internals directly, as the 2007 SDK it was written against allowed.
// Access specifiers do not change the class layout (Itanium C++ ABI), so this only reopens the access.
#define private public
#define protected public
#include "tier1/convar.h"
#include "tier1/KeyValues.h"
#undef private
#undef protected

// The engine tokenizer (CUtlBuffer::ParseToken in tier1) compares a signed char with ' ', so every byte above 0x7F
// ends a word and UTF-8 text is split inside its characters. ES_Tokenize is the same algorithm on unsigned bytes.
bool ES_Tokenize( CCommand &command, const char *pCommand );

// Every ConCommand created by EventScripts re-tokenizes the raw command text before running, so console, script and
// rcon commands reach EventScripts with whole UTF-8 words. Engine commands found by name keep their own Dispatch.
class ESConCommand : public ConCommand
{
public:
	// Explicit constructors: with an inheriting constructor (using ConCommand::ConCommand) GCC 10 built these
	// objects with the ConCommand vtable, so Dispatch was never overridden.
	ESConCommand( const char *pName, FnCommandCallbackVoid_t callback, const char *pHelpString = 0, int flags = 0,
		FnCommandCompletionCallback completionFunc = 0 )
		: ConCommand( pName, callback, pHelpString, flags, completionFunc ) {}
	ESConCommand( const char *pName, FnCommandCallback_t callback, const char *pHelpString = 0, int flags = 0,
		FnCommandCompletionCallback completionFunc = 0 )
		: ConCommand( pName, callback, pHelpString, flags, completionFunc ) {}
	ESConCommand( const char *pName, ICommandCallback *pCallback, const char *pHelpString = 0, int flags = 0,
		ICommandCompletionCallback *pCommandCompletionCallback = 0 )
		: ConCommand( pName, pCallback, pHelpString, flags, pCommandCompletionCallback ) {}
	virtual void Dispatch( const CCommand &command );
};
#define ConCommand ESConCommand
#endif
#endif
