#ifndef ES_LINUX_H
#define ES_LINUX_H
#ifndef WIN32
// Creates a lower-case symbolic link next to each folder with upper-case letters under addons/eventscripts and cfg,
// so the engine filesystem can reach it. Returns the number of links created.
int ES_LinkUpperCaseFolders( const char *szGameDir );

// Finds UTIL_PlayerByUserId and CCSPlayer::RoundRespawn in the symbol table of the game library that contains
// pAddressInServer (its CreateInterface). Returns false if they are not there.
bool ES_FindServerFunctions( void *pAddressInServer );
bool ES_HaveRoundRespawn();

// Respawns the player with this userid through the game's CCSPlayer::RoundRespawn. False if it cannot.
bool ES_RoundRespawn( int nUserid );
#endif
#endif
