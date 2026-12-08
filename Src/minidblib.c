/*
 * Product:     Amiga MiniDB library
 * File:        minidblib.c
 * Description: minidb exported library functions (as exported in libdev.c)
 * Changes:     V1.0 Amiga OS minidb.library changes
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

#include "minidblib.h"
#include "mdb_lib.h"
#include "libtypes.h"
#include <dos/dos.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <string.h>

#define _STR(A) #A
#define STR(A) _STR(A)

// Some custom command (this isn't a driver so numbers don't matter)
#define CMD_CONNECT 	CMD_NONSTD + 0
#define CMD_DISCONNECT	CMD_NONSTD + 1

#define DB_RESULT_BUFF_SIZE 1024

extern struct ExecBase *SysBase;

struct MiniDBUsr
{
	struct Node n;
	UWORD ref;
	ULONG autoinc;
	struct Task *usrTask;
	mdbfnCallback *fnUsrCallback;
	void *ctx;
};

static struct MiniDBUsr *getTaskUsr(struct LibDevBase *base)
{
	struct Node *n = NULL;

	if (!IsListEmpty(&base->usrData)){
		for(n=base->usrData.lh_Head; n->ln_Succ != NULL; n = n->ln_Succ){
			if (((struct MiniDBUsr*)n)->usrTask == FindTask(NULL)){
				return (struct MiniDBUsr*)n;
			}
		}
	}
	return NULL ;
}

static BOOL addTaskUsr(struct LibDevBase *base)
{
	struct MiniDBUsr *usr = NULL ;

	if (!(usr=getTaskUsr(base))){
		// Not found, allocate
		usr = (struct MiniDBUsr*)AllocVec(sizeof(struct MiniDBUsr), MEMF_CLEAR | MEMF_ANY);
		if (!usr){
			return FALSE;
		}
		usr->usrTask = FindTask(NULL);
		usr->ref = 1;
		AddHead(&base->usrData, (struct Node*)usr);
	}else{
		++usr->ref;
	}
	return TRUE ;
}

void miniDBresult(mDBF *mDB, char t, UL recordid, char *data, int code)
{
	struct MiniDBUsr *usr;
	struct LibDevBase *base;
	
	base = (struct LibDevBase *)mDB->root->ctx;
	if (base){	
		if ((usr = getTaskUsr(base))){
			if (usr->fnUsrCallback){
				usr->fnUsrCallback(mDB->fn, t, recordid, data, code, usr->ctx);
			}
		}
	}
}

static void _reset_list(struct List *l)
{
	l->lh_Tail = NULL;
    l->lh_Head = (struct Node *)&l->lh_Tail;
    l->lh_TailPred = (struct Node *)&l->lh_Head;
}

__SAVE_DS__ struct LibDevBase* __ASM__ libdev_library_open(__REG__(a6, struct LibDevBase *)base)
{
	
	if (!addTaskUsr(base)){
		return NULL;
	}
	
	return base;
}

__SAVE_DS__ void __ASM__ libdev_library_close(__REG__(a6, struct LibDevBase *) base)
{
	struct MiniDBUsr *usr = NULL ;

	ObtainSemaphore(&base->sem);
	mDB_flushall(base->db); // Flush data back to files when process has closed library
	ReleaseSemaphore(&base->sem);
	
	if ((usr=getTaskUsr(base))){
		if (usr->ref <= 1){
			Remove((struct Node*)usr);
			FreeVec(usr);
		}else{
			--usr->ref;
		}
	}
}

__SAVE_DS__ struct LibDevBase* __ASM__ libdev_initalise(__REG__(a6, struct LibDevBase *)base)
{	
	SysBase = *(struct ExecBase **)4;
	_reset_list(&base->usrData);
	InitSemaphore(&base->sem);
	if (!(base->db=mDB_init())){
		return NULL;
	}
	base->db->mDB_output = miniDBresult;
	base->db->ctx = base;

	return base;
}

__SAVE_DS__ void __ASM__ libdev_cleanup(__REG__(a6, struct LibDevBase *)base)
{
	struct Node *n;
	// Stop it and tidy up
	if (!IsListEmpty(&base->usrData)){
		while((n=RemHead(&base->usrData))){
			FreeVec(n);
		}
	}
	if (base->db){
		mDB_flushall(base->db);
		mDB_kill(base->db);
	}
}

///////////////////////////////////////////////////////////////
//
// Start of library functions
//
//
//

__SAVE_DS__ int __ASM__ OpenDB(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base)
{
	int ret = mDB_open(base->db,dbname);
	
	return ret;
}

__SAVE_DS__ int __ASM__ CloseDB(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base)
{
	int ret = mDB_close(base->db,dbname);
	
	return ret;
}

__SAVE_DS__ BOOL __ASM__ SetCallback(__REG__(a0, mdbfnCallback*) fn, __REG__(a1, void*) ctx, __REG__(a6, struct LibDevBase *)base)
{
	struct MiniDBUsr *usr;

	if ((usr = getTaskUsr(base))){
		usr->fnUsrCallback = fn;
		usr->ctx = ctx;
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ LONG __ASM__ GetRecordSize(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base)
{
	int len;
	ObtainSemaphore(&base->sem);
	len = mDB_recordsize(base->db,dbname);
	ReleaseSemaphore(&base->sem);
	return len;
}

__SAVE_DS__ int __ASM__ Create(__REG__(a0, char*) dbname, __REG__(a1, char*) data, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_create(base->db, dbname, data);
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Add(__REG__(a0, char*) dbname, __REG__(a1, char*) data, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;
	struct MiniDBUsr *usr;

	ObtainSemaphore(&base->sem);
	ret = mDB_add(base->db, dbname, data, NULL);
	if (ret){
		mDB_flush(base->db, dbname);
	}
	if ((usr = getTaskUsr(base))){ // save autoinc from this operation for this user
		mDB_curautoinc(base->db, dbname, &usr->autoinc);
	}
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Update(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(a2, char*) blank, __REG__(a3, char*) data, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_update(base->db, dbname, idx, key, blank, data, NULL);
	if (ret){
		mDB_flush(base->db, dbname);
	}
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Delete(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_delete(base->db, dbname, idx, key);
	if (ret > 0){
		mDB_flush(base->db, dbname);
	}
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Find(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_find(base->db, dbname, idx, key, NULL);
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Search(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(d1, int) rows, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_search(base->db, dbname, idx, key, rows, NULL);
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ GetRecord(__REG__(a0, char*) dbname, __REG__(d0, ULONG) id, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_read(base->db, dbname, id, NULL);
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Next(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(d1, ULONG) recordID, __REG__(d2, int) rows, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_cursorset(base->db,dbname,idx, key,recordID);
	if (ret == MDB_RETURN_OK){
		ret = mDB_cursornext(base->db, dbname, idx, rows, NULL);
	}
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ int __ASM__ Prev(__REG__(a0, char*) dbname, __REG__(d0, int) idx, __REG__(a1, char*) key, __REG__(d1, ULONG) recordID, __REG__(d2, int) rows, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	ret = mDB_cursorset(base->db,dbname,idx, key,recordID);
	if (ret == MDB_RETURN_OK){
		ret = mDB_cursorprev(base->db, dbname, idx, rows, NULL);
	}
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ ULONG __ASM__ CurrAutoInc(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base)
{
	struct MiniDBUsr *usr;
	ULONG ret = 0;

	// Get last captured autoinc from Add operation.
	if ((usr = getTaskUsr(base))){
		ret = usr->autoinc;
	}
	
	return ret;
}

__SAVE_DS__ int __ASM__ CreateDB(__REG__(a0, char*) dbname, __REG__(a1, char*) spec, __REG__(a6, struct LibDevBase *)base)
{
	int ret = 0;

	ObtainSemaphore(&base->sem);
	// Check if this database is already existing or already open in the open db list
	if (mDB_exists(base->db, dbname)){
		ret = MDB_RETURN_DUP;
	}else{
		ret = mDB_create(base->db,dbname,spec);
		if (ret){
			if (!mDB_open(base->db, dbname)){
				ret = MDB_RETURN_ERR;
			}
		}
	}
	ReleaseSemaphore(&base->sem);
	
	return ret;
}

__SAVE_DS__ ULONG __ASM__ GetMemUse(__REG__(a0, char*) dbname, __REG__(a6, struct LibDevBase *)base)
{
	ULONG mem=0;
	mDBF *db ;
	
	ObtainSemaphore(&base->sem);
	if (dbname){
		if ((db=mDBi_fn(base->db, dbname))){
			mem = mDB_dbmemory(db);
		}
	}else{
		mem = mDB_allmemory(base->db);
	}
	ReleaseSemaphore(&base->sem);
	
	return mem;
}