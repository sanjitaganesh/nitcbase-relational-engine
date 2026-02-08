#include "BlockBuffer.h"
#include <cstdlib>
#include <cstring>
#include <iostream>

/* ---------------- BlockBuffer ---------------- */

BlockBuffer::BlockBuffer(int blockNum) {
    this->blockNum = blockNum;
}

/* ---------------- RecBuffer ---------------- */

RecBuffer::RecBuffer(int blockNum)
    : BlockBuffer::BlockBuffer(blockNum) {}

// Add this default constructor
RecBuffer::RecBuffer() : BlockBuffer::BlockBuffer('R') {}
/*
Used to get the header of the block into the location pointed to by `head`
NOTE: caller allocates memory for `head`
*/
int BlockBuffer::getHeader(HeadInfo *head) {
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    /* Header layout (bytes):
       0  - 3  : blockType (ignored here)
       4  - 7  : pblock
       8  - 11 : lblock
       12 - 15 : rblock
       16 - 19 : numEntries
       20 - 23 : numAttrs
       24 - 27 : numSlots
    */

    memcpy(&head->pblock,     bufferPtr + 4,  4);
    memcpy(&head->lblock,     bufferPtr + 8,  4);
    memcpy(&head->rblock,     bufferPtr + 12, 4);
    memcpy(&head->numEntries, bufferPtr + 16, 4);
    memcpy(&head->numAttrs,   bufferPtr + 20, 4);
    memcpy(&head->numSlots,   bufferPtr + 24, 4);

    return SUCCESS;
}

int BlockBuffer::setHeader(struct HeadInfo *head) {
    unsigned char *bufferPtr;
    
    // Get the starting address of the buffer containing the block
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    
    // If loadBlockAndGetBufferPtr failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Cast bufferPtr to type HeadInfo*
    struct HeadInfo *bufferHeader = (struct HeadInfo *)bufferPtr;
    
    // Copy the fields of the HeadInfo pointed to by head to bufferHeader
    // (except reserved field)
    bufferHeader->blockType = head->blockType;
    bufferHeader->pblock = head->pblock;
    bufferHeader->lblock = head->lblock;
    bufferHeader->rblock = head->rblock;
    bufferHeader->numEntries = head->numEntries;
    bufferHeader->numAttrs = head->numAttrs;
    bufferHeader->numSlots = head->numSlots;
    
    // Update dirty bit
    ret = StaticBuffer::setDirtyBit(this->blockNum);
    
    // If setDirtyBit failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Return SUCCESS
    return SUCCESS;
}

int BlockBuffer::setBlockType(int blockType) {
    unsigned char *bufferPtr;
    
    // Get the starting address of the buffer containing the block
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    
    // If loadBlockAndGetBufferPtr failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Store the input block type in the first 4 bytes of the buffer
    // Cast bufferPtr to int32_t* and assign the blockType
    *((int32_t *)bufferPtr) = blockType;
    
    // Update the block allocation map manually
    int blockAllocMapBlock = this->blockNum / BLOCK_SIZE;
    int offset = this->blockNum % BLOCK_SIZE;
    StaticBuffer::blocks[blockAllocMapBlock][offset] = blockType;
    StaticBuffer::metainfo[blockAllocMapBlock].dirty = true;
    
    // Update dirty bit
    ret = StaticBuffer::setDirtyBit(this->blockNum);
    
    // If setDirtyBit failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Return SUCCESS
    return SUCCESS;
} 

int BlockBuffer::getFreeBlock(int blockType) {
    // Iterate through the block allocation map and find a free block
    int freeBlockNum = -1;
    
    for (int i = 0; i < DISK_BLOCKS; i++) {
        // Directly access the blockAllocMap from blocks
        int blockAllocMapBlock = i / BLOCK_SIZE;
        int offset = i % BLOCK_SIZE;
        int blockStatus = StaticBuffer::blocks[blockAllocMapBlock][offset];
        
        // Check if block is unused (free)
        if (blockStatus == UNUSED_BLK) {
            freeBlockNum = i;
            break;
        }
    }
    
    // If no block is free, return E_DISKFULL
    if (freeBlockNum == -1) {
        return E_DISKFULL;
    }
    
    // Set the object's blockNum to the block number of the free block
    this->blockNum = freeBlockNum;
    
    // Find a free buffer using StaticBuffer::getFreeBuffer()
    int ret = StaticBuffer::getFreeBuffer(freeBlockNum);
    
    // If getFreeBuffer failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Initialize the header of the block
    struct HeadInfo header;
    header.pblock = -1;
    header.lblock = -1;
    header.rblock = -1;
    header.numEntries = 0;
    header.numAttrs = 0;
    header.numSlots = 0;
    
    // Set the header using setHeader()
    ret = this->setHeader(&header);
    
    // If setHeader failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Update the block type of the block to the input block type
    ret = this->setBlockType(blockType);
    
    // If setBlockType failed, return the error code
    if (ret != SUCCESS) {
        return ret;
    }
    
    // Return block number of the free block
    return freeBlockNum;
}

BlockBuffer::BlockBuffer(char blockType) {
    // Allocate a block on the disk and a buffer in memory to hold the new block
    // of given type using getFreeBlock function
    int allocatedBlockNum = this->getFreeBlock(blockType);
    
    // Set the blockNum field of the object
    if (allocatedBlockNum >= 0) {
        // Valid block number was returned
        this->blockNum = allocatedBlockNum;
    } else {
        // Error code was returned (negative value)
        this->blockNum = allocatedBlockNum;
    }
    
    // Note: The caller must check if the constructor allocated block successfully
    // by checking the value of blockNum field (negative means error, >= 0 means success)
}

int RecBuffer::getRecord(union Attribute *record, int slotNum) {
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo head;
    BlockBuffer::getHeader(&head);

    int attrCount = head.numAttrs;
    int slotCount = head.numSlots;

    if (slotNum < 0 || slotNum >= slotCount)
        return E_OUTOFBOUND;

    int recordSize = attrCount * ATTR_SIZE;

    /* Layout:
       HEADER_SIZE (32 bytes)
       + slotMap (slotCount bytes)
       + records
    */
    unsigned char *recordPtr =
        bufferPtr + 32 + slotCount + (recordSize * slotNum);

    memcpy(record, recordPtr, recordSize);
    return SUCCESS;
}

/*
Used to load a block into buffer and get pointer to it
*/
int BlockBuffer::loadBlockAndGetBufferPtr(unsigned char **buffPtr) {
    int bufferNum = StaticBuffer::getBufferNum(this->blockNum);

    if (bufferNum != E_BLOCKNOTINBUFFER) {
        /* Update LRU timestamps */
        
         // if present (!=E_BLOCKNOTINBUFFER),
        // set the timestamp of the corresponding buffer to 0 and increment the
        // timestamps of all other occupied buffers in BufferMetaInfo.

        for (int i = 0; i < BUFFER_CAPACITY; i++) {
            StaticBuffer::metainfo[i].timeStamp++;
        }
        StaticBuffer::metainfo[bufferNum].timeStamp = 0;
    } else {
        bufferNum = StaticBuffer::getFreeBuffer(this->blockNum);
        if (bufferNum == E_OUTOFBOUND)
            return E_OUTOFBOUND;

        Disk::readBlock(StaticBuffer::blocks[bufferNum], this->blockNum);
    }

    *buffPtr = StaticBuffer::blocks[bufferNum];
    return SUCCESS;
}

/*
Used to write record at slot `slotNum`
*/
int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
    unsigned char *bufferPtr;
    int ret = BlockBuffer::loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo head;
    BlockBuffer::getHeader(&head);

    int attrCount = head.numAttrs;
    int slotCount = head.numSlots;

    if (slotNum < 0 || slotNum >= slotCount)
        return E_OUTOFBOUND;

    int recordSize = attrCount * ATTR_SIZE;

    unsigned char *recordPtr =
        bufferPtr + 32 + slotCount + (recordSize * slotNum);

    memcpy(recordPtr, rec, recordSize);

    ret = StaticBuffer::setDirtyBit(this->blockNum);
    if (ret != SUCCESS)
        return ret;

    return SUCCESS;
}

/*
Used to get the slot map of a block
NOTE: caller allocates memory for slotMap
*/
int RecBuffer::getSlotMap(unsigned char *slotMap) {
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo head;
    BlockBuffer::getHeader(&head);

    int slotCount = head.numSlots;

    unsigned char *slotMapInBuffer = bufferPtr + HEADER_SIZE;
    memcpy(slotMap, slotMapInBuffer, slotCount);

    return SUCCESS;
}

/* ---------------- Attribute Comparison ---------------- */

int compareAttrs(union Attribute attr1, union Attribute attr2, int attrType) {
    if (attrType == NUMBER) {
        if (attr1.nVal < attr2.nVal) return -1;
        if (attr1.nVal > attr2.nVal) return 1;
        return 0;
    } else {
        return strcmp(attr1.sVal, attr2.sVal);
    }
}

int RecBuffer::setSlotMap(unsigned char *slotMap) {
    unsigned char *bufferPtr;
    /* get the starting address of the buffer containing the block using
       loadBlockAndGetBufferPtr(&bufferPtr). */
    // if loadBlockAndGetBufferPtr(&bufferPtr) != SUCCESS
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS) {
        // return the value returned by the call.
        return ret;
    }
    
    // get the header of the block using the getHeader() function
    struct HeadInfo head;
    this->getHeader(&head);
    
    int numSlots = head.numSlots; /* the number of slots in the block */
    
    // the slotmap starts at bufferPtr + HEADER_SIZE. Copy the contents of the
    // argument `slotMap` to the buffer replacing the existing slotmap.
    // Note that size of slotmap is `numSlots`
    unsigned char *slotMapInBuffer = bufferPtr + HEADER_SIZE;
    memcpy(slotMapInBuffer, slotMap, numSlots);
    
    // update dirty bit using StaticBuffer::setDirtyBit
    ret = StaticBuffer::setDirtyBit(this->blockNum);
    // if setDirtyBit failed, return the value returned by the call
    if (ret != SUCCESS) {
        return ret;
    }
    
    // return SUCCESS
    return SUCCESS;
}

int BlockBuffer::getBlockNum(){
    //return corresponding block number.
    return this->blockNum;
}

void BlockBuffer::releaseBlock() {
    // if blockNum is INVALID_BLOCKNUM (-1), or it is invalidated already, do nothing
    if (this->blockNum == INVALID_BLOCKNUM) {
        return;
    }
    
    // else
    /* get the buffer number of the buffer assigned to the block
       using StaticBuffer::getBufferNum().
       (this function return E_BLOCKNOTINBUFFER if the block is not
       currently loaded in the buffer)
        */
    int bufferNum = StaticBuffer::getBufferNum(this->blockNum);
    
    // if the block is present in the buffer, free the buffer
    if (bufferNum != E_BLOCKNOTINBUFFER) {
        // by setting the free flag of its StaticBuffer::tableMetaInfo entry
        // to true.
        StaticBuffer::metainfo[bufferNum].free = true;
    }
    
    // free the block in disk by setting the data type of the entry
    // corresponding to the block number in StaticBuffer::blockAllocMap
    // to UNUSED_BLK.
    int blockAllocMapBlock = this->blockNum / BLOCK_SIZE;
    int offset = this->blockNum % BLOCK_SIZE;
    StaticBuffer::blocks[blockAllocMapBlock][offset] = UNUSED_BLK;
    StaticBuffer::metainfo[blockAllocMapBlock].dirty = true;
    
    // set the object's blockNum to INVALID_BLOCK (-1)
    this->blockNum = INVALID_BLOCKNUM;
}

