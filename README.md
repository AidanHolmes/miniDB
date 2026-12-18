# MiniDB library
Simple ISBT string database library with command line tool.
The original code was taken from https://github.com/markc-attic/miniDB - Copyright (c) 2010 Hans Harder.
This version has been modified to work with Amiga OS 3.
Some issues were fixed to allow larger key indexes and fix some memory allocation checks.
More information in the Doc files.

Example creation of a database from the command line:
> mdb RAM:contacts c id:i10|name:a20|address:a50|type:n3|_udx:1|_idx:2|

Creates a contacts.dat file and 2 index files; contacts.idx1 and contacts.idx2.  
Content of contacts.dat is clear text
> ISBT2.1|89|294|1796718469|1796718469|0|0|0|0|4|38|2|u1|2|||||||||  
> Fid:i10|name:a20|address:a50|type:n3|

New contacts can then be added with
> mdb RAM:contacts a #|John Smith|101 Main Street, Main Town|5|

Updates the database file to show
> ISBT2.1|89|294|1796718469|1796719179|0|0|1|0|4|38|2|u1|2|||||||||  
> Fid:i10|name:a20|address:a50|type:n3|  
> R1|John Smith|101 Street,Main Town|5|       

## Versions
1.0 - (Dec 2026) Initial version
1.1 - (Dec 2026) fix: incremental index not saved on unclean shutdown - now saved after every add

## Shared library
The shared minidb.library should be installed into the **LIBS:** directory.
As with all libraries, this will continue to be in memory until all applications have closed the library and it is flushed by the OS.
You can force a flush (assuming no applications have the library open) with a shell command: 
> avail flush

The shared library allows many applications to access a database without needing to worry about file locks and concurrency.

Prototypes for the library exist in the **miniDB/Includes** directory. MiniDB library also requires inclusion of **miniDB/Includes/minidb/libtypes.h**.

## Static lib
A static **minidb.lib** is built which contains all the necessary objects to statically link to the mdb_lib functions. 

## Building
All files are written for SAS/C and VBCC compilers. 
The root directory has a standard makefile which generates the required debug and release makefiles in the directories
```
/miniDB/Release
/miniDB/Debug
```

Building Debug and Release targets gives you a minidb.lib static library, which is then linked by other applications and the minidb.library.
MDB command line tool provides query, update, delete, rebuild indexes and other functions to manage a DB.

### SAS/C 6.5
Simple usage from root directory to build everything:
```
smake
```

Valid build targets are:
```
smake all
smake clean
smake Release/makefile
smake Debug/makefile
```

The **all** build will invoke the build for Debug and Release targets.
The **makefile** builds will only create the makefiles in Release or Debug target directories and not invoke a build

### VBCC
You will need the standard Linux make build tool. 
Simple usage to build everything:
> make -f makefile.vbcc

Valid build targets are:
```
make -f makefile.vbcc all
make -f makefile.vbcc clean
make -f makefile.vbcc Release/makefile
make -f makefile.vbcc Debug/makefile
```
The **all** build will invoke the build for Debug and Release targets.
The **makefile** builds will only create the makefiles in Release or Debug target directories and not invoke a build