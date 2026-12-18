#ifndef _PROTO_MINIDB_H
#define _PROTO_MINIDB_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif
#if !defined(CLIB_MINIDB_PROTOS_H) && !defined(__GNUC__)
#include <clib/minidb_protos.h>
#endif

#ifndef __NOLIBBASE__
extern struct Library *MiniDBBase;
#endif

#ifdef __GNUC__
#include <inline/minidb.h>
#elif defined(__VBCC__)
#if defined(__MORPHOS__) || !defined(__PPC__)
#include <inline/minidb_protos.h>
#endif
#else
#include <pragma/minidb_lib.h>
#endif

#endif	/*  _PROTO_MINIDB_H  */
