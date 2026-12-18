/* -------------------------------------------------------------------------- *
 * Description  : ISAM library, data and btree file wrapper
 *
 * Revision 2.1 : Removed old btree library references
 *                Added rebuild index function (can be used to quickly migrate to 2.xx)
 * Revision 2.0 : Adapted for new btree library
 *                Redesigned functions for better linking to programs
 * Revision 1.0 : Initial revision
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
 * File:        mdb_lib.c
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
 *              v1.1 mDB_add now writes the header back to db file (doesn't 
 *              depend on the db being closed properly)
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "bt.h"
#include "mdb_lib.h"
#include "mdb_func.h"
#ifdef __SASC
#include "atof.h"
#endif

#ifdef MDB_USE_AMIGAIO
	#ifdef _DEBUG
		#include <dos/dos.h>
		#include <proto/dos.h>
		#include <dos/dostags.h>
		#include <stdarg.h>
	#endif
	void bug(struct Library *DOSBase, BPTR fdbg, char *format, ...)
	{
		char dbg_buff[1024];
		va_list args;
		va_start(args, format);
		
		vsprintf(dbg_buff, format, args);
		dbg_buff[1023] = '\0';
		
		FPuts(fdbg, dbg_buff);
	}
	#define GetDOSBase(x) struct Library *DOSBase = x->doslib
#else
	#define GetDOSBase(x) 
#endif

#ifdef _DEBUG
	#ifdef MDB_USE_AMIGAIO
		#define D(x)	x
	#else
		#define D(x)
	#endif
#else
	#define D(x)
#endif

#define   mDBVERSION "ISBT2.1"		 /* version of datafile layout */

void mDBi_showoutput(mDBF *mDB, char t, UL id, char *s, int code) {
	if (mDB)
		printf("%lu|%s\n",mDB->recno,s);
	else
		printf("%s\n",s);
}
#ifdef MDB_USE_AMIGAIO
#include <devices/timer.h>
#include <proto/timer.h>
#include <clib/timer_protos.h>

#define AMIGA_EPOCH_OFFSET_SECS  252460800UL
time_t amigaTime(time_t *sec)
{
	struct Device *TimerBase;
	struct IORequest timereq;
	struct timeval a;
	time_t retsec = 0;
	
	if (OpenDevice("timer.device", 0, &timereq, 0)==0){
		TimerBase = timereq.io_Device;
		GetSysTime(&a);
		retsec = (time_t)a.tv_secs + AMIGA_EPOCH_OFFSET_SECS;
		if (sec){
			*sec = retsec;
		}
		
		CloseDevice(&timereq);
	}
	return retsec;
}
#endif

static void* dbAlloc(mDBF *mDB, unsigned long bytes)
{
	void *mem = MEMALLOC(bytes);
	if (mem){
		mDB->memused += bytes;
	}
	return mem;
}

unsigned long mDB_dbmemory(mDBF *cur)
{
	unsigned long bytesused;
	int i;
	
	// total allocated mem for db
	bytesused = cur->memused;
	// total index memory
	for (i=0; i<MDB_KEYMAX; i++) {
		if (cur->idx[i]!=NULL) {
			bytesused += cur->idx[i]->memused;
		}
	}
	
	return bytesused;
}

unsigned long mDB_allmemory(miniDB *m)
{
	unsigned long bytesused ;
	mDBF *cur;

	// Work out entire memory allocation
	bytesused = sizeof(miniDB);
	
	// Walk all open databases
	for (cur = m->mDBFS; cur!=NULL; cur=cur->next){
		bytesused += mDB_dbmemory(cur);
	}

	return bytesused;
}

int mDBi_writehdr(mDBF *mDB)
{
	char  hdr[MDB_HDRMAXLEN],tmp[9];
	int	i,j;
	GetDOSBase(mDB->root);

	sprintf(hdr,"%s|%d|%d|%ld|%ld|%ld|%ld|%ld|%d|%d|%d|%d|",
			mDB->ID,
			mDB->recsize ,mDB->datastart,
			mDB->creation,mDB->updtime,
			mDB->delno   ,mDB->dellist  ,mDB->autoincr,mDB->logging,
			mDB->fldno   ,mDB->fldbytes ,mDB->keyno);
	for (i=0; i<MDB_KEYMAX; i++) {
		if (mDB->key[i][0].fldno!=0) {
			for (j=0; j<8; j++)
				if (mDB->key[i][j].fldno!=0) {
					sprintf(tmp,"%s%s%d",(j)?":":"",
						(mDB->key[i][j].flags&MDB_IDX_ATTR_UNIQUE) != 0?"u":"",
						mDB->key[i][j].fldno);
					strcat(hdr,tmp);
				}
		}
		strcat(hdr,"|");
	}
	i=strlen(hdr);
	memset(&hdr[i],32,(MDB_HDRMAXLEN-1)-i);			/* make remaining empty */
	hdr[MDB_HDRMAXLEN-1]=10;
	if (FSEEK_ISERR(FSEEK(mDB->fp,0,FSEEK_SET))){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_writehdr: FSEEK to 0 error %d\n", IoErr()));
		return(0);
	}
	i = FWRITE(mDB->fp,hdr,MDB_HDRMAXLEN);
	if (FWRITE_ISERR(i)){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_writehdr: FWRITE error ret %d code %d\n", i, IoErr()));
	}
	FFLUSH(mDB->fp);
	return i;
}

char *nextStrToken(char **str, char token)
{
	char *p = *str, *ret = *str;
	
	if (*str == NULL) return NULL;
again:
	for (p=*str; *p != '\0' && *p!=token;p++);
	ret = *str;
	if (*p == token){
		if (p-(*str) == 0){
			(*str)++;
			goto again;
		}
		*p++ = '\0';
		(*str) = p;
	}else{
		*str = NULL;
	}
	return ret;
}

int mDBi_readhdr(mDBF *mDB,int version_sw)
{
	char hdr[MDB_HDRMAXLEN],fld[MDB_FLDMAXLEN+1],*p, *tok;
	int  i,n;
	GetDOSBase(mDB->root);

	if (FSEEK_ISERR(FSEEK(mDB->fp,0,FSEEK_SET))){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_readhdr: FSEEK error %d\n", IoErr()));
		return(0);
	}
	if (FREAD_ISERR(FREAD(mDB->fp,hdr,MDB_HDRMAXLEN))){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_readhdr: FREAD error %d\n", IoErr()));
		return(0);
	}
	if ((!version_sw && strncmp(hdr,mDBVERSION,7)!=0) || hdr[MDB_HDRMAXLEN-1]!=10){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_readhdr: version error - %s\n", hdr));
		return(0);
	}
	/* ------------- clear key list --------------- */
	for (i=0; i<MDB_KEYMAX; i++){  
		for (n=0; n<MDB_KEYFIELDS; n++){ 
			mDB->key[i][n].fldno=0;
			mDB->key[i][n].flags=0;
		}
	}

	for (i=1; i<21; i++) {
		getfield(i,hdr,fld,MDB_FLDMAXLEN,'|');
		switch (i) {
		case  1 :
			fld[7]=0;
			strcpy(mDB->ID,fld);
			break;
		case  2 :
			mDB->recsize=(unsigned)atoi(fld);
			break;
		case  3 :
			mDB->datastart=(unsigned)atoi(fld);
			break;
		case  4 :
			mDB->creation=(time_t)atol(fld);
			break;
		case  5 :
			mDB->updtime=(time_t)atol(fld);
			break;
		case  6 :
			mDB->delno=(UL)atol(fld);
			break;
		case  7 :
			mDB->dellist=(UL)atol(fld);
			break;
		case  8 :
			mDB->autoincr=(unsigned)atoi(fld);
			break;
		case  9 :
			mDB->logging=atoi(fld);
			break;
		case 10 :
			mDB->fldno=atoi(fld);
			break;
		case 11 :
			mDB->fldbytes=atoi(fld);
			break;
		case 12 :
			mDB->keyno=atoi(fld);
			break;
		default :
			if (i<22) {
				tok = fld;
				p=nextStrToken(&tok,':');
				for (n=0; (p && n<MDB_KEYFIELDS); n++) {
					if (*p == 'u'){
						mDB->key[i-13][n].flags |= MDB_IDX_ATTR_UNIQUE;
						++p;
					}
					mDB->key[i-13][n].fldno=atoi(p);
					p=nextStrToken(&tok,':');
				}
			}
			break;
		}
	}
	return(1);
}

/* check if fn is already opened */
mDBF *mDBi_fn(miniDB* m,char *fn)
{
	mDBF *cur;

	cur = m->mDBFS;
	while (cur!=NULL && strcmp(fn,cur->fn)!=0)  cur=cur->next;
	return cur;
}

/* add new fn structure */
mDBF *mDBi_addfn(miniDB* m,char *fn)
{
	mDBF *cur,*new;

	cur=m->mDBFS;
	new=(mDBF *)MEMALLOC(sizeof(mDBF));
	if (new) {
		memset(new, 0, sizeof(mDBF));
		new->memused = sizeof(mDBF);
		new->next=cur;
		new->prev=0;
		if (cur)  cur->prev=new;
		strcpy(new->fn,fn);
		new->no=1;
		new->root = m;
		m->mDBFS=new;
	}else{
		D(bug(m->doslib, m->fdbg, "mDBi_addfn: memory error\n"));
	}
	return new;
}

/* add new fn structure */
void mDBi_delfn(mDBF *cur)
{
	mDBF *tmp;

	tmp=cur->prev;
	if (cur->prev) {
		tmp=cur->prev;
		tmp->next=cur->next;
	} else
		cur->root->mDBFS=cur->next;
	if (cur->next) {
		tmp=cur->next;
		tmp->prev=cur->prev;
	}
	if (cur->fldnms){ MEMFREE(cur->fldnms); cur->fldnms=0;}
	if (cur->fld){ MEMFREE(cur->fld); cur->fld = 0;}
	if (cur->fldtype){ MEMFREE(cur->fldtype);cur->fldtype=0;}
	if (cur->fldlens){ MEMFREE(cur->fldlens);cur->fldlens=0;}
	if (cur->fldofs){ MEMFREE(cur->fldofs);cur->fldofs=0;}
	if (cur->record){ MEMFREE(cur->record);cur->record=0;}
	if (cur->varrec){ MEMFREE(cur->varrec);cur->varrec=0;}
	if (cur->fldbuff){ MEMFREE(cur->fldbuff);cur->fldbuff=0;}
	if (cur->fldbuff2){ MEMFREE(cur->fldbuff2);cur->fldbuff2=0;}
	if (cur->logout){ MEMFREE(cur->logout);cur->logout=0;}
	if (cur->dstout){ MEMFREE(cur->dstout);cur->dstout=0;}

	MEMFREE(cur);    
}

int mDB_exists(miniDB* m, char *fn)
{
	mDBF   *cur = 0;
	FHANDLE fh = 0;
	char fn2[MDB_DBFILENAMEMAX];
	GetDOSBase(m);
	
	// Is the filename already open in the cache?
	if ((cur=mDBi_fn(m,fn))){
		return 1;
	}
	sprintf(fn2,"%s.dat",fn);
	if (FOPEN_ISERR(fh=FOPEN_EXISTING(fn2))){
		return 0; // doesn't exist or is locked!
	}
	FCLOSE(fh);
	return 1;
}

mDBF *mDBi_open(miniDB* m, char *fn,int  version_sw)
{
	mDBF   *cur = 0;
	char 	*p,*n,*s,fn2[MDB_DBFILENAMEMAX],*flds;
	int	len,i,ofs, ret = 0, maxfldlen=0;
	GetDOSBase(m);

	cur=mDBi_fn(m,fn);
	if (cur) {
		if (version_sw || strcmp(cur->ID,mDBVERSION)==0) return(cur);
		D(bug(m->doslib, m->fdbg, "mDBi_open: version error - %s\n", cur->ID));
		return(0);
	}
	if ((cur=mDBi_addfn(m,fn))==0){
		D(bug(m->doslib, m->fdbg, "mDBi_open: addfn failed\n"));
		return(0);
	}
	sprintf(fn2,"%s.dat",fn);
	if (FOPEN_ISERR(cur->fp=FOPEN_EXISTING(fn2))){
		D(bug(m->doslib, m->fdbg, "mDBi_open: FOPEN error for file %s\n", fn2));
		goto exit;
	}
	/* --------- read fileinfo ---------------- */
	if (mDBi_readhdr(cur,version_sw)==0) {
		D(bug(m->doslib, m->fdbg, "mDBi_open: mDBi_readhdr failed\n"));
		goto exit;
	}
	len=cur->fldbytes; 
	if (!(flds=cur->fldnms=(char *)dbAlloc(cur, len+1))) goto exit;
	if (FREAD_ISERR(FREAD(cur->fp,flds,len))) {
		D(bug(m->doslib, m->fdbg, "mDBi_open: FREAD error %d\n", IoErr()));
		goto exit;
	}
	flds[len]=0;		/* replace <LF> and terminate string*/
	strcpy(&flds[0],&flds[1]);	/* skip STATUS char */

	FSEEK(cur->fp,0,FSEEK_END);
	cur->records= (FTELL(cur->fp) - cur->datastart) / cur->recsize;
	cur->varrecsize = cur->recsize+cur->fldno+1 + sizeof(MDB_RECNO_FLD);

	if (!(cur->fld    =(char **)dbAlloc(cur, sizeof(char *) * cur->fldno))) goto exit;
	if (!(cur->fldtype=(char **)dbAlloc(cur, sizeof(char *) * cur->fldno))) goto exit;
	if (!(cur->fldlens =(int *)  dbAlloc(cur, sizeof(int   ) * cur->fldno))) goto exit;
	if (!(cur->fldofs =(int *)  dbAlloc(cur, sizeof(int   ) * cur->fldno))) goto exit;
	if (!(cur->record =(char *) dbAlloc(cur, sizeof(char) * cur->recsize))) goto exit;
	if (!(cur->varrec =(char *) dbAlloc(cur,sizeof(char) * cur->varrecsize))) goto exit;
	if (!(cur->logout =(char *) dbAlloc(cur,sizeof(char) * (cur->varrecsize+20)))) goto exit;
	if (!(cur->dstout =(char *) dbAlloc(cur,sizeof(char) * cur->varrecsize))) goto exit;

	if (cur->logging) {
		sprintf(fn2,"%s.log",fn);
		cur->logfp=FOPEN_NEWEXIST(fn2);
		if (cur->logfp){
			FSEEK(cur->logfp, 0, FSEEK_END);
		}
	}
	/* --------------- build fieldname array ------------ */
	i=0;
	ofs=1;
	for (p=flds;(n=strchr(p,'|'))!=0; p=n) {
		n[0]=0;
		cur->fld[i]=p;
		s=strchr(p,':');
		s[0]=0;
		cur->fldtype[i]=&s[1];
		cur->fldlens[i]=atoi(&cur->fldtype[i][1]); // cache field len
		if (cur->fldlens[i] > maxfldlen) maxfldlen = cur->fldlens[i]; // catch largest field len
		cur->fldofs[i]=ofs;
		ofs+=atoi(&s[2]);
		n++;
		i++;
	}
	if (cur->fldbytes > maxfldlen) maxfldlen = cur->fldbytes; // Set to max name of fields if this is larger than data
	cur->fldbuff = dbAlloc(cur, maxfldlen+1);
	cur->fldbuff2 = dbAlloc(cur, maxfldlen+1);
	if (!cur->fldbuff || !cur->fldbuff2){
		goto exit;
	}
	ret = 1;
exit:
	if (ret == 0){
		D(bug(m->doslib, m->fdbg, "mDBi_open: failed - likely memory error\n"));
		if (cur->fp){
			FCLOSE(cur->fp);
			cur->fp = 0;
		}
		if (cur->logging){
			FCLOSE(cur->logging);
			cur->logging = 0;
		}
		mDBi_delfn(cur);
		cur = NULL ;
	}
	return(cur);
}

int mDBi_keylength(mDBF *mDB,int k)
{
	int l,j,n,fldno;

	l=0;
	if (k>=0 && k<8 && mDB->key[k][0].fldno!=0) {
		for (j=0; j<8; j++) {
			fldno=mDB->key[k][j].fldno;
			if (fldno) {
				if (l) l++;
				n = mDB->fldlens[fldno-1]; // use cached len
				l+=n;
			}
		}
	}
	return l;
}

int mDB_open(miniDB *m,char *fn)
{
	mDBF *mDB;
	mDB=mDBi_open(m,fn,1);
	if (mDB) {
		mDB->no++; 			/* increase number connections */
		return(1);
	}
	return(0);
}

int mDBi_close(mDBF *mDB)
{
	GetDOSBase(mDB->root);
	
	mDBi_writehdr(mDB);			/* save isam header */
	if (mDB->no) return(1);
	mDBi_idxclose(mDB,0);			/* close all open indexes      */
	if (mDB->logging && mDB->logfp) FCLOSE(mDB->logfp);
	FCLOSE(mDB->fp);
	mDBi_delfn(mDB);			/* remove from open file list  */
	return(1);
}

int mDB_close(miniDB *m, char *fn) {
	mDBF *mDB;

	mDB=mDBi_fn(m,fn);
	if (!mDB){
		D(bug(m->doslib, m->fdbg, "mDB_close: return 0, mDBi_fn cannot open %s\n", fn));
		return(0);
	}
	if (mDB->no > 0) mDB->no--;  /* decrease number connections */
	return mDBi_close(mDB);
}

int mDB_curautoinc(miniDB* m,char *fn, UL *autoinc)
{
	mDBF *mDB;

	mDB=mDBi_open(m,fn,1);
	if (mDB) {
		*autoinc = mDB->autoincr;
		return 1;
	}
	*autoinc = 0;
	return 0;
}

int mDB_recordsize(miniDB *m, char *fn)
{
	mDBF *mDB;

	mDB=mDBi_open(m,fn,1);
	if (mDB) {
		return mDB->varrecsize;
	}
	D(bug(m->doslib, m->fdbg, "mDB_recordsize: return 0, mDBi_open cannot open %s\n", fn));
	return(0);
}

int mDB_fields(miniDB *m,char *fn, char *dst)
{
	mDBF    *mDB;
	int     i;
	char    *str,tmp[MDB_FIELDNAMEMAX+1];
	
	if ((mDB=mDBi_open(m,fn,0))==0){ 
		D(bug(m->doslib, m->fdbg, "mDB_fields: return 0, mDBi_open cannot open %s\n", fn));
		return(0);
	}
	str = mDB->fldbuff;
	strcpy(str,MDB_RECNO_FLD);
	for (i=0; i<mDB->fldno; i++) {
		sprintf(tmp,"%s|",mDB->fld[i]);
		strcat(str,tmp);
	}
	if (dst) strcpy(dst,str);
	else if (m->mDB_output) m->mDB_output(0,'f',0,str,1);
	return(1);
}

int mDB_header(miniDB* m,char *fn,int type,char *dst)
{
	mDBF   *mDB;
	int	 tp,i,j,fld;
	struct tm *t;
	char   str[512],tmp[81];

	if ((mDB=mDBi_open(m,fn,1))==0){
		D(bug(m->doslib, m->fdbg, "mDB_header: return 0, mDBi_open cannot open %s\n", fn));
		return(0);  /* diff versions allowed */
	}

	for (tp=MDB_DATES; tp<=MDB_FIELDS; tp++) {
		if (type==0 || tp==type) {
			fld=0;
			switch (tp) {
			case MDB_DATES :
				t=localtime(&mDB->creation);
				sprintf(str,"version  =%s|",mDB->ID);
				sprintf(tmp,"creation =%04d-%02d-%02d %02d:%02d:%02d|",
						1900+t->tm_year,t->tm_mon+1,t->tm_mday,
						t->tm_hour,t->tm_min,t->tm_sec);
				strcat(str,tmp);
				t=localtime(&mDB->updtime);
				sprintf(tmp,"updated  =%04d-%02d-%02d %02d:%02d:%02d|",
						1900+t->tm_year,t->tm_mon+1,t->tm_mday,
						t->tm_hour,t->tm_min,t->tm_sec);
				strcat(str,tmp);
				fld=2;
				break;
			case MDB_RECORD:
				sprintf(str,"recsize  =%d|datastart=%d|autoincr =%ld|logging  =%s|records  =%lu|no.del   =%lu|dellist  =%lu|no.fld   =%d|no.key   =%d|",
						mDB->recsize,mDB->datastart,mDB->autoincr,
						mDB->logging?"on":"off",mDB->records - mDB->delno,
						mDB->delno,mDB->dellist,mDB->fldno,mDB->keyno);
				fld=9;
				break;
			case MDB_CREATE:
				sprintf(str,"create   =");
				for (i=0; i<mDB->fldno; i++) {
					sprintf(tmp,"%s:%s|",mDB->fld[i],mDB->fldtype[i]);
					strcat(str,tmp);
				}
				for (i=0; i<MDB_KEYMAX; i++) {
					if (mDB->key[i][0].fldno!=0) {
						sprintf(tmp,"_key%d",i+1);
						strcat(str,tmp);
						for (j=0; j<8; j++) if (mDB->key[i][j].fldno!=0) {
								sprintf(tmp,":%d",mDB->key[i][j].fldno);
								strcat(str,tmp);
							}
						strcat(str,"|");
					}
				}
				fld=1;
				break;
			case MDB_FIELDS:
				strcpy(str,"fldnames =");
				for (i=0; i<mDB->fldno; i++) {
					sprintf(tmp,"%s|",mDB->fld[i]);
					strcat(str,tmp);
				}
				fld=1;
				break;
			default    :
				D(bug(m->doslib, m->fdbg, "mDB_header: return 0, unknown type %d\n", tp));
				return(0);
				break;
			} /*switch*/
			if (fld) {
				if (dst)
					strcpy(dst,str);
				else if (m->mDB_output) {
					if (fld==1)
						m->mDB_output(0,'i',0,str,1);
					else {
						for (i=1; i<=fld; i++) {
							getfield(i,str,tmp,80,'|');
							m->mDB_output(0,'i',0,tmp,1);
						}
					}
				}
			}
		}
	} /*for*/
	return(1);
}

int mDB_create(miniDB* m,char *fn,char *flds)
{
	mDBF	  mDB, *mDBp;
	btFP 	  *IDX;
	char 	  *p,*n,*s,fn2[MDB_DBFILENAMEMAX];
	char *nms = 0; // was nms[512]
	char *fldspec = 0;
	int	  i,l, nmslen, ret = 0,uniquekey;
	GetDOSBase(m);
	
	nmslen = strlen(flds) + 2; // at least as long as the flds plus 2 bytes
	if (!(nms = MEMALLOC(nmslen))){
		D(bug(m->doslib, m->fdbg, "mDB_create: memory error\n"));
		return 0;
	}
	if (!(fldspec = MEMALLOC(strlen(flds)))){
		D(bug(m->doslib, m->fdbg, "mDB_create: memory error\n"));
		MEMFREE(nms);
		return 0;
	}
	strcpy(fldspec, flds);

	memset(&mDB, 0, sizeof(mDB));
	mDB.root = m;
	strncpy(mDB.ID,mDBVERSION,7);
	strcpy(nms,"F");
	for (p=fldspec;(n=strchr(p,'|'))!=0; p=n) {
		n[0]=0;
		uniquekey=0;
		if ((s=strchr(p,':'))==0) goto exit;
		if (*p=='_') {
			if (*(p+1) == 'u'){
				uniquekey = 1;
			}
			i=0;
			do {
				s[0]=0;
				p=&s[1];
				if(uniquekey==1) mDB.key[mDB.keyno][i].flags |= MDB_IDX_ATTR_UNIQUE;
				mDB.key[mDB.keyno][i++].fldno=atoi(p);
				s=strchr(p,':');
			} while (s);
			mDB.keyno++;
		} else {
			mDB.fldno++;
			strcat(nms,p);
			strcat(nms,"|");
			mDB.recsize+=atoi(&s[2]);
		}
		n++;
	}
	mDB.recsize+=mDB.fldno+2;	/* increase for <status>[<record..>]<LF>
				   and fieldseperators */
	mDB.fldbytes=strlen(nms)+1;	/* len = <status><flds...> + <LF> */
	nms[mDB.fldbytes-1]=10;
	mDB.datastart=256+mDB.fldbytes;
	mDB.creation=mDB.updtime=TIME(0);
	strcpy(mDB.fn,fn);
	/* -------------------------- create datafile(s) */
	sprintf(fn2,"%s.dat",fn);
	if (FOPEN_ISERR(mDB.fp=FOPEN_NEW(fn2))){
		D(bug(m->doslib, m->fdbg, "mDB_create: FOPEN error %d for file %s\n", IoErr(), fn2));
		goto exit;
	}
	mDBi_writehdr(&mDB);
	/* --------------------------- Fieldnames record*/
	FWRITE(mDB.fp, nms, mDB.fldbytes);
	FCLOSE(mDB.fp);
	mDBp=mDBi_open(m,fn,0);
	if (mDBp) {
		/* ------------------------- create indexfile(s) */
		for (i=0; i<mDB.keyno; i++) {
			sprintf(fn2,"%s.idx%d",fn,i+1);
			l=mDBi_keylength(mDBp,i);
			if (l) {
				FDELETE(fn2);
				IDX=btOpen(fn2, l);
				if (IDX==0){ 
					D(bug(m->doslib, m->fdbg, "mDB_create: btOpen error\n"));
					goto exit;
				}
				btClose(IDX);
			}
		}
		mDBi_close(mDBp);
	}
	ret = 1;
exit:
	if(nms){
		MEMFREE(nms);
	}
	if(fldspec){
		MEMFREE(fldspec);
	}
	return(ret);
}

void mDBi_fieldfmt(mDBF *mDB,char *format,char *keyfld,char *dst)
{
	char   *p,t;
	int    i,l,l2, isneg;
	UL val;
	double f;

	t=format[0];
	l=atoi(&format[1]);
	p=strchr(&format[1],'.');
	l2=(p)?atoi(&p[1]):0;
	if (!dst && t=='c') t='a';
	switch (t) {
	case 'c' :		/* only UPPERCASE and without spaces */
		strtrim(keyfld);
		while ((p=strchr(keyfld,' '))!=0) strcpy(&p[0],&p[1]);
		for (i=0; keyfld[i]!=0; i++)  keyfld[i]=toupper(keyfld[i]);
		break;
	case 'a' :
		i = strlen(keyfld);
		memset(keyfld+i, 32, l-i);
		keyfld[i+1] = 0;
		break;
	case 'n' :  	/* numeric key */
		isneg = serialStrToNumber((unsigned char*)&val, keyfld, sizeof(UL), 0, '\0');
		if (isneg){
			sprintf(keyfld,"%0*d",l,val);
		}else{
			sprintf(keyfld,"%0*u",l,val);
		}
		break;
	case 'i' :  	/* numeric key */
		serialStrToNumber((unsigned char*)&val, keyfld, sizeof(UL), 0, '\0');
		if (mDB) {
			if (val==0) {
				mDB->autoincr++;
				val=mDB->autoincr;
			} else if ((mDB->autoincr)<val){ // provided value is higher than last autoincr, reset to higher index
				mDB->autoincr=val;  
			}
		}
		sprintf(keyfld,"%0*u",l,val);
		break;
	case 'f' :  	/* floatingpoint key */
		f=atof(keyfld);			/* to be improved */
		sprintf(keyfld,"%0*.*f",l,l2,f);
		break;
	}
	if (dst) {
		strtrim(keyfld);
		for(i=strlen(keyfld); i < l;i++){ // A bit faster way to pad with spaces
			keyfld[i] = ' ';
		}
		keyfld[i] = 0;
		if (*dst!=0)  strcat(dst,"|");    /* place seperator between keyfields */
		strcat(dst,keyfld);
	}
}

void mDBi_rec2field(mDBF *mDB,int fldno)
{
	char   *p,t;
	char *fldstr = mDB->fldbuff;
	int    l,l2;
	double f;

	t=mDB->fldtype[fldno][0];
	l = mDB->fldlens[fldno]; // use cached len
	p=strchr(&mDB->fldtype[fldno][1],'.');
	l2=(p)?atoi(&p[1]):0;
	strncpy(fldstr,&mDB->record[mDB->fldofs[fldno]],l);
	fldstr[l]=0;
	strtrim(fldstr);
	switch (t) {
	case 'c' :
	case 'a' :
		break;
	case 'i' :
	case 'n' :  	/* numeric fld */
		l=atoi(fldstr);
		sprintf(fldstr,"%d",l);
		break;
	case 'f' :  	/* floatingpoint key */
		f=atof(fldstr);	 		   /* to be improved */
		sprintf(fldstr,"%*.*f",l2+2,l2,f);
		break;
	}
	/* place seperator between keyfields */
	strcat(mDB->varrec,fldstr);
	strcat(mDB->varrec,"|");
}

void mDBi_rec2fields(mDBF *mDB)
{
	int i;
	mDB->varrec[0] = '\0';
	for (i=0; i<mDB->fldno; i++) mDBi_rec2field(mDB,i);
}


void mDBi_field2rec(mDBF *mDB,int clr,char *blank,char *data)
{
	int  		i,l;
	char *fldstr = mDB->fldbuff; // use calculated buffer

	if (clr) memset(mDB->record,32,mDB->recsize);   	/* clear record */
	mDB->record[0]='R';                                /* valid Row status */
	for (i=0; i<mDB->fldno; i++) {
		l = mDB->fldlens[i]; // use cached len
		getfield(i+1,data,fldstr,l,'|');
		if (clr || (blank && strcmp(blank,fldstr)!=0)) {	 /* only if filled */
			mDBi_fieldfmt(mDB,mDB->fldtype[i],fldstr,0);
			strncpy(&mDB->record[mDB->fldofs[i]],fldstr,l);
		}
	}
	mDB->record[mDB->recsize-1]=10;
}


void mDBi_buildkey(mDBF *mDB,int no,char *key)
{
	char  t;
	char *keystr ;
	int   l,i,fldno;

	key[0] = 0; // null terminate string
	keystr = mDB->fldbuff2; // use buffer 2 because key uses the first buffer

	for (i=0; i<MDB_KEYFIELDS; i++) {
		fldno=mDB->key[no][i].fldno;
		if (fldno==0) break;
		fldno--;
		t=mDB->fldtype[fldno][0];
		l = mDB->fldlens[fldno];
		strncpy(keystr,&mDB->record[mDB->fldofs[fldno]],l);
		keystr[l]=0;
		mDBi_fieldfmt(mDB,mDB->fldtype[fldno],keystr,key);
	}
}

int mDBi_updkey(mDBF *mDB,char type,UL recno)
{
	int  i, rc;
	char *key = mDB->fldbuff;

	mDBi_idxopen(mDB,0);
	for (i=0; i<MDB_KEYMAX; i++) {
		if (mDB->idx[i]!=0) {
			mDBi_buildkey(mDB,i,key);
			if (type=='d'){ 
				if ((rc = btDeleteKey(mDB->idx[i],key,recno)) != bOk){
					if (rc == bErrKeyNotFound){
						D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_updkey: cannot delete key, not found\n"));
						return MDB_RETURN_NOTFOUND;
					}
					D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_updkey: btDeleteKey error %d\n", rc));
					return rc;
				}
			}
			if (type=='a'){
				if ((rc=btInsertKey(mDB->idx[i],key,recno)) != bOk){
					if (rc == bErrDupKeys){
						D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_updkey: cannot insert key, duplicate exists\n"));
						return MDB_RETURN_DUP;
					}
					D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_updkey: btInsertKey error %d\n", rc));
					return rc;
				}
			}
		}
	}
	return MDB_RETURN_OK;
}

int  mDBi_idxopen(mDBF *mDB,int no)
{
	char  fn2[MDB_DBFILENAMEMAX];
	int   i,l;

	for (i=0; i<MDB_KEYMAX; i++) {
		if (!no || no==(i+1)) {
			if (mDB->key[i][0].fldno && mDB->idx[i]==0) {
				sprintf(fn2,"%s.idx%d",mDB->fn,i+1);
				l=mDBi_keylength(mDB,i);
				if (l){
					if (!mDB->idx[i]){ // open if not already open
						mDB->idx[i]=btOpen(fn2, l);
						if (!mDB->idx[i]){
							D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_idxopen: failed to open index %s\n", fn2));
						}
					}
					if (mDB->idx[i]){
						mDB->idx[i]->unique = (mDB->key[i][0].flags & MDB_IDX_ATTR_UNIQUE)!=0?true:false;
#ifdef _DEBUG
						mDB->idx[i]->fdbg = mDB->root->fdbg; // pass the debug file
#endif
					}
				}
			}
		}
	}
	if (no && mDB->idx[no-1]==0){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_idxopen: failed, returning 0\n"));
		return(0);
	}
	return(1);
}

void mDBi_idxclose(mDBF *mDB,int no)
{
	int      i;

	for (i=0; i<MDB_KEYMAX; i++) {
		if (!no || no==(i+1)) {
			if (mDB->idx[i]) {
				btClose(mDB->idx[i]);
				mDB->idx[i]=0;
			}
		}
	}
}

int mDBi_writedata(mDBF *mDB,int clr,char *blank,char *data)
{
	GetDOSBase(mDB->root);
	
	mDBi_field2rec(mDB,clr,blank,data);
	mDBi_rec2fields(mDB);
	memset(&mDB->record[1],32,mDB->recsize-3);
	strncpy(&mDB->record[1],mDB->varrec,strlen(mDB->varrec));
	if (FWRITE_ISERR(FWRITE(mDB->fp,mDB->record,mDB->recsize))){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_writedata: FWRITE error %d\n", IoErr()));
		return MDB_RETURN_ERR;
	}
	mDBi_field2rec(mDB,clr,blank,mDB->varrec);
	mDB->updtime=TIME(0);
	
	return MDB_RETURN_OK;
}

void mDBi_log(mDBF *mDB,char typ)
{
	GetDOSBase(mDB->root);
	
	if (mDB->logging && mDB->logfp) {
		time_t sec;
		struct tm *t;
		sec=TIME(0);
		t=localtime(&sec);
		sprintf(mDB->logout,"%04d%02d%02d %02d%02d%02d %c|%s\n",
				1900+t->tm_year,t->tm_mon+1,t->tm_mday,
				t->tm_hour,t->tm_min,t->tm_sec,
				typ,mDB->varrec);
		FWRITE(mDB->logfp, mDB->logout, strlen(mDB->logout));
		FFLUSH(mDB->logfp);
	}
}
	
int mDBi_testaddrec(mDBF *mDB,char *data, UL *existingrec, char *dst)
{
	int  i, ret=MDB_RETURN_OK, retbt, saveautoinc;
	char *key = mDB->fldbuff;
	char *readDst = mDB->dstout;
	
	*existingrec = 0;

	// Create mDB->record for new data
	saveautoinc = mDB->autoincr;
	mDBi_field2rec(mDB,1,NULL,data); // uses fldbuff
	mDB->autoincr = saveautoinc;
	mDBi_idxopen(mDB,0);
	for (i=0; i<MDB_KEYMAX; i++) {
		if (mDB->idx[i]!=0) {
			if (mDB->idx[i][0].unique){
				saveautoinc = mDB->autoincr;
				mDBi_buildkey(mDB,i,key); // uses fldbuff2
				mDB->autoincr = saveautoinc;
				retbt = bFindKey_i(mDB->idx[i], key, existingrec);
				
				if (retbt == bKeyFound){ // return clashing record
					readDst[0] = '\0';
					ret = mDBi_read(mDB,*existingrec,1,readDst); // indirectly uses fldbuff
					
					if (dst) dst[0] = 0;
					*existingrec += 1; // user indexes start from 1 ..
					if (dst){
						if (MDB_ISOK_RET(ret)){
							strcpy(dst,readDst);
						}
					}else if (mDB->root->mDB_output) {
						mDB->root->mDB_output(mDB,'r',*existingrec, readDst,ret);
					}
					
					break;// found an index clash so exit
				}else if(retbt == bErrKeyNotFound){
					*existingrec = 0;
				}else if(retbt <= bErrSectorSize){
					D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_testaddrec: bFindKey_i error %d\n", retbt));
					ret = 0;
				}
			}
		}
	}

	return ret;
}

int  mDBi_addrec(mDBF *mDB,char *data,char *dst)
{
	UL	recno;
	int ret = MDB_RETURN_OK;
	GetDOSBase(mDB->root);

	if (mDB->delno) {
		recno=mDB->datastart+(mDB->dellist*mDB->recsize);
		FSEEK(mDB->fp,recno,FSEEK_SET);
		if (FREAD_ISOK(FREAD(mDB->fp,mDB->record,mDB->recsize))){  /* read deleted record */
			mDB->delno--;
			mDB->dellist=atol(&mDB->record[1]);
			FSEEK(mDB->fp,recno,FSEEK_SET);
		} else {                       /* should not happen, dellist is corrupted ?  */
			D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_addrec: FREAD error\n"));
			mDB->delno=0;		/* clean dellist and append */
			FSEEK(mDB->fp,0,FSEEK_END);
			recno=FTELL(mDB->fp);
		}
	} else {				/* no deleted records to fill, append it */
		FSEEK(mDB->fp,0,FSEEK_END);
		recno=FTELL(mDB->fp);
	}
	recno=(recno - mDB->datastart) / mDB->recsize;
	if ((ret=mDBi_writedata(mDB,1,0,data)) != MDB_RETURN_OK){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_addrec: mDBi_writedata error %d\n", ret));
		return ret;
	}
	mDBi_log(mDB,'a');
	ret = mDBi_updkey(mDB,'a',recno); // key failed to set (unique issue?)
	mDB->records++;
	mDB->recno=recno+1; 		/* recno from 1 - ... */
	if (dst)
		sprintf(dst,"%lu|%s",mDB->recno,mDB->varrec);
	else if (mDB->root->mDB_output)
		mDB->root->mDB_output(mDB,'a',mDB->recno,mDB->varrec,1);
	return(ret);
}

/* return no of rows added */
int  mDB_add(miniDB* m,char *fn,char *data,char *dst)
{
	mDBF  *mDB;
	int ret = 0;
	UL existingrec;

	if ((mDB=mDBi_open(m,fn,0))==0){ 
		D(bug(m->doslib, m->fdbg, "mDB_add: mDBi_open error\n"));
		return(0);
	}
	if(!(ret=mDBi_testaddrec(mDB,data, &existingrec, dst))){
		D(bug(m->doslib, m->fdbg, "mDB_add: mDBi_testaddrec error %d\n", ret));
		return ret;
	}
	if (existingrec == 0){
		ret=mDBi_addrec(mDB,data,dst);
		if (ret != MDB_RETURN_OK){
			D(bug(m->doslib, m->fdbg, "mDB_add: warning mDBi_addrec not ok - %d\n", ret));
		}
		mDBi_writehdr(mDB); // update last unique key entry
	}else{
		ret = MDB_RETURN_DUP; // it's still ok if record exists. User to check response
	}
	return(ret);
}

int  mDBi_read(mDBF *mDB, UL recno, int sw, char *dst)
{
	bAdrType adr = 0;
	GetDOSBase(mDB->root);
	
	mDB->recno=recno;
	recno=mDB->datastart + (recno * mDB->recsize);
	if (FSEEK_ISERR(FSEEK(mDB->fp,recno,FSEEK_SET))){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_read: FSEEK error %d\n", IoErr()));
		return(0);
	}
	if (FREAD_ISERR(FREAD(mDB->fp,mDB->record,mDB->recsize))){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_read: FREAD error %d\n", IoErr()));
		return(0);
	}
	mDB->record[mDB->recsize-1]=0;
	strtrim(mDB->record);
	if (mDB->record[0]!='R'){
		D(bug(mDB->root->doslib, mDB->root->fdbg, "mDBi_read: record is not of type 'R', return 0\n"));
		return(0);
	}
	strcpy(mDB->varrec,&mDB->record[1]);
	mDBi_field2rec(mDB,1,0,mDB->varrec);
	mDB->recno++;		                          /* recno from 1 - ... */
	if (dst)
		sprintf(dst,"%lu|%s",mDB->recno,mDB->varrec);
	else if (sw && mDB->root->mDB_output) {
		mDB->root->mDB_output(mDB,'r',mDB->recno, mDB->varrec,1);
	}
	return(1);
}

int  mDB_first(miniDB* m,char *fn,int idxno,int norows,char *dst)
{
	mDBF  *mDB;
	int   st;
	char  *key = 0;
	UL    recno;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_first: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	key = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_first: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--;
	st=btFindFirstKey(mDB->idx[idxno],key,&recno);
	if (st==bOk) {
		do {
			mDBi_read(mDB,recno,1,dst);
		} while (--norows>0 && btFindNextKey(mDB->idx[idxno],key,&recno)==bOk);
		return(1);
	}
	
	D(bug(m->doslib, m->fdbg, "mDB_first: btFindFirstKey error %d\n", st));
		
	return(0);
}

int  mDB_last(miniDB* m,char *fn,int idxno,int norows,char *dst)
{
	mDBF *mDB;
	int   st;
	char  *key = 0;
	UL    recno;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_last: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	key = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_last: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--;
	st=btFindLastKey(mDB->idx[idxno],key,&recno);
	if (st==bOk) {
		do {
			mDBi_read(mDB,recno,1,dst);
		} while (--norows>0 && btFindPrevKey(mDB->idx[idxno],key,&recno)==bOk);
		return(1);
	}
	D(bug(m->doslib, m->fdbg, "mDB_last: btFindLastKey error %d\n", st));
	return(0);
}

void mDBi_inp2key(mDBF *mDB,int idxno,char *inp,char *key)
{
	char  *keystr = mDB->fldbuff2;
	int   i,fldno;

	key[0] = 0;
	i=0;
	//for (i=0; i<MDB_KEYFIELDS; i++) {
		fldno=mDB->key[idxno][i].fldno;
		//if (fldno==0) break;
		fldno--;

		getfield(i+1,inp,keystr,mDB->fldlens[fldno],'|');
		mDBi_fieldfmt(0,mDB->fldtype[fldno],keystr,key);
		//break; // just process the 1 key field (multiple not supported anyway and key buffer too small)
	//}
}

int   mDBi_equal(mDBF *mDB,int idxno,char *key,char *rkey,UL *recno)

{
	mDBi_idxopen(mDB,idxno+1);
	mDBi_inp2key(mDB,idxno,key,rkey);
	return bFindKey_i(mDB->idx[idxno],rkey,recno);
}

int  mDB_prev(miniDB* m,char *fn, int idxno, char *key, int norows, char *dst)
{
	mDBF  *mDB;
	char  *rkey=0;
	UL    recno;
	int ret ;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_prev: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_prev: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--;
	if ((ret=mDBi_equal(mDB,idxno,key,rkey,&recno))==bOk) {
		while (norows-- && btFindPrevKey(mDB->idx[idxno],rkey,&recno)==0)
			mDBi_read(mDB,recno,1,dst);
		return(1);
	}
	D(bug(m->doslib, m->fdbg, "mDB_prev: mDBi_equal error %d\n", ret));
	return(0);
}

int  mDB_find(miniDB* m,char *fn, int idxno, char *key, char *dst)
{
	mDBF  *mDB;
	char  *rkey = 0;
	UL    recno;
	int ret;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_find: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_find: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--;
	if ((ret=mDBi_equal(mDB,idxno,key,rkey,&recno))==bOk) {
		mDBi_read(mDB,recno,1,dst);
		return(1);
	}
	D(bug(m->doslib, m->fdbg, "mDB_find: mDBi_equal error %d\n", ret));
	return(0);
}

int  mDB_next(miniDB* m,char *fn,int idxno,char *key,int norows,char *dst)
{
	mDBF  *mDB;
	char  *rkey;
	UL    recno;
	int ret;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_next: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_next: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--;
	if ((ret=mDBi_equal(mDB,idxno,key,rkey,&recno))==bOk) {
		while (norows-- && btFindNextKey(mDB->idx[idxno],rkey,&recno)==bOk)
			mDBi_read(mDB,recno,1,dst);
		return(1);
	}
	D(bug(m->doslib, m->fdbg, "mDB_next: mDBi_equal error %d\n", ret));
	return(0);
}

int  mDB_cursornext(miniDB* m,char *fn,int idxno,int norows,char *dst)
{
	mDBF  *mDB;
	UL    recno;
	int st;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_cursornext: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_cursornext: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--; // zero based for rest of function
	
	while (norows--){
		// curBuf and curKey are set by mDB_cursorset
		if (mDB->idx[idxno]->curBuf && mDB->idx[idxno]->curKey) {
			if ((st=btFindNextKey(mDB->idx[idxno],NULL,&recno))==bOk){
				mDBi_read(mDB,recno,1,dst);
			}
			if (st == bErrKeyNotFound || st == bErrEndOfIndex){
				return MDB_RETURN_NOTFOUND; // no more results
			}
			if (st != bOk && st != bErrKeyNotFound && st != bErrEndOfIndex){
				D(bug(m->doslib, m->fdbg, "mDB_cursornext: btFindNextKey failed, err %d\n", st));
				return 0;
			}
		}else{ // curBuf or curKey not set
			// use the first entry
			if ((st=btFindFirstKey(mDB->idx[idxno],NULL,&recno)) == bOk){
				mDBi_read(mDB,recno,1,dst);
			}
			if (st == bErrKeyNotFound || st == bErrEndOfIndex){
				return MDB_RETURN_NOTFOUND; // no more results
			}
			if (st != bOk && st != bErrKeyNotFound && st != bErrEndOfIndex){
				D(bug(m->doslib, m->fdbg, "mDB_cursornext: btFindFirstKey failed, err %d\n", st));
				return 0;
			}
		}
	}
	
	return 1;
}

int  mDB_cursorprev(miniDB* m,char *fn,int idxno,int norows,char *dst)
{
	mDBF  *mDB;
	UL    recno;
	int st;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_cursorprev: mDBi_open failed to open %s\n", fn));
		return 0;
	}
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_cursorprev: mDBi_idxopen failed to open index %d\n", idxno));
		return 0;
	}
	if (idxno) idxno--; // zero based for rest of function
	
	// curBuf and curKey are set by mDB_cursorset
	while(norows--){
		if (mDB->idx[idxno]->curBuf && mDB->idx[idxno]->curKey) {
			if ((st=btFindPrevKey(mDB->idx[idxno],NULL,&recno))==bOk){
				mDBi_read(mDB,recno,1,dst);
			}
			if (st == bErrKeyNotFound || st == bErrEndOfIndex){
				return MDB_RETURN_NOTFOUND; // no more results
			}
			if (st != bOk && st != bErrKeyNotFound && st != bErrEndOfIndex){
				D(bug(m->doslib, m->fdbg, "mDB_cursorprev: btFindPrevKey failed, err %d\n", st));
				return 0;
			}
		}else{ // curBuf or curKey not set
			// Try to get last entry
			if ((st=btFindLastKey(mDB->idx[idxno],NULL,&recno)) == bOk){
				mDBi_read(mDB,recno,1,dst);
			}
			if (st == bErrKeyNotFound || st == bErrEndOfIndex){
				return MDB_RETURN_NOTFOUND; // no more results
			}
			if (st != bOk && st != bErrKeyNotFound && st != bErrEndOfIndex){
				D(bug(m->doslib, m->fdbg, "mDB_cursorprev: btFindLastKey failed, err %d\n", st));
				return 0;
			}
		}
	}
	
	return 1;
}

int  mDB_cursorset(miniDB* m,char *fn,int idxno,char *key,UL setrec)
{
	mDBF  *mDB;
	btFP *h=0; // make rec() macro work
	bAdrType    recno;
	int   st,ret=MDB_RETURN_ERR;
	char *normKey = 0;
	
	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_cursorset: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_cursorset: mDBi_idxopen failed to open index %d\n", idxno+1));
		return(0);
	}
	if (idxno) idxno--; // zero based for rest of function
	
	h = mDB->idx[idxno];
	
	if (!key){ // if key not set then clear h->curKey and curBuf
		h->curKey = 0;
		h->curBuf = 0;
		ret = MDB_RETURN_OK;
	}else{
		normKey = mDB->fldbuff;
		mDBi_inp2key(mDB,idxno,key,normKey);
		st=bFindKey_i(h, normKey, &recno);
		if (st == bOk){
			if (setrec == 0){ // no record number specified, use first found
				return MDB_RETURN_OK;
			}else{ // find record number within duplicate keys
				--setrec;
				do{
					if (rec(h->curKey) == setrec){
						return MDB_RETURN_OK;
					}
					st = btFindNextKey(h, normKey, &recno);
				}while(st == bOk);
			}		
			// An error, translate to mdb_lib return
			if (st == bErrEndOfIndex || st == bErrKeyNotFound){
				ret = MDB_RETURN_NOTFOUND;
			}else{
				ret = MDB_RETURN_ERR;
			}
		}
	}
	
	return ret;
}

int  mDB_search(miniDB* m,char *fn,int idxno,char *key,int norows,char *dst)
{
	mDBF  *mDB;
	char  *rkey = NULL;
	bAdrType    recno;
	int   st,ret=0, readrows = 0;

	readrows = norows < 0?norows*-1:norows;
	
	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_search: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	if (idxno) idxno--;
	
	if (mDBi_idxopen(mDB,idxno+1)==0){
		D(bug(m->doslib, m->fdbg, "mDB_search: mDBi_idxopen failed to open index %d\n", idxno+1));
		return(0);
	}
	mDBi_inp2key(mDB,idxno,key,rkey);
	if (*rkey) {
		st=bFindKey_i(mDB->idx[idxno], rkey, &recno);
		if (st == bErrKeyNotFound){ // use last key and re-find to get recno
			st=bFindKey_i(mDB->idx[idxno], mDB->idx[idxno]->curKey, &recno);
		}
		if (st == bOk){
			--readrows;
			if (!(ret = mDBi_read(mDB,recno,1,dst))){
				D(bug(m->doslib, m->fdbg, "mDB_search: mDBi_read error %d\n", ret));
				return ret;
			}
		
			if (norows < 0){
				ret = mDB_prev(m,fn, idxno+1, mDB->idx[idxno]->curKey, readrows, dst);
			}
			if (norows > 0){
				ret = mDB_next(m,fn, idxno+1, mDB->idx[idxno]->curKey, readrows, dst);
			}
		}
	} 
	return ret;
}

int mDB_delete(miniDB* m,char *fn,int idxno,char *key)
{
	mDBF  *mDB;
	int   ndel;
	UL	recno;
	char  *rkey = 0 ;
	UL    rrecno;
	GetDOSBase(m);

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_delete: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_delete: mDBi_idxopen failed to open index %d\n", idxno));
		return(0);
	}
	ndel=0;
	mDBi_idxopen(mDB,0);
	if (idxno) idxno--;
	if (mDBi_equal(mDB,idxno,key,rkey,&rrecno)==bOk) {
		if (mDBi_read(mDB,rrecno,0,0)) {
			mDBi_log(mDB,'d');
			if (!mDBi_updkey(mDB,'d',rrecno)){
				D(bug(m->doslib, m->fdbg, "mDB_delete: mDBi_updkey failed to delete record %u\n", rrecno));
				return 0;
			}
			recno=mDB->dellist;
			mDB->dellist=rrecno;
			mDB->delno++;
			memset(mDB->record,32,mDB->recsize-1);
			mDB->record[0]='D';
			sprintf(&mDB->record[1],"%lu|",recno);

			recno=mDB->datastart+(rrecno * mDB->recsize);
			if (FSEEK_ISERR(FSEEK(mDB->fp,recno,FSEEK_SET))){
				D(bug(m->doslib, m->fdbg, "mDB_delete: FSEEK error\n"));
				return(0);
			}
			if (FWRITE_ISERR(FWRITE(mDB->fp,mDB->record,mDB->recsize))){
				D(bug(m->doslib, m->fdbg, "mDB_delete: FWRITE error\n"));
				return 0;
			}
			ndel++;
		}
	}
	if (ndel) mDBi_writehdr(mDB);
	return(ndel);
}

int mDB_update(miniDB* m,char *fn,int idxno,char *key,char *blank,char *data,char *dst)
{
	mDBF  *mDB;
	int   nupd;
	UL	recno;
	char  *rkey;
	UL    rrecno;
	GetDOSBase(m);

	nupd=0;
	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_update: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	if (mDBi_idxopen(mDB,idxno)==0){
		D(bug(m->doslib, m->fdbg, "mDB_delete: mDB_update failed to open index %d\n", idxno));
		return(0);
	}
	if (idxno) idxno--;
	if (mDBi_equal(mDB,idxno,key,rkey,&rrecno)==bOk) {
		mDBi_read(mDB,rrecno,0,dst);
		mDBi_log(mDB,'o');
		recno=mDB->datastart+(rrecno * mDB->recsize);
		if (FSEEK_ISERR(FSEEK(mDB->fp,recno,FSEEK_SET))){
			D(bug(m->doslib, m->fdbg, "mDB_update: FSEEK error\n"));
			return(0);
		}
		if (!mDBi_updkey(mDB,'d',rrecno)){
			D(bug(m->doslib, m->fdbg, "mDB_update: mDBi_updkey failed to delete record %u\n", rrecno));
			return 0;
		}
		if (!mDBi_writedata(mDB,0,blank,data)){
			D(bug(m->doslib, m->fdbg, "mDB_update: mDBi_writedata failed\n"));
			return 0;
		}
		mDBi_log(mDB,'u');
		if (!mDBi_updkey(mDB,'a',rrecno)){
			D(bug(m->doslib, m->fdbg, "mDB_update: mDBi_updkey failed to add record %u\n", rrecno));
			return 0;
		}
		mDB->recno++;
		if (dst)
			sprintf(dst,"%lu|%s",mDB->recno,mDB->varrec);
		else if (m->mDB_output)
			m->mDB_output(mDB,'u',mDB->recno,mDB->varrec,1);
		nupd++;
	}
	if (nupd)    FFLUSH(mDB->fp);
	return(1);
}

int  mDB_read(miniDB* m,char *fn,UL recno,char *dst)
{
	mDBF  *mDB;
	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_read: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	if (recno>0)
		recno--;
	else{
		D(bug(m->doslib, m->fdbg, "mDB_read: invalid record number\n"));
		return(0);
	}
	return mDBi_read(mDB,recno,1,dst);
}

int  mDB_dropindex(miniDB* m,char *fn,int idxno)
{
	mDBF  *mDB;
	GetDOSBase(m);
	
	char  fn2[MDB_FIELDNAMEMAX+1];
	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_dropindex: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	if (idxno) idxno--;
	if (mDB->key[idxno][0].fldno) {
		mDBi_idxclose(mDB,idxno+1);			/* close index    */
		mDB->keyno--;
		mDB->key[idxno][0].fldno=0;
		mDBi_writehdr(mDB);
		sprintf(fn2,"%s.idx%d",mDB->fn,idxno+1);
		FDELETE(fn2);
		return 1;
	}
	D(bug(m->doslib, m->fdbg, "mDB_dropindex: no valid field number for index %d\n", idxno));
	return(0);
}

int  mDB_rebuildindex(miniDB* m,char *fn,int idxno)
{
	mDBF  *mDB;
	char  fn2[MDB_FIELDNAMEMAX+1];
	int   i,l,ok;
	UL    recno;
	char  *rkey;
	GetDOSBase(m);

	if ((mDB=mDBi_open(m,fn,1))==0){
		D(bug(m->doslib, m->fdbg, "mDB_rebuildindex: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	rkey = mDB->fldbuff;
	ok=0;
	for (i=0; i<MDB_KEYMAX; i++) {
		if (!idxno || idxno==(i+1)) {
			if (mDB->key[i][0].fldno!=0 ) {
				sprintf(fn2,"%s.idx%d",mDB->fn,i+1);
				l=mDBi_keylength(mDB,i);
				/* --------------- make index ------------------ */
				if (l==0){
					D(bug(m->doslib, m->fdbg, "mDB_rebuildindex: mDBi_keylength error, returned zero\n"));
					return 0;
				}
				FDELETE(fn2);
				if (mDB->idx[i]=btOpen(fn2, l)){
					mDB->idx[i]->unique = (mDB->key[i][0].flags&MDB_IDX_ATTR_UNIQUE)!=0?true:false;
#ifdef _DEBUG
					mDB->idx[i]->fdbg = m->fdbg; // pass the debug file
#endif
					
					/* --------- read data and build index ----------*/
					sprintf(fn2,"Building index %d",i+1);
					if (m->mDB_output) m->mDB_output(mDB,'i',0,fn2,1);
					if (FSEEK_ISERR(FSEEK(mDB->fp,mDB->datastart,FSEEK_SET))){
						D(bug(m->doslib, m->fdbg, "mDB_rebuildindex: FSEEK error\n"));
						return(0);
					}
					recno=0;
					while (FREAD_ISERR(FREAD(mDB->fp,mDB->record,mDB->recsize))) {
						if (mDB->record[0]!='D') {
							mDB->record[mDB->recsize-1]=0;
							strtrim(mDB->record);
							strcpy(mDB->varrec,&mDB->record[1]);
							mDBi_field2rec(mDB,1,0,mDB->varrec);
							mDBi_buildkey(mDB,i,rkey); // TO DO: does this double autoincrement?
							btInsertKey(mDB->idx[i],rkey,recno);
						}
						recno++;
					}
					mDBi_idxclose(mDB,i+1);
					ok++;
				}else{
					D(bug(m->doslib, m->fdbg, "mDB_rebuildindex: btOpen error, returned null\n"));
					return (0);
				}
			}
		}
	}
	if (ok) {
		if (!idxno)  strcpy(mDB->ID,mDBVERSION);
		mDBi_writehdr(mDB);
		return(1);
	}
	D(bug(m->doslib, m->fdbg, "mDB_rebuildindex: return 0, no indexes rebuilt\n"));
	return(0);
}

int  mDB_createindex(miniDB* m, char *fn,int idxno,char *key)
{
	mDBF  *mDB;
	char  *p,*s;
	int   i;

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_createindex: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	if (idxno) idxno--;
	if (mDB->key[idxno][0].fldno==0) {			/* if empty */
		/* ----------- determine index fields ---------- */
		i=0;
		s=p=&key[0];
		while (s) {
			mDB->key[idxno][i++].fldno=atoi(p);
			s=strchr(p,':');
			if (s) p=&s[1];
		}
		mDB->keyno++;
		if (mDB_rebuildindex(m,fn,idxno+1)==0)
			mDB->keyno--;
		else
			return(1);
	}
	D(bug(m->doslib, m->fdbg, "mDB_createindex: mDB->key[%d][0].fldno not zero\n", idxno));
	return(0);	  /* no success */
}

int mDB_kill(miniDB* m) {
	while (m->mDBFS) {
		m->mDBFS->no=0;
		mDBi_close(m->mDBFS);
	}
	return(1);
}


int mDB_log(miniDB* m, char *fn,char *key)
{
	mDBF  *mDB;
	GetDOSBase(m);

	if ((mDB=mDBi_open(m,fn,0))==0){
		D(bug(m->doslib, m->fdbg, "mDB_log: mDBi_open failed to open %s\n", fn));
		return(0);
	}
	if (strcmp(key,"on")==0) {
		if (mDB && !mDB->logging) {
			char fn2[81];
			sprintf(fn2,"%s.log",mDB->fn);
			mDB->logfp=FOPEN_NEWEXIST(fn2);
			if (mDB->logfp){
				FSEEK(mDB->logfp, 0, FSEEK_END);
				mDB->logging=1;
				mDBi_writehdr(mDB);
			}
		}
	} else if (mDB->logging) {
		FCLOSE(mDB->logfp);
		mDB->logging=0;
		mDBi_writehdr(mDB);
	}
	return(1);
}

miniDB* mDB_init() {
	miniDB *m=NULL;
#ifdef MDB_USE_AMIGAIO
	#ifdef _DEBUG
	struct Library *DOSBase;
	#endif
#endif
	m = MEMALLOC(sizeof(miniDB));
	if (m){
		memset(m, 0, sizeof(miniDB));

#ifdef MDB_USE_AMIGAIO
		if (!(m->doslib=OpenLibrary("dos.library", 36))){
			MEMFREE(m);
			return NULL;
		}
		#ifdef _DEBUG
			DOSBase = m->doslib;
			m->fdbg = Open("VNC:10/10/620/100/MiniDB (miniDB)/AUTO/CLOSE/WAIT", MODE_NEWFILE);
		#endif
#endif
	}
	return m;
}

void mDB_flush(miniDB *m, char *fn)
{
	mDBF *mDB;
	GetDOSBase(m);
	
	if ((mDB=mDBi_open(m,fn,0))){
		mDBi_idxclose(mDB,0);		/* close all open indexes      */
		if (mDB->logging && mDB->logfp) FFLUSH(mDB->logfp);
		FFLUSH(mDB->fp);
	}else{
		D(bug(m->doslib, m->fdbg, "mDB_flush: mDBi_open failed to open %s\n", fn));
	}
}

void mDB_flushall(miniDB* m) {
	mDBF  *mDB;
	GetDOSBase(m);

	for (mDB=m->mDBFS; mDB!=0; mDB=mDB->next) {
		mDBi_idxclose(mDB,0);		/* close all open indexes      */
		if (mDB->logging && mDB->logfp) FFLUSH(mDB->logfp);
		FFLUSH(mDB->fp);
	}
}

void mDB_exit(miniDB* m) {
	mDB_kill(m);
#ifdef MDB_USE_AMIGAIO
	CloseLibrary(m->doslib);
#endif
	MEMFREE(m);
}
