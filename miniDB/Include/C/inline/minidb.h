#ifndef _INLINE_MINIDB_H
#define _INLINE_MINIDB_H

#ifndef CLIB_MINIDB_PROTOS_H
#define CLIB_MINIDB_PROTOS_H
#endif

#ifndef __INLINE_MACROS_H
#include <inline/macros.h>
#endif

#ifndef  EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef  MINIDB_LIBTYPES_H
#include <minidb/libtypes.h>
#endif

#ifndef MINIDB_BASE_NAME
#define MINIDB_BASE_NAME MiniDBBase
#endif

#define MDBOpenDB(dbname) \
	LP1(0x1e, int, MDBOpenDB, char*, dbname, a0, \
	, MINIDB_BASE_NAME)

#define MDBCloseDB(dbname) \
	LP1(0x24, int, MDBCloseDB, char*, dbname, a0, \
	, MINIDB_BASE_NAME)

#define MDBSetCallback(fn, ctx) \
	LP2(0x2a, BOOL, MDBSetCallback, mdbfnCallback *, fn, a0, void*, ctx, a1, \
	, MINIDB_BASE_NAME)

#define MDBGetRecordSize(dbname) \
	LP1(0x30, LONG, MDBGetRecordSize, char*, dbname, a0, \
	, MINIDB_BASE_NAME)

#define MDBCreate(dbname, data) \
	LP2(0x36, int, MDBCreate, char*, dbname, a0, char *, data, a1, \
	, MINIDB_BASE_NAME)

#define MDBAdd(dbname, data) \
	LP2(0x3c, int, MDBAdd, char *, dbname, a0, char *, data, a1, \
	, MINIDB_BASE_NAME)

#define MDBUpdate(dbname, idx, key, blank, data) \
	LP5(0x42, int, MDBUpdate, char *, dbname, a0, LONG, idx, d0, char *, key, a1, char *, blank, a2, char *, data, a3, \
	, MINIDB_BASE_NAME)

#define MDBDelete(dbname, idx, key) \
	LP3(0x48, int, MDBDelete, char *, dbname, a0, LONG, idx, d0, char *, key, a1, \
	, MINIDB_BASE_NAME)

#define MDBFind(dbname, idx, key) \
	LP3(0x4e, int, MDBFind, char *, dbname, a0, LONG, idx, d0, char *, key, a1, \
	, MINIDB_BASE_NAME)

#define MDBSearch(dbname, idx, key, rows) \
	LP4(0x54, int, MDBSearch, char *, dbname, a0, LONG, idx, d0, char *, key, a1, LONG, rows, d1, \
	, MINIDB_BASE_NAME)

#define MDBGetRecord(dbname, id) \
	LP2(0x5a, int, MDBGetRecord, char *, dbname, a0, ULONG, id, d0, \
	, MINIDB_BASE_NAME)

#define MDBNext(dbname, idx, key, recordID, rows) \
	LP5(0x60, int, MDBNext, char *, dbname, a0, LONG, idx, d0, char *, key, a1, ULONG, recordID, d1, LONG, rows, d2, \
	, MINIDB_BASE_NAME)

#define MDBPrev(dbname, idx, key, recordID, rows) \
	LP5(0x66, int, MDBPrev, char *, dbname, a0, LONG, idx, d0, char *, key, a1, ULONG, recordID, d1, LONG, rows, d2, \
	, MINIDB_BASE_NAME)

#define MDBCurrAutoInc(dbname) \
	LP1(0x6c, ULONG, MDBCurrAutoInc, char *, dbname, a0, \
	, MINIDB_BASE_NAME)

#define MDBCreateDB(dbname, spec) \
	LP2(0x72, int, MDBCreateDB, char *, dbname, a0, char *, spec, a1, \
	, MINIDB_BASE_NAME)

#define MDBGetMemUse(dbname) \
	LP1(0x78, ULONG, MDBGetMemUse, char *, dbname, a0, \
	, MINIDB_BASE_NAME)

#endif /*  _INLINE_MINIDB_H  */
