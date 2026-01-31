#include "OpenRelTable.h"
#include "RelCacheTable.h"
#include "AttrCacheTable.h"
#include "BlockAccess/BlockAccess.h"
#include <cstring>
#include <cstdlib>

/*
 Constructor:
 Initializes caches and preloads RELATIONCAT and ATTRIBUTECAT
*/
OpenRelTable::OpenRelTable() {

  for (int i = 0; i < MAX_OPEN; i++) {
    RelCacheTable::relCache[i] = nullptr;
    AttrCacheTable::attrCache[i] = nullptr;
  }

  /* ---------- Load RELATIONCAT ---------- */
  RecBuffer relCatBuf(RELCAT_BLOCK);

  Attribute relRec[RELCAT_NO_ATTRS];
  relCatBuf.getRecord(relRec, RELCAT_SLOTNUM_FOR_RELCAT);

  RelCacheEntry *relCatEntry =
      (RelCacheEntry *)malloc(sizeof(RelCacheEntry));
  if (!relCatEntry) return;

  RelCacheTable::recordToRelCatEntry(
      relRec, &relCatEntry->relCatEntry);

  relCatEntry->recId.block = RELCAT_BLOCK;
  relCatEntry->recId.slot  = RELCAT_SLOTNUM_FOR_RELCAT;

  RelCacheTable::relCache[RELCAT_RELID] = relCatEntry;

  /* ---------- Load ATTRIBUTECAT ---------- */
  relCatBuf.getRecord(relRec, RELCAT_SLOTNUM_FOR_ATTRCAT);

  RelCacheEntry *attrCatEntry =
      (RelCacheEntry *)malloc(sizeof(RelCacheEntry));
  if (!attrCatEntry) return;

  RelCacheTable::recordToRelCatEntry(
      relRec, &attrCatEntry->relCatEntry);

  attrCatEntry->recId.block = RELCAT_BLOCK;
  attrCatEntry->recId.slot  = RELCAT_SLOTNUM_FOR_ATTRCAT;

  RelCacheTable::relCache[ATTRCAT_RELID] = attrCatEntry;

  /* ---------- Attribute cache for RELATIONCAT ---------- */
  RecBuffer attrBuf(ATTRCAT_BLOCK);
  HeadInfo h;
  attrBuf.getHeader(&h);

  AttrCacheEntry *relHead = nullptr, *relPrev = nullptr;
  AttrCacheEntry *attrHead = nullptr, *attrPrev = nullptr;

  for (int i = 0; i < h.numSlots; i++) {

    Attribute a[ATTRCAT_NO_ATTRS];
    attrBuf.getRecord(a, i);

    /* RELATIONCAT attributes */
    if (strcmp(a[ATTRCAT_REL_NAME_INDEX].sVal,
               RELCAT_RELNAME) == 0) {

      AttrCacheEntry *e =
          (AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
      if (!e) continue;

      AttrCacheTable::recordToAttrCatEntry(
          a, &e->attrCatEntry);

      e->recId.block = ATTRCAT_BLOCK;
      e->recId.slot  = i;
      e->next = nullptr;

      if (!relHead) relHead = e;
      else relPrev->next = e;

      relPrev = e;
    }

    /* ATTRIBUTECAT attributes */
    if (strcmp(a[ATTRCAT_REL_NAME_INDEX].sVal,
               ATTRCAT_RELNAME) == 0) {

      AttrCacheEntry *e =
          (AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
      if (!e) continue;

      AttrCacheTable::recordToAttrCatEntry(
          a, &e->attrCatEntry);

      e->recId.block = ATTRCAT_BLOCK;
      e->recId.slot  = i;
      e->next = nullptr;

      if (!attrHead) attrHead = e;
      else attrPrev->next = e;

      attrPrev = e;
    }
  }

  AttrCacheTable::attrCache[RELCAT_RELID]  = relHead;
  AttrCacheTable::attrCache[ATTRCAT_RELID] = attrHead;
}

/*
 Destructor:
 Frees all cache memory
*/
OpenRelTable::~OpenRelTable() {

  for (int i = 0; i < MAX_OPEN; i++) {

    if (RelCacheTable::relCache[i]) {
      free(RelCacheTable::relCache[i]);
      RelCacheTable::relCache[i] = nullptr;
    }

    AttrCacheEntry *cur = AttrCacheTable::attrCache[i];
    while (cur) {
      AttrCacheEntry *n = cur->next;
      free(cur);
      cur = n;
    }
    AttrCacheTable::attrCache[i] = nullptr;
  }
}

/*
 Returns relId if open, else E_RELNOTOPEN
*/
int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {

  for (int i = 0; i < MAX_OPEN; i++) {
    if (RelCacheTable::relCache[i] &&
        strcmp(RelCacheTable::relCache[i]->relCatEntry.relName,
               relName) == 0) {
      return i;
    }
  }
  return E_RELNOTOPEN;
}

/*
 Opens any relation dynamically
*/
int OpenRelTable::openRel(char relName[ATTR_SIZE]) {
  //check if relation already open
  int existing = getRelId(relName);
  if (existing >= 0)
    return existing;

  //find free slot in open table relation
  int relId = -1;
  for (int i = 0; i < MAX_OPEN; i++) {
    if (!RelCacheTable::relCache[i]) {
      relId = i;
      break;
    }
  }

  if (relId == -1)
    return E_CACHEFULL;

  RecBuffer relBuf(RELCAT_BLOCK);
  HeadInfo h;
  relBuf.getHeader(&h);

  RelCacheEntry temp;
  bool found = false;

  for (int i = 0; i < h.numSlots; i++) {

    Attribute rec[RELCAT_NO_ATTRS];
    relBuf.getRecord(rec, i);

    if (strcmp(rec[RELCAT_REL_NAME_INDEX].sVal,
               relName) == 0) {

      RelCacheTable::recordToRelCatEntry(
          rec, &temp.relCatEntry);

      temp.recId.block = RELCAT_BLOCK;
      temp.recId.slot  = i;
      found = true;
      break;
    }
  }

  if (!found)
    return E_RELNOTEXIST;

  RelCacheTable::relCache[relId] =
      (RelCacheEntry *)malloc(sizeof(RelCacheEntry));
  if (!RelCacheTable::relCache[relId])
    return E_CACHEFULL;

  *(RelCacheTable::relCache[relId]) = temp;

  AttrCacheEntry *head = nullptr, *prev = nullptr;
  int block = ATTRCAT_BLOCK;

  while (block != -1) {

    RecBuffer buf(block);
    buf.getHeader(&h);

    for (int i = 0; i < h.numSlots; i++) {

      Attribute rec[ATTRCAT_NO_ATTRS];
      buf.getRecord(rec, i);

      if (strcmp(rec[ATTRCAT_REL_NAME_INDEX].sVal,
                 relName) == 0) {

        AttrCacheEntry *e =
            (AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
        if (!e) continue;

        AttrCacheTable::recordToAttrCatEntry(
            rec, &e->attrCatEntry);

        e->recId.block = block;
        e->recId.slot  = i;
        e->next = nullptr;

        if (!head) head = e;
        else prev->next = e;

        prev = e;
      }
    }
    block = h.rblock;
  }

  AttrCacheTable::attrCache[relId] = head;
  return relId;
}

/*
 Closes relation
*/
int OpenRelTable::closeRel(int relId) {

  if (relId < 0 || relId >= MAX_OPEN)
    return E_RELNOTOPEN;

  if (relId == RELCAT_RELID || relId == ATTRCAT_RELID)
    return E_NOTPERMITTED;

  if (!RelCacheTable::relCache[relId])
    return E_RELNOTOPEN;

  free(RelCacheTable::relCache[relId]);
  RelCacheTable::relCache[relId] = nullptr;

  AttrCacheEntry *cur = AttrCacheTable::attrCache[relId];
  while (cur) {
    AttrCacheEntry *n = cur->next;
    free(cur);
    cur = n;
  }
  AttrCacheTable::attrCache[relId] = nullptr;

  return SUCCESS;
}
