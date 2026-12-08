/* -------------------------------------------------------------------------- *
 * Description : ISAM-BTREE library with a small footprint
 *
 * ------------------------------------------------------------------------- *
 * Copyright (c) 2010 Hans Harder
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * ------------------------------------------------------------------------- */
/*
 * Product:     Amiga MiniDB library
 * File:        mdb_lib.h
 * Description: minidb library functions for ISAM database operation
 * Changes:     Incorporate Amiga OS file I/O functionality and replaced stdio
 *              in the code. 
 *              Additional cursor set, next and prev functions to allow reentry
 *              for multiple clients.
 *              Additional memory buffers to hold larger records and grow/shrink
 *              according to database row size.
 *              New database spec to support unique and non-unique indexes. 
 *              ISAM version incremented to 2.1 to recognise _idx and _udx.
 *              Check unique index clashes before inserts/updates
 *              Wrap globals into parent struct
 *              Callback function feature extended for results
 *              Truncated logic handling multientry key support which was never
 *              code complete.
 *              Debugging console feature to monitor errors in Amiga Workbench
 *              Dropped support for network server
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


#ifndef ISAM_LIB_H
#define ISAM_LIB_H

#include <time.h>
#include "bt.h"
#include "amigacompat.h"

#define UL	 	unsigned long
#define MDB_KEYMAX			10
#define MDB_KEYFIELDS		8
#define MDB_FIELDNAMEMAX	80
#define MDB_DBNAMEMAX 		31  /* was 31 in struct */
#define MDB_DBFILENAMEMAX 	216  /* with .dat extension or .idx + 10 len number */
#define MDB_HDRMAXLEN		256 /* total allowed length of header */
#define MDB_FLDMAXLEN		40  /* each field definition length in header */

#define MDB_RECNO_FLD		"recno|"

// Flags
#define MDB_IDX_ATTR_UNIQUE	0x01

/* ----------------------- mDB_header() types ------------------------------ */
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


typedef struct {
	int fldno;
	int flags;
} mIdxAttr;

struct _mDBF;
typedef void (mDBOUTPUT) (struct _mDBF *, char, UL, char *, int code);

typedef struct {
	struct _mDBF  	*mDBFS ;   	         /* Linklist of open database files */
	mDBOUTPUT		*mDB_output;		// result and output callback
	void			*ctx;				// Save any pointer you like here
#ifdef MDB_USE_AMIGAIO
	struct Library *doslib;
	#ifdef _DEBUG
		BPTR fdbg;
	#endif
#endif
} miniDB;

typedef struct _mDBF{
  miniDB    *root;
  unsigned long memused;
  char     	fn[MDB_DBFILENAMEMAX];		/* filename */
  /* ----------------------------- DATA HEADER INFO ------------------------ */
  char 		ID[8];		/* FILEID = ISBT<version> (ex: ISBT1.0) */
  int  		recsize;	/* record size, 1e ch is recordstate ' '/'D' */
  int 		varrecsize; /* max size of return record with MDB_RECNO_FLD appended */
  int  		datastart;	/* start position of datarecords */
  time_t 	creation;	/* creation time    (secs1970) */
  time_t 	updtime;	/* last update time (secs1970) */
  UL 		delno;		/* no deleted */
  UL 		dellist;	/* first deleted record */
  UL		autoincr;	/* autoincrement counter */
  int		logging;	/* logging of insert/update/delete actions */
  int  		fldno;		/* no of fields */
  int  		fldbytes;	/* size of all fieldnames */
  int  		keyno;		/* no of keys */
  mIdxAttr	key[MDB_KEYMAX][MDB_KEYFIELDS]; /* max room for 10 key of max 8 fields - this is a lie!!! */
  /* ----------------------------- RUNTIME VARS ---------------------------- */
  int      	no;		/* no times opened */
  FHANDLE 	fp;		/* filepointer of datafile */
  FHANDLE	logfp;		/* filepointer of loggingfile */
  UL		records;	/* number of records */
  UL		recno;		/* current recordnumber  */
  /* ----------------------------- ALLOCATED MEMORY ------------------------ */
  btFP  	*idx[MDB_KEYMAX];	/* index filepointers */
  char 		*fldnms;	/* ptr to allocated room for all fieldnames */
  char    	**fld;		/* runtime array of pointers to fldnames */
  char    	**fldtype;  /* array of char type indicators for each field */
  int		*fldlens;	// new attribute to cache lengths
  char		*fldbuff;	// max length field buffer for names or data (max one)
  char		*fldbuff2;	// max length field buffer (sub function requirement)
  int     	*fldofs;
  char    	*record;	/* fixed datarecord buffer of recsize*/
  char    	*varrec;	/* variable length record (no padding) with seperator */
  char		*logout;	// arrgh! +20 +varrec
  char		*dstout;	// literally used once for dst param to feed into mDB_output
  /* ----------------------------- PREVIOUS/NEXT POINTERS ------------------ */
  void	   	*prev;		/* prev dbfile info */
  void     	*next;		/* next dbfile info */
} mDBF;

//extern mDBF 	*mDBFS;			/* Linklist off open database files */
//extern mDBOUTPUT *mDB_output;		/* output function */

/* -------------------------------------- INTERNAL USED function */
void 	mDBi_showoutput(mDBF *,char, UL,char*,int);
int		mDBi_writehdr(mDBF *);
int		mDBi_readhdr(mDBF *,int);
mDBF *	mDBi_fn(miniDB*,char *);
mDBF *	mDBi_addfn(miniDB*,char *);
void 	mDBi_delfn(mDBF *);
int 	mDBi_keylength(mDBF *,int);
mDBF *	mDBi_open(miniDB* m,char *,int);
int		mDBi_close(mDBF *);
void	mDBi_fieldfmt(mDBF *,char *,char *,char *); /* format field and standardise format */
void	mDBi_rec2field(mDBF *,int); /* capture field format into varrec inc pipe |*/
void	mDBi_rec2fields(mDBF *); /* Capture all fields in varrec */
void	mDBi_field2rec(mDBF *,int,char *,char *); /* process data entry field into mDBF->record for writing back to storage */
void	mDBi_buildkey(mDBF *,int,char *); /* inserts formatted key into last param based on last update of mDB->record */
int		mDBi_updkey(mDBF *,char,UL);
int		mDBi_idxopen(mDBF *,int);
void	mDBi_idxclose(mDBF *,int);
int		mDBi_writedata(mDBF *,int,char *,char *); /* write varrec to record */
void	mDBi_log(mDBF *,char);
int 	mDBi_addrec(mDBF *,char *,char *);
int 	mDBi_read(mDBF *,UL,int,char *);
void	mDBi_inp2key(mDBF *,int,char *,char *);
int	mDBi_equal(mDBF *,int,char *,char *,UL *);
// mDBi_testaddrec: data set to new record. Tests if unique key clashes and returns 
// first record to clash in dst and sets existingrec to record No.
// if existingrec is 0 then no clash found
int mDBi_testaddrec(mDBF *mDB,char *data, UL *existingrec, char *dst);


/* ------------------------------------------ USER functions */
unsigned long mDB_dbmemory(mDBF *cur); // get memory used by just a DB
unsigned long mDB_allmemory(miniDB*); // get all DB and library allocated memory
int		mDB_fields(miniDB*,char *,char *); // really dodgy fn to return all field names (cannot exceed 512 total len)
int		mDB_header(miniDB*,char *,int,char *); // printable header info for database - dodgy mem issues
int		mDB_create(miniDB*,char *,char *);
int		mDB_open(miniDB*,char *); // open named database
int		mDB_close(miniDB*,char *); // close named database
int 	mDB_exists(miniDB* m, char *fn); // returns 1 if exists, or 0 if not. Doesn't open or close existing

int 	mDB_recordsize(miniDB *, char *); // inform user of max record string len
int     mDB_curautoinc(miniDB* m,char *fn, UL *autoinc) ; // return last auto inc

int 	mDB_add(miniDB*,char *,char *,char *);
int		mDB_update(miniDB*,char *,int,char *,char *,char *,char *);
int		mDB_delete(miniDB*,char *,int,char *);

// Set key and record ID and then use to next or prev indexes
int     mDB_cursorset(miniDB* m,char *fn,int idxno,char *key,UL setrec);
int     mDB_cursornext(miniDB* m,char *fn,int idxno,int norows,char *dst);
int     mDB_cursorprev(miniDB* m,char *fn,int idxno,int norows,char *dst);

int 	mDB_find(miniDB*,char *,int,char *,char *);
int 	mDB_search(miniDB*,char *,int,char *,int,char *);
int 	mDB_read(miniDB*,char *,UL,char *);

int 	mDB_first(miniDB*,char *,int,int,char *);
int 	mDB_last(miniDB*,char *,int,int,char *);

int 	mDB_prev(miniDB*,char *,int,char *,int,char *);
int 	mDB_next(miniDB*,char *,int,char *,int,char *);

int 	mDB_dropindex(miniDB*,char *,int);
int 	mDB_createindex(miniDB*, char *,int,char *);
int     mDB_rebuildindex(miniDB*, char *,int);
int     mDB_log(miniDB*, char *,char *);

int		mDB_kill(miniDB*);
//int		mDB_option(miniDB*,char *,char *,char *);
miniDB*	mDB_init(void);
void 	mDB_flush(miniDB *m, char *fn); // flush a named DB and indexes
void 	mDB_flushall(miniDB*); // flush all back to disk
void	mDB_exit(miniDB*);

#endif
