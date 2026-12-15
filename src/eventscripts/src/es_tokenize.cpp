// Linux x86_64 port: a tokenizer for EventScripts commands that keeps UTF-8 words whole.
//
// It follows CCommand::Tokenize and CUtlBuffer::ParseToken from tier1 step by step (white space and // comments,
// quoted strings, the break characters {}()':, and the ArgS offset rules), with one change: bytes are compared as
// unsigned, so a byte above 0x7F is part of a word instead of a separator. On ASCII input the result is the same.
// ConCommand is renamed ESConCommand for the rest of EventScripts (es_x64_compat.h); here it means the SDK class.
#undef ConCommand
#include <ctype.h>
#include <string.h>
#include "tier1/characterset.h"
#include "tier0/dbg.h"

namespace
{
// The parts of a read-only text CUtlBuffer that ParseToken uses: reading past the end sets the error flag for good,
// and a read that fails returns 0.
struct Reader
{
	const char *m_pBuf;
	int m_nLen;
	int m_nGet;
	bool m_bOverflow;

	bool IsValid() const { return !m_bOverflow; }
	bool CheckGet( int nSize )
	{
		if ( m_bOverflow )
			return false;
		if ( m_nGet + nSize > m_nLen )
		{
			m_bOverflow = true;
			return false;
		}
		return true;
	}
	unsigned char GetChar()
	{
		if ( !CheckGet( 1 ) )
			return 0;
		return (unsigned char)m_pBuf[m_nGet++];
	}
	void EatWhiteSpace()
	{
		if ( !IsValid() )
			return;
		while ( CheckGet( 1 ) && isspace( (unsigned char)m_pBuf[m_nGet] ) )
			++m_nGet;
	}
	bool EatCPPComment()
	{
		if ( !IsValid() )
			return false;
		// A peek does not set the error flag.
		if ( m_nGet + 2 > m_nLen || m_pBuf[m_nGet] != '/' || m_pBuf[m_nGet + 1] != '/' )
			return false;
		m_nGet += 2;
		for ( unsigned char c = GetChar(); IsValid(); c = GetChar() )
		{
			if ( c == '\n' )
				break;
		}
		return true;
	}
};

bool InSet( const characterset_t &set, unsigned char c )
{
	return set.set[c] != 0;
}

int ParseToken( Reader &buf, const characterset_t &breaks, char *pTokenBuf, int nMaxLen )
{
	pTokenBuf[0] = 0;
	while ( true )
	{
		if ( !buf.IsValid() )
			return -1;
		buf.EatWhiteSpace();
		if ( !buf.EatCPPComment() )
			break;
	}

	unsigned char c = buf.GetChar();
	if ( c == 0 )
		return -1;

	if ( c == '\"' )
	{
		int nLen = 0;
		while ( buf.IsValid() )
		{
			c = buf.GetChar();
			if ( c == '\"' || !c )
			{
				pTokenBuf[nLen] = 0;
				return nLen;
			}
			pTokenBuf[nLen] = (char)c;
			if ( ++nLen == nMaxLen )
			{
				pTokenBuf[nLen - 1] = 0;
				return nMaxLen;
			}
		}
		pTokenBuf[nLen] = 0;
		return nLen;
	}

	if ( InSet( breaks, c ) )
	{
		pTokenBuf[0] = (char)c;
		pTokenBuf[1] = 0;
		return 1;
	}

	int nLen = 0;
	while ( true )
	{
		pTokenBuf[nLen] = (char)c;
		if ( ++nLen == nMaxLen )
		{
			pTokenBuf[nLen - 1] = 0;
			return nMaxLen;
		}
		c = buf.GetChar();
		if ( !buf.IsValid() )
			break;
		if ( InSet( breaks, c ) || c == '\"' || c <= ' ' )
		{
			--buf.m_nGet;
			break;
		}
	}
	pTokenBuf[nLen] = 0;
	return nLen;
}

const characterset_t &BreakSet()
{
	static characterset_t s_BreakSet;
	static bool s_bBuilt = false;
	if ( !s_bBuilt )
	{
		CharacterSetBuild( &s_BreakSet, "{}()':" );
		s_bBuilt = true;
	}
	return s_BreakSet;
}
}

bool ES_Tokenize( CCommand &command, const char *pCommand )
{
	command.Reset();
	if ( !pCommand )
		return false;

	int nLen = strlen( pCommand );
	if ( nLen >= CCommand::COMMAND_MAX_LENGTH - 1 )
	{
		Warning( "CCommand::Tokenize: Encountered command which overflows the tokenizer buffer.. Skipping!\n" );
		return false;
	}
	memcpy( command.m_pArgSBuffer, pCommand, nLen + 1 );

	Reader buf = { command.m_pArgSBuffer, nLen, 0, false };
	const characterset_t &breaks = BreakSet();
	int nArgvBufferSize = 0;
	while ( buf.IsValid() && command.m_nArgc < CCommand::COMMAND_MAX_ARGC )
	{
		if ( nArgvBufferSize >= CCommand::COMMAND_MAX_LENGTH )
		{
			command.Reset();
			return false;
		}

		char *pArgvBuf = &command.m_pArgvBuffer[nArgvBufferSize];
		int nMaxLen = CCommand::COMMAND_MAX_LENGTH - nArgvBufferSize;
		int nStartGet = buf.m_nGet;
		int nSize = ParseToken( buf, breaks, pArgvBuf, nMaxLen );
		if ( nSize < 0 )
			break;
		if ( nSize >= nMaxLen )
		{
			command.Reset();
			return false;
		}

		if ( command.m_nArgc == 1 )
		{
			// Where ArgS starts: after the first argument, and after its closing quote if it had one.
			command.m_nArgv0Size = buf.m_nGet;
			bool bFoundEndQuote = command.m_pArgSBuffer[command.m_nArgv0Size - 1] == '\"';
			if ( bFoundEndQuote )
				--command.m_nArgv0Size;
			command.m_nArgv0Size -= nSize;
			bool bFoundStartQuote = ( command.m_nArgv0Size > nStartGet ) && ( command.m_pArgSBuffer[command.m_nArgv0Size - 1] == '\"' );
			if ( bFoundStartQuote )
				--command.m_nArgv0Size;
		}

		command.m_ppArgv[command.m_nArgc++] = pArgvBuf;
		if ( command.m_nArgc >= CCommand::COMMAND_MAX_ARGC )
			Warning( "CCommand::Tokenize: Encountered command which overflows the argument buffer.. Clamped!\n" );

		nArgvBufferSize += nSize + 1;
		if ( nArgvBufferSize > CCommand::COMMAND_MAX_LENGTH )
		{
			command.Reset();
			return false;
		}
	}
	return true;
}

// Set by EventScripts commands to the command they run, read later by es.getargv/getargs/getargc.
extern const CCommand *g_pCmdArg;

void ESConCommand::Dispatch( const CCommand &command )
{
	CCommand utf8;
	if ( !ES_Tokenize( utf8, command.GetCommandString() ) || utf8.ArgC() == 0 )
	{
		ConCommand::Dispatch( command );
		return;
	}
	ConCommand::Dispatch( utf8 );
	// Do not leave g_pCmdArg on this stack frame.
	if ( g_pCmdArg == &utf8 )
		g_pCmdArg = &command;
}
