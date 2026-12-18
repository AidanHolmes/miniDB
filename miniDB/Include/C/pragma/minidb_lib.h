#ifndef _INCLUDE_PRAGMA_MINIDB_LIB_H
#define _INCLUDE_PRAGMA_MINIDB_LIB_H

#ifndef CLIB_MINIDB_PROTOS_H
#include <clib/minidb_protos.h>
#endif

#if defined(AZTEC_C) || defined(__MAXON__) || defined(__STORM__)
#pragma amicall(MiniDBBase,0x01e,MDBOpenDB(a0))
#pragma amicall(MiniDBBase,0x024,MDBCloseDB(a0))
#pragma amicall(MiniDBBase,0x02a,MDBSetCallback(a0,a1))
#pragma amicall(MiniDBBase,0x030,MDBGetRecordSize(a0))
#pragma amicall(MiniDBBase,0x036,MDBCreate(a0,a1))
#pragma amicall(MiniDBBase,0x03c,MDBAdd(a0,a1))
#pragma amicall(MiniDBBase,0x042,MDBUpdate(a0,d0,a1,a2,a3))
#pragma amicall(MiniDBBase,0x048,MDBDelete(a0,d0,a1))
#pragma amicall(MiniDBBase,0x04e,MDBFind(a0,d0,a1))
#pragma amicall(MiniDBBase,0x054,MDBSearch(a0,d0,a1,d1))
#pragma amicall(MiniDBBase,0x05a,MDBGetRecord(a0,d0))
#pragma amicall(MiniDBBase,0x060,MDBNext(a0,d0,a1,d1,d2))
#pragma amicall(MiniDBBase,0x066,MDBPrev(a0,d0,a1,d1,d2))
#pragma amicall(MiniDBBase,0x06c,MDBCurrAutoInc(a0))
#pragma amicall(MiniDBBase,0x072,MDBCreateDB(a0,a1))
#pragma amicall(MiniDBBase,0x078,MDBGetMemUse(a0))
#endif
#if defined(_DCC) || defined(__SASC)
#pragma  libcall MiniDBBase MDBOpenDB              01e 801
#pragma  libcall MiniDBBase MDBCloseDB             024 801
#pragma  libcall MiniDBBase MDBSetCallback         02a 9802
#pragma  libcall MiniDBBase MDBGetRecordSize       030 801
#pragma  libcall MiniDBBase MDBCreate              036 9802
#pragma  libcall MiniDBBase MDBAdd                 03c 9802
#pragma  libcall MiniDBBase MDBUpdate              042 ba90805
#pragma  libcall MiniDBBase MDBDelete              048 90803
#pragma  libcall MiniDBBase MDBFind                04e 90803
#pragma  libcall MiniDBBase MDBSearch              054 190804
#pragma  libcall MiniDBBase MDBGetRecord           05a 0802
#pragma  libcall MiniDBBase MDBNext                060 2190805
#pragma  libcall MiniDBBase MDBPrev                066 2190805
#pragma  libcall MiniDBBase MDBCurrAutoInc         06c 801
#pragma  libcall MiniDBBase MDBCreateDB            072 9802
#pragma  libcall MiniDBBase MDBGetMemUse           078 801
#endif

#endif	/*  _INCLUDE_PRAGMA_MINIDB_LIB_H  */
