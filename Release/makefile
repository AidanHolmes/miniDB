 # Product:     Amiga MiniDB library
 # File:        makefile.master
 # Description: minidb package makefile template for SAS/C Release 
 #              and Debug builds. The is used to generate the actual
 #              build makefile.
 # Changes:     Initial version
 #
 # Copyright 2026 Aidan Holmes
 #
 # Licensed under the Apache License, Version 2.0 (the "License");
 # you may not use this file except in compliance with the License.
 # You may obtain a copy of the License at
 #
 #     http://www.apache.org/licenses/LICENSE-2.0
 #
 # Unless required by applicable law or agreed to in writing, software
 # distributed under the License is distributed on an "AS IS" BASIS,
 # WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 # See the License for the specific language governing permissions and
 # limitations under the License.
 
SRC = /Src
BIN = Bin
OBJ = Objs

BUILD = Release
AMINETNAME = miniDB
DEVICENAME = minidb
LIBNAME = $(DEVICENAME).lib

LIBDEVNAME = $(DEVICENAME).library

# LIBCODE is not used to build as no globals used and stdio unused
EXTRA_H = IncludeDirectory=/$(AMINETNAME)/Include IncludeDirectory=/$(AMINETNAME)/Include/C
DEFSTD = math=standard DEFINE=MDB_USE_AMIGAIO DEFINE=__NOLIBBASE__ DEFINE=AS_LIBRARY DEFINE=LIBDEVMAJOR=$(LIBDEVMAJOR) DEFINE=LIBDEVMINOR=$(LIBDEVMINOR) DEFINE=LIBDEVDATE=$(LIBDEVDATE) DEFINE=LIBDEVNAME=$(LIBDEVNAME)

OBJS= $(OBJ)/mdb_lib.o $(OBJ)/bt.o $(OBJ)/mdb_func.o $(OBJ)/atof.o
LIBOBJS = $(OBJ)/libdev.o $(OBJ)/minidblib.o

# Enable for non-debug and optimised code
SCOPTS = nocheckabort NOSTACKCHECK OPTIMIZE Optimizerinline OptimizerComplexity=30 OptimizerGlobal OptimizerDepth=6 OptimizerLoop OptimizerTime OptimizerSchedule OptimizerPeephole IGNORE=193 IncludeDirectory=//NDK3.2R4/Include_H
all: dirs $(BIN)/$(LIBNAME) $(BIN)/$(LIBDEVNAME) $(BIN)/mdb $(BIN)/mdbfilter $(BIN)/mdb2xml $(BIN)/mdb2json

dirs:
	- makedir $(BIN)
	- makedir $(OBJ)

clean:
	- delete $(OBJ)/\#?.o $(OBJ)/\#?.asm $(BIN)/\#?.lnk $(BIN)/\#?.info $(BIN)/\#?.map $(BIN)/\#?.gst $(BIN)/$(LIBNAME) $(BIN)/$(LIBDEVNAME) $(BIN)/mdb $(BIN)/mdbfilter $(BIN)/mdb2xml $(BIN)/mdb2json

lib: $(BIN)/$(LIBDEVNAME) $(BIN)/mdb
	- copy $(BIN)/$(LIBDEVNAME) /$(AMINETNAME)/$(LIBDEVNAME)
	- copy $(BIN)/mdb /$(AMINETNAME)/mdb
	- copy $(SRC)/libtypes.h /$(AMINETNAME)/Include/$(DEVICENAME)/

$(BIN)/mdb: $(BIN)/$(LIBNAME) $(OBJ)/mdb.o
	sc link to $@ $(OBJ)/mdb.o library=$(BIN)/$(LIBNAME) math=standard
	
$(BIN)/mdbfilter: $(BIN)/$(LIBNAME) $(OBJ)/mdbfilter.o
	sc link to $@ $(OBJ)/mdbfilter.o library=$(BIN)/$(LIBNAME) math=standard
	
$(BIN)/mdb2xml: $(BIN)/$(LIBNAME) $(OBJ)/mdb2xml.o
	sc link to $@ $(OBJ)/mdb2xml.o library=$(BIN)/$(LIBNAME) math=standard

$(BIN)/mdb2json: $(BIN)/$(LIBNAME) $(OBJ)/mdb2json.o
	sc link to $@ $(OBJ)/mdb2json.o library=$(BIN)/$(LIBNAME) math=standard

$(BIN)/$(LIBDEVNAME): $(BIN)/$(LIBNAME) $(LIBOBJS)
	sc link to $@ $(LIBOBJS) library=$(BIN)/$(LIBNAME) math=standard

$(BIN)/$(LIBNAME): $(OBJS)
	oml $(BIN)/$(LIBNAME) $(OBJS) 
	
.c.o:
	sc $(SCOPTS) $(DEFSTD) $(EXTRA_H) $? ObjectName=$(OBJ)/

$(OBJ)/mdb_lib.o: $(SRC)/mdb_lib.c 
$(OBJ)/bt.o: $(SRC)/bt.c 
$(OBJ)/mdb_func.o: $(SRC)/mdb_func.c 
$(OBJ)/mdb.o: $(SRC)/mdb.c
$(OBJ)/mdbfilter.o: $(SRC)/mdbfilter.c 
$(OBJ)/mdb2xml.o: $(SRC)/mdb2xml.c 
$(OBJ)/mdb2json.o: $(SRC)/mdb2json.c
$(OBJ)/atof.o: $(SRC)/atof.c
$(OBJ)/libdev.o: $(SRC)/libdev.c
$(OBJ)/minidblib.o: $(SRC)/minidblib.c
