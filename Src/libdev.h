 /*
 * Product:     Amiga MiniDB library
 * File:        libdev.h
 * Description: minidb.library entry point header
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

#ifndef __H_LIBDEV_
#define __H_LIBDEV_
#include <exec/types.h>
#include <exec/resident.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <exec/semaphores.h>
#include <exec/devices.h>
#include <devices/serial.h>
#include "compatibility.h"
#include "mdb_lib.h"

#ifndef LIBDEVNAME
#define LIBDEVNAME none.device
#endif

#ifndef LIBDEVMAJOR
#define LIBDEVMAJOR 1
#endif

#ifndef LIBDEVMINOR
#define LIBDEVMINOR 0
#endif

#ifndef LIBDEVDATE
#define LIBDEVDATE "1.1.2024"
#endif

#ifndef LIBDEV_VALIDATE_EXEC
#define LIBDEV_VALIDATE_EXEC 36
#endif

struct LibDevBase;

#include "libtypes.h"

__SAVE_DS__ int __ASM__ OpenDB(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ CloseDB(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ SetCallback(__REG__(a0, mdbfnCallback*) fn, __REG__(a1, void*) ctx, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ LONG __ASM__ GetRecordSize(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Create(__REG__(a0, char*) dbname, __REG__(a1, char*) data, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Add(__REG__(a0, char*) dbname, __REG__(a1, char*) data, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Update(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(a2, char*) blank, __REG__(a3, char*) data, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Delete(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Find(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Search(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(d1, int) rows, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ GetRecord(__REG__(a0, char*) dbname, __REG__(d0, ULONG) id, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Next(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(d1, ULONG) recordID, __REG__(d2, int) rows, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ Prev(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(d1, ULONG) recordID, __REG__(d2, int) rows, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ ULONG __ASM__ CurrAutoInc(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ int __ASM__ CreateDB(__REG__(a0, char*) dbname, __REG__(a1, char*) spec, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ ULONG __ASM__ GetMemUse(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base);

/* Customise base according to requirements */
struct LibDevBase
{
	struct Device device;
	APTR seg_list;
	struct ExecBase *sys_base;
	struct SignalSemaphore sem;
	struct List usrData;
	miniDB *db;
};

#endif