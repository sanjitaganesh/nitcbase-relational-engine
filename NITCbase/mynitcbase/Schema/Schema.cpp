#include "Schema.h"

#include <cmath>
#include <cstring>

inline bool operator == (RecId lhs, RecId rhs) {
	return (lhs.block == rhs.block && lhs.slot == rhs.slot);
}

inline bool operator != (RecId lhs, RecId rhs) {
	return !(lhs == rhs);
}

int Schema::openRel(char relName[ATTR_SIZE])
{
	int ret = OpenRelTable::openRel(relName);

	// the OpenRelTable::openRel() function returns the rel-id if successful
	// a valid rel-id will be within the range 0 <= relId < MAX_OPEN and any
	// error codes will be negative
	if (ret >= 0)
		return SUCCESS;

	// otherwise it returns an error message
	return ret;
}

int Schema::closeRel(char relName[ATTR_SIZE])
{
	if (strcmp(relName, RELCAT_RELNAME) == 0 || strcmp(relName, ATTRCAT_RELNAME) == 0)
		return E_NOTPERMITTED;

	// this function returns the rel-id of a relation if it is open or
	// E_RELNOTOPEN if it is not. we will implement this later.
	int relId = OpenRelTable::getRelId(relName);

	if (relId == E_RELNOTOPEN)
		return E_RELNOTOPEN;

	return OpenRelTable::closeRel(relId);
}

int Schema::renameRel(char oldRelName[ATTR_SIZE], char newRelName[ATTR_SIZE]) {
    //! if the oldRelName or newRelName is either Relation Catalog or Attribute Catalog,
	if (strcmp(oldRelName, RELCAT_RELNAME) == 0 || strcmp(oldRelName, ATTRCAT_RELNAME) == 0)
		return E_NOTPERMITTED;

	if (strcmp(newRelName, RELCAT_RELNAME) == 0 || strcmp(newRelName, ATTRCAT_RELNAME) == 0)
		return E_NOTPERMITTED;

    //! if the relation is open
	int relId = OpenRelTable::getRelId(oldRelName);
	if (relId != E_RELNOTOPEN)
       return E_RELOPEN;

    // retVal = BlockAccess::renameRelation(oldRelName, newRelName);
    // return retVal
	return BlockAccess::renameRelation(oldRelName, newRelName);
}

int Schema::renameAttr(char *relName, char *oldAttrName, char *newAttrName) {
    //! if the relName is either Relation Catalog or Attribute Catalog,
	if (strcmp(relName, RELCAT_RELNAME) == 0 || strcmp(relName, ATTRCAT_RELNAME) == 0)
		return E_NOTPERMITTED;

    //! if the relation is open
	int relId = OpenRelTable::getRelId(relName);
	if (relId != E_RELNOTOPEN)
           return E_RELOPEN;
        

    // Call BlockAccess::renameAttribute with appropriate arguments.
    // return the value returned by the above renameAttribute() call
	return BlockAccess::renameAttribute(relName, oldAttrName, newAttrName);
}

int Schema::createRel(char relName[], int nAttrs, 
                      char attrs[][ATTR_SIZE], int attrtype[]) {

    // Convert relation name into Attribute type (required for linearSearch)
    Attribute relNameAsAttribute;
    strcpy((char *)relNameAsAttribute.sVal, (const char *)relName);

    // Variable to store record id returned by search
    RecId targetRelId;

    // Reset search index before performing linear search
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    // Search Relation Catalog for relation with same name
    targetRelId = BlockAccess::linearSearch(
                        RELCAT_RELID, 
                        "RelName", 
                        relNameAsAttribute, 
                        EQ);

    // If relation already exists, return error
    if (targetRelId != RecId{-1, -1})
        return E_RELEXIST;

    // Check for duplicate attribute names
    for (int i = 0; i < nAttrs - 1; i++) {
        for (int j = i + 1; j < nAttrs; j++) {
            if (strcmp(attrs[i], attrs[j]) == 0)
                return E_DUPLICATEATTR;
        }
    }

    // Create record for Relation Catalog entry
    Attribute relCatRecord[RELCAT_NO_ATTRS];

    // Fill Relation Catalog fields

    // Store relation name
    strcpy(relCatRecord[RELCAT_REL_NAME_INDEX].sVal, relName);

    // Store number of attributes
    relCatRecord[RELCAT_NO_ATTRIBUTES_INDEX].nVal = nAttrs;

    // Initially number of records = 0
    relCatRecord[RELCAT_NO_RECORDS_INDEX].nVal = 0;

    // No data blocks yet
    relCatRecord[RELCAT_FIRST_BLOCK_INDEX].nVal = -1;
    relCatRecord[RELCAT_LAST_BLOCK_INDEX].nVal  = -1;

    // Calculate number of slots per block
    // Formula: floor(BlockSize / RecordSize)
    relCatRecord[RELCAT_NO_SLOTS_PER_BLOCK_INDEX].nVal =
        floor((2016 * 1.00) / (16 * nAttrs + 1)); //16*nattrs=slots 1=slotmap

    // Insert relation metadata into Relation Catalog
    int retVal = BlockAccess::insert(RELCAT_RELID, relCatRecord);

    // If insertion fails (e.g., disk full), return error
    if (retVal != SUCCESS)
        return retVal;

    // For each attribute, insert entry into Attribute Catalog
    for (int attrIndex = 0; attrIndex < nAttrs; attrIndex++) {

        // Create record for Attribute Catalog entry
        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

        // Fill Attribute Catalog fields

        // Relation name
        strcpy(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, relName);

        // Attribute name
        strcpy(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, 
               attrs[attrIndex]);

        // Attribute type
        attrCatRecord[ATTRCAT_ATTR_TYPE_INDEX].nVal = 
            attrtype[attrIndex];

        // Primary key flag (initially -1)
        attrCatRecord[ATTRCAT_PRIMARY_FLAG_INDEX].nVal = -1;

        // Root block for index (initially -1)
        attrCatRecord[ATTRCAT_ROOT_BLOCK_INDEX].nVal = -1;

        // Offset of attribute in record
        attrCatRecord[ATTRCAT_OFFSET_INDEX].nVal = attrIndex;

        // Insert attribute metadata into Attribute Catalog
        retVal = BlockAccess::insert(ATTRCAT_RELID, attrCatRecord);

        // If insertion fails:
        // Delete previously created relation (rollback)
        // Return disk full error
        if (retVal != SUCCESS) {
            Schema::deleteRel(relName);
            return E_DISKFULL;
        }
    }

    // If everything successful
    return SUCCESS;
}

int Schema::deleteRel(char *relName) {

    // Do not allow deletion of system catalogs
    if (strcmp(relName, RELCAT_RELNAME) == 0 ||
        strcmp(relName, ATTRCAT_RELNAME) == 0)
        return E_NOTPERMITTED;

    // Get relation id from Open Relation Table
    int relId = OpenRelTable::getRelId(relName);

    // If relation is currently open, cannot delete
    if (relId >= 0 && relId < MAX_OPEN)
        return E_RELOPEN;

    // Call physical layer to delete relation and its metadata
    int retVal = BlockAccess::deleteRelation(relName);

    // Return status from deleteRelation()
    return retVal;
}