 /*
 * Product:     Amiga MiniDB library
 * File:        amigacompat.h
 * Description: translation macros to exchange standard library to Amiga I/O
 * Changes:     Initial version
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
#ifndef __AMIGA_COMPAT_H
#define __AMIGA_COMPAT_H
#ifdef MDB_USE_AMIGAIO
#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/exec.h>

#endif

#ifdef MDB_USE_AMIGAIO
	#define FHANDLE 					BPTR
	#define FOPEN_EXISTING(name)		(Open(name,MODE_OLDFILE))
	#define FOPEN_NEWEXIST(name)		(Open(name,MODE_READWRITE))
	#define FOPEN_NEW(name)				(Open(name,MODE_NEWFILE))
	#define FOPEN_ISERR(x)				((x) == 0)
	#define FCLOSE(h)					(Close(h))
	#define FSEEK_SET 					OFFSET_BEGINNING
	#define FSEEK_CUR 					OFFSET_CURRENT
	#define FSEEK_END 					OFFSET_END
	#define FSEEK(h,pos,mode) 			(Seek(h,pos,mode))
	#define FSEEK_ISERR(res)			(res < 0)
	#define FWRITE(h,buf,len)			(Write(h,buf,len))
	#define FWRITE_ISERR(x)				((x) < 0)
	#define FFLUSH(h)					(Flush(h))
	#define FREAD(h,buf,len)			(Read(h,buf,len))
	#define FREAD_ISERR(x)				((x) < 0)
	#define FREAD_ISOK(x)				((x) >= 0)
	#define FTELL(h)					(Seek(h,0,OFFSET_CURRENT))
	#define TIME(x)						(amigaTime(x))
	#define MEMALLOC(x)					(AllocVec(x, MEMF_ANY | MEMF_CLEAR))
	#define MEMFREE(x)					(FreeVec(x))
	#define FDELETE(x)					(DeleteFile(x))
#else
	#define FHANDLE 					FILE*
	#define FOPEN_EXISTING(name)		(fopen(name,"rb+"))
	#define FOPEN_NEWEXIST(name)		(fopen(name,"ab+"))
	#define FOPEN_NEW(name)				(fopen(name,"wb+"))
	#define FOPEN_ISERR(x)				((x) == 0)
	#define FCLOSE(h)					(fclose(h))
	#define FSEEK_SET 					SEEK_SET
	#define FSEEK_CUR 					SEEK_CUR
	#define FSEEK_END 					SEEK_END
	#define FSEEK(h,pos,mode) 			(fseek(h,pos,mode))
	#define FSEEK_ISERR(res) 			(res != 0)
	#define FWRITE(h,buf,len)			(fwrite(buf,len,1,h))
	#define FWRITE_ISERR(x)				((x) < 1)
	#define FFLUSH(h)					(fflush(h))
	#define FREAD(h,buf,len)			(fread(buf,len,1,h))
	#define FREAD_ISERR(x)				((x) < 1)
	#define FREAD_ISOK(x)				((x) >= 1)
	#define FTELL(h)					(ftell(h))
	#define TIME(x)						(time(x))
	#define MEMALLOC(x)					(malloc(x))
	#define MEMFREE(x)					(free(x))
	#define FDELETE(x)					(unlink(x))
#endif

#endif