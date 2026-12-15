// Linux port: fixes for the current Counter-Strike: Source dedicated server.
//
// - Folders with upper-case letters: the engine filesystem looks folders up in lower case (only the final file name
//   is matched case-insensitively), so addons/eventscripts/corelib/interfaces/AuthorizationService/... cannot be read
//   through it (keygroups, exec). A lower-case symbolic link is created next to each such folder.
// - es_spawnplayer: CBaseEntity spawning no longer respawns a dead player. server_srv.so does not export its
//   functions, but it keeps its symbol table: UTIL_PlayerByUserId and CCSPlayer::RoundRespawn are read from it,
//   as SourceMod does for its "@symbol" gamedata entries.
#ifndef WIN32
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1	// dladdr, dlinfo
#endif
#include <ctype.h>
#include <dlfcn.h>
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <link.h>
#include <limits.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include <vector>
#include "tier0/dbg.h"
#include "es_linux.h"

// ---------------------------------------------------------------------------------------------------------------------
// Lower-case links for folders with upper-case letters

namespace
{
std::vector<std::string> *g_pUpperDirs = NULL;

int CollectUpperDir( const char *szPath, const struct stat *pStat, int nType, struct FTW *pFtw )
{
	if ( nType != FTW_D )
		return 0;
	const char *szName = szPath + pFtw->base;
	for ( const char *p = szName; *p; ++p )
	{
		if ( isupper( (unsigned char)*p ) )
		{
			g_pUpperDirs->push_back( szPath );
			break;
		}
	}
	return 0;
}
}

int ES_LinkUpperCaseFolders( const char *szGameDir )
{
	static const char *s_Roots[] = { "addons/eventscripts", "cfg" };
	std::vector<std::string> dirs;
	g_pUpperDirs = &dirs;
	for ( size_t i = 0; i < sizeof( s_Roots ) / sizeof( s_Roots[0] ); ++i )
	{
		std::string root = std::string( szGameDir ) + "/" + s_Roots[i];
		// FTW_PHYS: links are not followed, so the links made here (and any loop) are never walked.
		nftw( root.c_str(), CollectUpperDir, 16, FTW_PHYS );
	}
	g_pUpperDirs = NULL;

	int nCreated = 0;
	for ( size_t i = 0; i < dirs.size(); ++i )
	{
		const std::string &path = dirs[i];
		size_t nSlash = path.rfind( '/' );
		std::string name = path.substr( nSlash + 1 );
		std::string lower = name;
		for ( size_t c = 0; c < lower.size(); ++c )
			lower[c] = tolower( (unsigned char)lower[c] );
		std::string link = path.substr( 0, nSlash + 1 ) + lower;

		struct stat st;
		if ( lstat( link.c_str(), &st ) == 0 )
			continue;	// a file, folder or link of that name already exists: leave it
		// Relative target: the link stays valid if the game folder is moved or mounted elsewhere.
		if ( symlink( name.c_str(), link.c_str() ) == 0 )
			++nCreated;
		else
			Warning( "[EventScripts] Could not link %s to %s: %s\n", link.c_str(), name.c_str(), strerror( errno ) );
	}
	return nCreated;
}

// ---------------------------------------------------------------------------------------------------------------------
// Functions of server_srv.so found in its symbol table

namespace
{
typedef void *( *PlayerByUserIdFn )( int nUserid );
typedef void ( *RoundRespawnFn )( void *pThis );	// CCSPlayer::RoundRespawn(), non-virtual: "this" is the first argument

PlayerByUserIdFn g_pPlayerByUserId = NULL;
RoundRespawnFn g_pRoundRespawn = NULL;

// Looks the names up in the .symtab of the ELF file mapped at pFile. Returns the number of names found.
int FindSymbols( const unsigned char *pFile, size_t nSize, const char **szNames, Elf64_Addr *pValues, int nNames )
{
	if ( nSize < sizeof( Elf64_Ehdr ) )
		return 0;
	const Elf64_Ehdr *pEhdr = (const Elf64_Ehdr *)pFile;
	if ( memcmp( pEhdr->e_ident, ELFMAG, SELFMAG ) != 0 || pEhdr->e_ident[EI_CLASS] != ELFCLASS64 )
		return 0;
	if ( pEhdr->e_shoff == 0 || pEhdr->e_shentsize != sizeof( Elf64_Shdr )
	     || pEhdr->e_shoff + (size_t)pEhdr->e_shnum * sizeof( Elf64_Shdr ) > nSize )
		return 0;
	const Elf64_Shdr *pShdrs = (const Elf64_Shdr *)( pFile + pEhdr->e_shoff );

	int nFound = 0;
	for ( int s = 0; s < pEhdr->e_shnum; ++s )
	{
		const Elf64_Shdr &symtab = pShdrs[s];
		if ( symtab.sh_type != SHT_SYMTAB || symtab.sh_link >= pEhdr->e_shnum )
			continue;
		const Elf64_Shdr &strtab = pShdrs[symtab.sh_link];
		if ( symtab.sh_offset + symtab.sh_size > nSize || strtab.sh_offset + strtab.sh_size > nSize )
			continue;
		const Elf64_Sym *pSyms = (const Elf64_Sym *)( pFile + symtab.sh_offset );
		const char *pStr = (const char *)( pFile + strtab.sh_offset );
		size_t nSyms = symtab.sh_size / sizeof( Elf64_Sym );
		for ( size_t i = 0; i < nSyms; ++i )
		{
			const Elf64_Sym &sym = pSyms[i];
			if ( ELF64_ST_TYPE( sym.st_info ) != STT_FUNC || sym.st_value == 0 || sym.st_name >= strtab.sh_size )
				continue;
			const char *szName = pStr + sym.st_name;
			for ( int n = 0; n < nNames; ++n )
			{
				if ( !pValues[n] && strcmp( szName, szNames[n] ) == 0 )
				{
					pValues[n] = sym.st_value;
					++nFound;
				}
			}
		}
	}
	return nFound;
}
}

bool ES_FindServerFunctions( void *pAddressInServer )
{
	g_pPlayerByUserId = NULL;
	g_pRoundRespawn = NULL;

	Dl_info info;
	if ( !pAddressInServer || !dladdr( pAddressInServer, &info ) || !info.dli_fname )
		return false;

	// The load bias of the library (l_addr), to which the symbol values are relative.
	void *hServer = dlopen( info.dli_fname, RTLD_NOW | RTLD_NOLOAD );
	if ( !hServer )
		return false;
	struct link_map *pMap = NULL;
	bool bHaveMap = dlinfo( hServer, RTLD_DI_LINKMAP, &pMap ) == 0 && pMap;
	ElfW(Addr) nBias = bHaveMap ? pMap->l_addr : 0;
	dlclose( hServer );
	if ( !bHaveMap )
		return false;

	int fd = open( info.dli_fname, O_RDONLY | O_CLOEXEC );
	if ( fd < 0 )
		return false;
	struct stat st;
	void *pFile = MAP_FAILED;
	if ( fstat( fd, &st ) == 0 && st.st_size > 0 )
		pFile = mmap( NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0 );
	close( fd );
	if ( pFile == MAP_FAILED )
		return false;

	const char *szNames[] = { "_Z19UTIL_PlayerByUserIdi", "_ZN9CCSPlayer12RoundRespawnEv" };
	Elf64_Addr values[2] = { 0, 0 };
	int nFound = FindSymbols( (const unsigned char *)pFile, st.st_size, szNames, values, 2 );
	munmap( pFile, st.st_size );
	if ( nFound != 2 )
		return false;

	g_pPlayerByUserId = (PlayerByUserIdFn)( nBias + values[0] );
	g_pRoundRespawn = (RoundRespawnFn)( nBias + values[1] );
	return true;
}

bool ES_HaveRoundRespawn()
{
	return g_pPlayerByUserId && g_pRoundRespawn;
}

bool ES_RoundRespawn( int nUserid )
{
	if ( !ES_HaveRoundRespawn() )
		return false;
	void *pPlayer = g_pPlayerByUserId( nUserid );
	if ( !pPlayer )
		return false;
	g_pRoundRespawn( pPlayer );
	return true;
}
#endif
