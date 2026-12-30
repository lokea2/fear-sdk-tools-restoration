// The library of the game that writes databases. (File and function names are ours.)
#ifndef __DATABASELIBRARY_H__
#define __DATABASELIBRARY_H__

class CProjectDirInfo;
class IDatabaseCreatorMgr;
class IDatabaseCreatorUnpackedMgr;

IDatabaseCreatorMgr*			GetDatabaseCreatorMgr(const CProjectDirInfo& ProjectDir);
IDatabaseCreatorUnpackedMgr*	GetDatabaseCreatorUnpackedMgr(const CProjectDirInfo& ProjectDir);

#endif
