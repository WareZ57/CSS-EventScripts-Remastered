#ifndef ES_DEBUG_H
#define ES_DEBUG_H

typedef char tchar;
// printf-style checking of the formats (a pointer or a 64-bit value printed with %d, a ConVar* with %s...)
#ifdef __GNUC__
#define ES_PRINTF(fmt, first) __attribute__((format(printf, fmt, first)))
#else
#define ES_PRINTF(fmt, first)
#endif
void ErrMsg(int nLevel,  const tchar *pszFormat, ...) ES_PRINTF(2, 3);
void DxMsg(int nLevel, const char* szFunction, int nLine, const tchar *pszFormat, ...) ES_PRINTF(4, 5);
void DebugMessageOut(const char *pszMsg);
void DxMsgExternal(int nLevel, const tchar *pszFormat, ...) ES_PRINTF(2, 3);
void ErrVar(const tchar *pszFormat, ...) ES_PRINTF(1, 2);

#define MSGLOC __FUNCTION__, __LINE__
#endif // ES_DEBUG_H

