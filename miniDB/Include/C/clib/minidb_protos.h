/* Automatically generated header! Do not edit! */

#ifndef CLIB_MINIDB_PROTOS_H
#define CLIB_MINIDB_PROTOS_H


/*
**	$VER: minidb_protos.h 1.0 (16.12.2026)
**
**	C prototypes. For use with 32 bit integers only.
**
**	Copyright (C) 2026 Aidan Holmes
**	All Rights Reserved
*/

#ifndef  EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef  MINIDB_LIBTYPES_H
#include <minidb/libtypes.h>
#endif

int MDBOpenDB(char* dbname);
int MDBCloseDB(char* dbname);
BOOL MDBSetCallback(mdbfnCallback * fn, void* ctx);
LONG MDBGetRecordSize(char* dbname);
int MDBCreate(char* dbname, char * data);
int MDBAdd(char * dbname, char * data);
int MDBUpdate(char * dbname, LONG idx, char * key, char * blank, char * data);
int MDBDelete(char * dbname, LONG idx, char * key);
int MDBFind(char * dbname, LONG idx, char * key);
int MDBSearch(char * dbname, LONG idx, char * key, LONG rows);
int MDBGetRecord(char * dbname, ULONG id);
int MDBNext(char * dbname, LONG idx, char * key, ULONG recordID, LONG rows);
int MDBPrev(char * dbname, LONG idx, char * key, ULONG recordID, LONG rows);
ULONG MDBCurrAutoInc(char * dbname);
int MDBCreateDB(char * dbname, char * spec);
ULONG MDBGetMemUse(char * dbname);

#endif	/*  CLIB_MINIDB_PROTOS_H  */
