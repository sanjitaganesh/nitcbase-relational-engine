#include "AttrCacheTable.h"
#include "RelCacheTable.h"
#include <cstring>

AttrCacheEntry* AttrCacheTable::attrCache[MAX_OPEN];

/*
  Returns the attribute with name `attrName` for the relation corresponding to relId
  NOTE: caller must allocate memory for `*attrCatBuf`
*/
int AttrCacheTable::getAttrCatEntry(int relId,
                                    char attrName[ATTR_SIZE],
                                    AttrCatEntry* attrCatBuf) {

    // validate relId
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // check relation is open
    RelCatEntry relCat;
    if (RelCacheTable::getRelCatEntry(relId, &relCat) != SUCCESS) {
        return E_RELNOTOPEN;
    }

    // traverse linked list of attributes for this relation
    AttrCacheEntry* entry = attrCache[relId];
    while (entry != nullptr) {
        if (strcmp(entry->attrCatEntry.attrName, attrName) == 0) {
            *attrCatBuf = entry->attrCatEntry;
            return SUCCESS;
        }
        entry = entry->next;
    }

    // attribute not found
    return E_ATTRNOTEXIST;
}

/*
  Returns the attrOffset-th attribute for the relation corresponding to relId
  NOTE: caller must allocate memory for `*attrCatBuf`
*/
int AttrCacheTable::getAttrCatEntry(int relId,
                                    int attrOffset,
                                    AttrCatEntry* attrCatBuf) {

    // validate relId
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // check relation is open
    RelCatEntry relCat;
    if (RelCacheTable::getRelCatEntry(relId, &relCat) != SUCCESS) {
        return E_RELNOTOPEN;
    }

    // traverse linked list
    AttrCacheEntry* entry = attrCache[relId];
    while (entry != nullptr) {
        if (entry->attrCatEntry.offset == attrOffset) {
            *attrCatBuf = entry->attrCatEntry;
            return SUCCESS;
        }
        entry = entry->next;
    }

    // no attribute at this offset
    return E_ATTRNOTEXIST;
}

/*
  Converts an attribute catalog record (Attribute[]) to AttrCatEntry
*/
void AttrCacheTable::recordToAttrCatEntry(
        union Attribute record[ATTRCAT_NO_ATTRS],
        AttrCatEntry* attrCatEntry) {

    strcpy(attrCatEntry->relName,
           record[ATTRCAT_REL_NAME_INDEX].sVal);

    strcpy(attrCatEntry->attrName,
           record[ATTRCAT_ATTR_NAME_INDEX].sVal);

    attrCatEntry->offset =
        (int) record[ATTRCAT_OFFSET_INDEX].nVal;

    attrCatEntry->attrType =
        (int) record[ATTRCAT_ATTR_TYPE_INDEX].nVal;
}