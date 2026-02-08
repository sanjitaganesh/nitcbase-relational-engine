#include "OpenRelTable.h"
#include <cstdlib>
#include <cstring>
#define STUDENTS_RELID 2
#include "../Buffer/BlockBuffer.h"
#include "RelCacheTable.h"
#include "AttrCacheTable.h"
#include "../BlockAccess/BlockAccess.h"

OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];
OpenRelTable::OpenRelTable(){
    for(int i=0;i<MAX_OPEN;i++){
        RelCacheTable::relCache[i]=nullptr;
        AttrCacheTable::attrCache[i]=nullptr;
        tableMetaInfo[i].free=true;
    }
    // OPEN RELATIONCAT

    RecBuffer relCatBlock(RELCAT_BLOCK);
    Attribute relCatRec[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(relCatRec,RELCAT_SLOTNUM_FOR_RELCAT);
    RelCacheEntry relCatEntry;
    RelCacheTable::recordToRelCatEntry(relCatRec,&relCatEntry.relCatEntry);
    relCatEntry.recId={RELCAT_BLOCK,RELCAT_SLOTNUM_FOR_RELCAT};
    RelCacheTable::relCache[RELCAT_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
    *RelCacheTable::relCache[RELCAT_RELID]=relCatEntry;

    // OPEN ATTRIBUTECAT

    Attribute attrCatRelRec[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(attrCatRelRec,RELCAT_SLOTNUM_FOR_ATTRCAT);
    RelCacheEntry attrCatRelEntry;
    RelCacheTable::recordToRelCatEntry(attrCatRelRec,&attrCatRelEntry.relCatEntry);
    attrCatRelEntry.recId={RELCAT_BLOCK,RELCAT_SLOTNUM_FOR_ATTRCAT};
    RelCacheTable::relCache[ATTRCAT_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
    *RelCacheTable::relCache[ATTRCAT_RELID]=attrCatRelEntry;

    // LOAD ATTRIBUTES OF RELATIONCAT

    RecBuffer attrCatBlock(ATTRCAT_BLOCK);
    AttrCacheEntry *head=nullptr,*prev=nullptr;
    for(int i=0;i<RELCAT_NO_ATTRS;i++){
        Attribute rec[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(rec,i);
        AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
        node->recId={ATTRCAT_BLOCK,i};
        node->next=nullptr;
        if(!head)head=node;
        else prev->next=node;
        prev=node;
    }
    AttrCacheTable::attrCache[RELCAT_RELID]=head;

    // LOAD ATTRIBUTES OF ATTRIBUTECAT

    head=prev=nullptr;
    for(int i=RELCAT_NO_ATTRS;i<RELCAT_NO_ATTRS+ATTRCAT_NO_ATTRS;i++){
        Attribute rec[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(rec,i);
        AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
        node->recId={ATTRCAT_BLOCK,i};
        node->next=nullptr;
        if(!head)head=node;
        else prev->next=node;
        prev=node;
    }
    AttrCacheTable::attrCache[ATTRCAT_RELID]=head;

    tableMetaInfo[RELCAT_RELID].free=false;
    strcpy(tableMetaInfo[RELCAT_RELID].relName,"RELATIONCAT");
    tableMetaInfo[ATTRCAT_RELID].free=false;
    strcpy(tableMetaInfo[ATTRCAT_RELID].relName,"ATTRIBUTECAT");  
}

OpenRelTable::~OpenRelTable() {
    // Close all open relations from 2 to MAX_OPEN-1
    for (int i = 2; i < MAX_OPEN; i++) {
        if (RelCacheTable::relCache[i] != nullptr) {
            // close the relation using OpenRelTable::closeRel().
            OpenRelTable::closeRel(i);
        }
    }
    
    /**** Closing the catalog relations in the relation cache ****/
    
    //releasing the relation cache entry of the attribute catalog
    if (RelCacheTable::relCache[ATTRCAT_RELID]->dirty == true) {
        /* Get the Relation Catalog entry from RelCacheTable::relCache
        Then convert it to a record using RelCacheTable::relCatEntryToRecord(). */
        RelCatEntry relCatEntry = RelCacheTable::relCache[ATTRCAT_RELID]->relCatEntry;
        
        union Attribute record[RELCAT_NO_ATTRS];
        RelCacheTable::relCatEntryToRecord(&relCatEntry, record);
        
        RecId recId = RelCacheTable::relCache[ATTRCAT_RELID]->recId;
        
        // declaring an object of RecBuffer class to write back to the buffer
        RecBuffer relCatBlock(recId.block);
        
        // Write back to the buffer using relCatBlock.setRecord() with recId.slot
        relCatBlock.setRecord(record, recId.slot);
    }
    
    // free the memory dynamically allocated to this RelCacheEntry
    delete RelCacheTable::relCache[ATTRCAT_RELID];
    RelCacheTable::relCache[ATTRCAT_RELID] = nullptr;
    
    //releasing the relation cache entry of the relation catalog
    if (RelCacheTable::relCache[RELCAT_RELID]->dirty == true) {
        /* Get the Relation Catalog entry from RelCacheTable::relCache
        Then convert it to a record using RelCacheTable::relCatEntryToRecord(). */
        RelCatEntry relCatEntry = RelCacheTable::relCache[RELCAT_RELID]->relCatEntry;
        
        union Attribute record[RELCAT_NO_ATTRS];
        RelCacheTable::relCatEntryToRecord(&relCatEntry, record);
        
        RecId recId = RelCacheTable::relCache[RELCAT_RELID]->recId;
        
        // declaring an object of RecBuffer class to write back to the buffer
        RecBuffer relCatBlock(recId.block);
        
        // Write back to the buffer using relCatBlock.setRecord() with recId.slot
        relCatBlock.setRecord(record, recId.slot);
    }
    
    // free the memory dynamically allocated for this RelCacheEntry
    delete RelCacheTable::relCache[RELCAT_RELID];
    RelCacheTable::relCache[RELCAT_RELID] = nullptr;
    
    // free the memory allocated for the attribute cache entries of the
    // relation catalog and the attribute catalog
    if (AttrCacheTable::attrCache[RELCAT_RELID] != nullptr) {
        delete[] AttrCacheTable::attrCache[RELCAT_RELID];
        AttrCacheTable::attrCache[RELCAT_RELID] = nullptr;
    }
    
    if (AttrCacheTable::attrCache[ATTRCAT_RELID] != nullptr) {
        delete[] AttrCacheTable::attrCache[ATTRCAT_RELID];
        AttrCacheTable::attrCache[ATTRCAT_RELID] = nullptr;
    }
}

int OpenRelTable::getFreeOpenRelTableEntry(){
    for(int i=0;i<MAX_OPEN;i++){
        if(tableMetaInfo[i].free){
            return i;
        }
    }
    return E_CACHEFULL;
}
int OpenRelTable::getRelId(char relName[ATTR_SIZE]){
    for(int i=0;i<MAX_OPEN;i++){
        if(!tableMetaInfo[i].free && strcmp(tableMetaInfo[i].relName,relName)==0){
            return i;
        }
    }
    return E_RELNOTOPEN;
}

int OpenRelTable::openRel(char relName[ATTR_SIZE]){
     /************ Check if relation already open ************/
    int relId=getRelId(relName);
    if(relId>=0){
        return relId;
    }
     /************ Find a free slot in Open Relation Table ************/
    relId=OpenRelTable::getFreeOpenRelTableEntry();
    if(relId<0){
        return E_CACHEFULL;
    }
    /****** Setting up Relation Cache entry for the relation ******/
    // search for the entry with relation name, relName, 
	// in the Relation Catalog using BlockAccess::linearSearch().
    //* Care should be taken to reset the searchIndex of the relation RELCAT_RELID
    //* before calling linearSearch().

  	// relcatRecId stores the rec-id of the relation `relName` in the Relation Catalog
    Attribute attrVal;
    strcpy(attrVal.sVal,relName);
    RelCacheTable::resetSearchIndex(RELCAT_RELID);
    RecId relcatRecId=BlockAccess::linearSearch(RELCAT_RELID,(char*)RELCAT_ATTR_RELNAME,attrVal,EQ);
    if(relcatRecId.block==-1 and relcatRecId.slot==-1){
        return E_RELNOTEXIST;
    }
    // TODO: read the record entry corresponding to relcatRecId and create a relCacheEntry
	// TODO: on it using RecBuffer::getRecord() and RelCacheTable::recordToRelCatEntry().
    RecBuffer relCatBlock(relcatRecId.block);
    Attribute relCatRecord[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(relCatRecord,relcatRecId.slot);
    RelCacheEntry *relCacheEntry=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
    RelCacheTable::recordToRelCatEntry(relCatRecord,&(relCacheEntry->relCatEntry));
    relCacheEntry->recId=relcatRecId;
    
    RelCacheTable::relCache[relId]=relCacheEntry;

    /****** Setting up Attribute Cache entry for the relation ******/

	/*iterate over all the entries in the Attribute Catalog corresponding to each
	attribute of the relation relName by multiple calls of BlockAccess::linearSearch()
	care should be taken to reset the searchIndex of the relation, ATTRCAT_RELID,
	corresponding to Attribute Catalog before the first call to linearSearch().*/
	// {
	// 	let attrcatRecId store a valid record id an entry of the relation, relName,
	// 	in the Attribute Catalog.
	// 	RecId attrcatRecId;

	// 	read the record entry corresponding to attrcatRecId and create an
	// 	Attribute Cache entry on it using RecBuffer::getRecord() and
	// 	AttrCacheTable::recordToAttrCatEntry().
	// 	update the recId field of this Attribute Cache entry to attrcatRecId.
	// 	add the Attribute Cache entry to the linked list of listHead.
	// NOTE: make sure to allocate memory for the AttrCacheEntry using malloc()
	// }

    AttrCacheEntry *listhead=nullptr;
    AttrCacheEntry *tail=nullptr;
    /* iterate over all the entries in the Attribute Catalog corresponding
       to each attribute of the relation relName by multiple calls of
       BlockAccess::linearSearch().
       Care should be taken to reset the searchIndex of the relation
       ATTRCAT_RELID before the first call to linearSearch(). */
        RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
    while(true){
        RecId attrcatRecId=BlockAccess::linearSearch(ATTRCAT_RELID,(char*)ATTRCAT_ATTR_RELNAME,attrVal,EQ);
        if(attrcatRecId.block==-1 and attrcatRecId.slot==-1){
            break;
        }
        RecBuffer attrCatBlock(attrcatRecId.block);
        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(attrCatRecord,attrcatRecId.slot);
        AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(attrCatRecord,&(node->attrCatEntry));
        node->recId=attrcatRecId;
        node->next=nullptr;
        if(listhead==nullptr){
            listhead=tail=node;
        }
        else{
            tail->next=node;
            tail=node;
        }
    }
    AttrCacheTable::attrCache[relId]=listhead;
    
    /****** Setting up metadata in the Open Relation Table for the relation******/

	// update the relIdth entry of the tableMetaInfo with free as false and
	// relName as the input.
    tableMetaInfo[relId].free=false;
    strcpy(tableMetaInfo[relId].relName,relName);
    return relId;
}

int OpenRelTable::closeRel(int relId) {
  if (relId < 2 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }
  
  if (RelCacheTable::relCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }
  
  /****** Releasing the Relation Cache entry of the relation ******/
  if (RelCacheTable::relCache[relId]->dirty == true)
  {
    RelCatEntry relCatEntry = RelCacheTable::relCache[relId]->relCatEntry;
    
    union Attribute record[RELCAT_NO_ATTRS];
    RelCacheTable::relCatEntryToRecord(&relCatEntry, record);
    
    RecId recId = RelCacheTable::relCache[relId]->recId;
    
    RecBuffer relCatBlock(recId.block);
    relCatBlock.setRecord(record, recId.slot);
  }
  
  /****** Releasing the Attribute Cache entry of the relation ******/
  // FREE THE LINKED LIST PROPERLY
  AttrCacheEntry *current = AttrCacheTable::attrCache[relId];
  while (current != nullptr) {
    AttrCacheEntry *next = current->next;
    free(current);  // Use free() because you used malloc()
    current = next;
  }
  AttrCacheTable::attrCache[relId] = nullptr;
  
  /****** Set the Open Relation Table entry of the relation as free ******/
  free(RelCacheTable::relCache[relId]);  // Use free() because you used malloc()
  RelCacheTable::relCache[relId] = nullptr;
  
  // Mark the table entry as free
  tableMetaInfo[relId].free = true;
  
  return SUCCESS;
}