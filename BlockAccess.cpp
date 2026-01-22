#include "BlockAccess.h"

#include <cstring>

RecId BlockAccess::linearSearch(int relId, char attrName[ATTR_SIZE], union Attribute attrVal, int op) {
    // get the previous search index of the relation relId from the relation cache
    RecId prevRecId;
    // (use RelCacheTable::getSearchIndex() function)
    int ret= RelCacheTable:: getSearchIndex(relId, &prevRecId);
    if(ret!=SUCCESS){
        return {-1,-1};
    }

    // let block and slot denote the record id of the record being currently checked
    int block,slot;

    // if the current search index record is invalid(i.e. both block and slot = -1)
    if (prevRecId.block == -1 && prevRecId.slot == -1)
    {
        // (no hits from previous search; search should start from the
        // first record itself)
        RelCatEntry relCat;

        // get the first record block of the relation from the relation cache
        // (use RelCacheTable::getRelCatEntry() function of Cache Layer)
        ret=RelCacheTable::getRelCatEntry(relId,&relCat);
        if(ret!=SUCCESS){
            return {-1,-1};
        }

        // block = first record block of the relation
        block=relCat.firstBlk;
        // slot = 0
        slot=0;
    }
    else
    {
        // (there is a hit from previous search; search should start from
        // the record next to the search index record)

        // block = search index's block
        block=prevRecId.block;
        // slot = search index's slot + 1
        slot=prevRecId.slot+1;
    }

    /* The following code searches for the next record in the relation
       that satisfies the given condition
       We start from the record id (block, slot) and iterate over the remaining
       records of the relation
    */

     AttrCatEntry attrCat;
        ret = AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCat);
        if (ret != SUCCESS) {
            return {-1, -1};
        }
    
    while (block != -1)
    {
        /* create a RecBuffer object for block (use RecBuffer Constructor for
           existing block) */
        RecBuffer recBuf(block);
        HeadInfo head;
        recBuf.getHeader(&head);

        // get the record with id (block, slot) using RecBuffer::getRecord()
        

        // get header of the block using RecBuffer::getHeader() function
        // get slot map of the block using RecBuffer::getSlotMap() function
        unsigned char slotMap[head.numSlots];
        recBuf.getSlotMap(slotMap);

        // if slot >= the number of slots per block(i.e. no more slots in this block)
        if(slot>=head.numSlots)
        {
            // update block = right block of block
            block=head.rblock;
            // update slot = 0
            slot=0;
            continue;  // continue to the beginning of this while loop
        }

        // if slot is free skip the loop
        if(slotMap[slot]==SLOT_UNOCCUPIED)
        // (i.e. check if slot'th entry in slot map of block contains SLOT_UNOCCUPIED)
        {
            slot++;
            // increment slot and continue to the next record slot
            continue;
        }

        // compare record's attribute value to the the given attrVal as below:
        /*
            firstly get the attribute offset for the attrName attribute
            from the attribute cache entry of the relation using
            AttrCacheTable::getAttrCatEntry()
        */
        Attribute record[head.numAttrs];
        recBuf.getRecord(record, slot);
       
        /* use the attribute offset to get the value of the attribute from
           current record */
        int offset=attrCat.offset;
        
        int cmpVal=compareAttrs(record[offset],attrVal,attrCat.attrType);
        if(
            (op==NE&&cmpVal!=0)||
            (op==EQ&&cmpVal==0)||
            (op==GT&&cmpVal>0)||
            (op==GE&&cmpVal>=0)||
            (op==LT&&cmpVal<0)||
            (op==LE&&cmpVal<=0)
        ){
            RecId newIndex={block,slot};
            RelCacheTable::setSearchIndex(relId,&newIndex);
            return newIndex;
        }
        slot++;
        }
        return {-1,-1};
}