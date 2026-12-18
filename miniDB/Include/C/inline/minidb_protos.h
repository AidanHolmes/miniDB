#ifndef _VBCCINLINE_MINIDB_H
#define _VBCCINLINE_MINIDB_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

int __MDBOpenDB(__reg("a6") struct Library *, __reg("a0") char* dbname)="\tjsr\t-30(a6)";
#define MDBOpenDB(dbname) __MDBOpenDB(MiniDBBase, (dbname))

int __MDBCloseDB(__reg("a6") struct Library *, __reg("a0") char* dbname)="\tjsr\t-36(a6)";
#define MDBCloseDB(dbname) __MDBCloseDB(MiniDBBase, (dbname))

BOOL __MDBSetCallback(__reg("a6") struct Library *, __reg("a0") mdbfnCallback * fn, __reg("a1") void* ctx)="\tjsr\t-42(a6)";
#define MDBSetCallback(fn, ctx) __MDBSetCallback(MiniDBBase, (fn), (ctx))

LONG __MDBGetRecordSize(__reg("a6") struct Library *, __reg("a0") char* dbname)="\tjsr\t-48(a6)";
#define MDBGetRecordSize(dbname) __MDBGetRecordSize(MiniDBBase, (dbname))

int __MDBCreate(__reg("a6") struct Library *, __reg("a0") char* dbname, __reg("a1") char * data)="\tjsr\t-54(a6)";
#define MDBCreate(dbname, data) __MDBCreate(MiniDBBase, (dbname), (data))

int __MDBAdd(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("a1") char * data)="\tjsr\t-60(a6)";
#define MDBAdd(dbname, data) __MDBAdd(MiniDBBase, (dbname), (data))

int __MDBUpdate(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") LONG idx, __reg("a1") char * key, __reg("a2") char * blank, __reg("a3") char * data)="\tjsr\t-66(a6)";
#define MDBUpdate(dbname, idx, key, blank, data) __MDBUpdate(MiniDBBase, (dbname), (idx), (key), (blank), (data))

int __MDBDelete(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") LONG idx, __reg("a1") char * key)="\tjsr\t-72(a6)";
#define MDBDelete(dbname, idx, key) __MDBDelete(MiniDBBase, (dbname), (idx), (key))

int __MDBFind(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") LONG idx, __reg("a1") char * key)="\tjsr\t-78(a6)";
#define MDBFind(dbname, idx, key) __MDBFind(MiniDBBase, (dbname), (idx), (key))

int __MDBSearch(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") LONG idx, __reg("a1") char * key, __reg("d1") LONG rows)="\tjsr\t-84(a6)";
#define MDBSearch(dbname, idx, key, rows) __MDBSearch(MiniDBBase, (dbname), (idx), (key), (rows))

int __MDBGetRecord(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") ULONG id)="\tjsr\t-90(a6)";
#define MDBGetRecord(dbname, id) __MDBGetRecord(MiniDBBase, (dbname), (id))

int __MDBNext(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") LONG idx, __reg("a1") char * key, __reg("d1") ULONG recordID, __reg("d2") LONG rows)="\tjsr\t-96(a6)";
#define MDBNext(dbname, idx, key, recordID, rows) __MDBNext(MiniDBBase, (dbname), (idx), (key), (recordID), (rows))

int __MDBPrev(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("d0") LONG idx, __reg("a1") char * key, __reg("d1") ULONG recordID, __reg("d2") LONG rows)="\tjsr\t-102(a6)";
#define MDBPrev(dbname, idx, key, recordID, rows) __MDBPrev(MiniDBBase, (dbname), (idx), (key), (recordID), (rows))

ULONG __MDBCurrAutoInc(__reg("a6") struct Library *, __reg("a0") char * dbname)="\tjsr\t-108(a6)";
#define MDBCurrAutoInc(dbname) __MDBCurrAutoInc(MiniDBBase, (dbname))

int __MDBCreateDB(__reg("a6") struct Library *, __reg("a0") char * dbname, __reg("a1") char * spec)="\tjsr\t-114(a6)";
#define MDBCreateDB(dbname, spec) __MDBCreateDB(MiniDBBase, (dbname), (spec))

ULONG __MDBGetMemUse(__reg("a6") struct Library *, __reg("a0") char * dbname)="\tjsr\t-120(a6)";
#define MDBGetMemUse(dbname) __MDBGetMemUse(MiniDBBase, (dbname))

#endif /*  _VBCCINLINE_MINIDB_H  */
