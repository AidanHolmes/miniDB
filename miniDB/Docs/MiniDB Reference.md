# MiniDB.library API Reference

Base is **MiniDBBase**.

See Include/minidb/libtypes.h for error codes and callback typedef

## MDBOpenDB
Opens the file on disk and caches in the library.
### Params
- dbname: null terminated full path and database name (excluding .dat extension)
        Max length of 216 characters supported.
### Returns
MDB_RETURN_OK on success, otherwise database cannot be opened.
### Notes
Whilst this opens the file and can be used to confirm the DB is present on the OS,
this isn't necessary to call the other APIs as all calls will open the DB.

## MDBCloseDB
Removes a reference to the database in the library. Will only remove if all references
are closed
### Params
- dbname: full path to database (minus .dat extension) 
### Returns 
MDB_RETURN_OK on success, otherwise database doesn't exist or other issue

## MDBSetCallback
All returns are sent via the callback function. This facilitates multiple rows
to be returned from one API call. 
### Params
- fn: callback function 
- ctx: pointer to any data that needs to be returned in the callback. Can be NULL
### Returns
TRUE on success
### Notes
Set SaveDS or call parameters to restore A4 for the callback function. 

## MDBGetRecordSize
Get the size of a record in bytes from this function. Use the size to allocate
buffers to store results. 
### Params
- dbname: full path to database (minus .dat extension) 
### Returns
Size of record in bytes. 

## MDBCreate
Creates but doesn't open a database. 
### Params
- dbname: full path to database (minus .dat extension) 
- data: specification of the database (see MDB documentation for examples)
### Returns
MDB_RETURN_OK on success, otherwise database could not be created

## MDBAdd
Add an entry to the database. Rows are added exactly like the MDB tool using
a single string with | separators for each field. 
### Params
- dbname: full path to database (minus .dat extension) 
- data: data row to add
### Returns
MDB_RETURN_OK on success.   
MDB_RETURN_DUP if the row couldn't be added due to unique index duplication
Any other return denotes an error, which could be IO related.
Callback receives a type 'a' call with the record added

## MDBUpdate
Update an existing record in the database
### Params
- dbname: full path to database (minus .dat extension) 
- idx: index used to replace record. This equates to the database spec used to 
     create the database
- key: text string version of the key to use for replacement
- blank: single character used to represent a non-specified entry in the update string
- data: the update string. Entries look like the add format with | separators
### Returns 
MDB_RETURN_OK on success or MDB_RETURN_DUP if a unique index clash discovered.  
Callback receives a type 'r' call with the record to be updated with a following
call with type 'u' showing the replaced content.
### Notes
Non-unique indexes will replace one instance but not predicable which will be 
replaced and results will be unclear. Use unique indexed values for predictable
results.

## MDBDelete
Delete a record using unique index ID
### Params
- dbname: full path to database (minus .dat extension)
- idx: index used to delete the record. This equates to the database spec used 
     when creating the database
- key: text string version of the key to use for replacement
### Returns 
MDB_RETURN_OK on success, otherwise entry could not be deleted.  
Callback receives a type 'r' call with the record to be removed.
### Notes
May be unpredictable if index isn't unique.  
Marks the record as D in the dat file.

## MDBFind
Single record find functionality
### Params
- dbname: full path to database (minus .dat extension)
- idx: index ID (starting from 1). Refers to DB spec
- key: text string version of the key to use
### Returns
MDB_RETURN_OK on success, otherwise entry could not be found

## MDBSearch
Just like find but supports multiple row returns
### Params
- dbname: full path to database (minus .dat extension)
- idx: index ID (starting from 1). Refers to DB spec
- key: text string version of the key
- rows: max rows to return. Can be negative to return previous rows
### Returns 
MDB_RETURN_OK on success, otherwise entry could not be found or error.  
Callback receives a type 'r' call with the record found from search.

## MDBGetRecord
Get a record using the absolute record number (not index) from the database.
Record numbers are unique in the database and therefore one record is always
returned.
### Params
- dbname: full path to database (minus .dat extension)
- id: database record number (starting from 1)
### Returns
MDB_RETURN_OK on success, otherwise entry could not be found or error.  
Callback receives a type 'r' call with the record found.
### Notes
The record number returned by the callback can be used with this call
to fetch the same record again (assuming no changes were made since)

## MDBNext
Used to iterate through indexed records. Supports unique and non-unique
### Params
- dbname: full path to database (minus .dat extension)
- idx: index ID (starting from 1). Refers to DB spec
- key: text string version of the key to use
- recordID: unique record row to start the iteration from
- rows: number of rows to return
### Returns
MDB_RETURN_OK on success, otherwise entry could not be found or error.  
Callback receives a type 'r' call with the records found.
### Notes
This is useful for non-unique index iterations where the key alone is not 
enough to provide a start point. 
Returns the next record after the set parameters (not the record identified 
in recordID)

## MDBPrev
Used to iterate backwards through indexed records. Supports unique and non-unique
### Params
- dbname: full path to database (minus .dat extension)
- idx: index ID (starting from 1). Refers to DB spec
- key: text string version of the key to use
- recordID: unique record row to start the iteration from
- rows: number of rows to return
### Returns
MDB_RETURN_OK on success, otherwise entry could not be found or error.  
Callback receives a type 'r' call with the records found.
### Notes
This is useful for non-unique index iterations where the key alone is not 
enough to provide a start point. 
Returns the previous record after the set parameters (not the record 
identified in recordID)

## MDBCreateDB
Create or open a database. This call can be used as a general, open if exists
or create if it doesn't, routine.
### Params
- dbname: full path to database (minus .dat extension) 
- data: specification of the database (see MDB documentation for examples)
### Returns
MDB_RETURN_OK on success, otherwise database could not be created

## MDBGetMemUse
Utility function to get an idea of memory allocated for database use.
Memory is allocated based on size of each record and for index caches.
A database is opened once and shared for all callers to the library.
### Params
- dbname: full path to database (minus .dat extension) 
### Returns
Memory allocated in bytes.
### Notes
This doesn't include all memory allocated on the stack or for data used 
in general by the library to operate (which is always fixed in size)
