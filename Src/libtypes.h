/*
 * Product:     Amiga MiniDB library
 * File:        libtypes.h
 * Description: minidb.library supporting header for types used in library
 * Changes:     V1.0 Amiga library for Amiga OS 3
 *
 * Copyright 2026 Aidan Holmes
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef __MINIDB_LIB_TYPES_C
#define __MINIDB_LIB_TYPES_C
#include <exec/types.h>

#define MDB_DATES 	1
#define MDB_RECORD 	2
#define MDB_CREATE 	3
#define MDB_FIELDS 	4

#define MDB_ISSTOP_RET(x)	((x)<=0)
#define MDB_ISOK_RET(x)		((x)>0)
#define MDB_RETURN_ERR		0
#define MDB_RETURN_OK 		1
#define MDB_RETURN_DUP		2
#define MDB_RETURN_NOTFOUND 3


typedef void (mdbfnCallback) (char *dbname, char type, ULONG id, char *data, LONG code, void *ctx);

#endif
