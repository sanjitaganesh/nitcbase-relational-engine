#include "StaticBuffer.h"
#include <cstring>

unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
struct BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];

StaticBuffer::StaticBuffer() {
    // initialise metainfo for all buffer blocks 
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        metainfo[i].free = true;
        metainfo[i].dirty = false;
        metainfo[i].blockNum = -1;
        metainfo[i].timeStamp = -1;
    }

     // Copy blockAllocMap blocks (blocks 0 to 3) from disk to buffer
    unsigned char buffer[BLOCK_SIZE];

     for (int blockNum = 0; blockNum < 4; blockNum++) {
        // Read block from disk
        Disk::readBlock(buffer, blockNum);
        
        // Copy to the corresponding buffer block
        memcpy(blocks[blockNum], buffer, BLOCK_SIZE);
        
        // Update metainfo for this buffer block
        metainfo[blockNum].free = false;
        metainfo[blockNum].dirty = false;
        metainfo[blockNum].timeStamp = 0;
        metainfo[blockNum].blockNum = blockNum;
    }
}

StaticBuffer::~StaticBuffer() {
    // First, ensure blockAllocMap blocks (0 to 3) are written back to disk
    unsigned char buffer[BLOCK_SIZE];
    
    for (int blockNum = 0; blockNum < 4; blockNum++) {
        // Copy the block data to temporary buffer
        memcpy(buffer, blocks[blockNum], BLOCK_SIZE);
        
        // Write block to disk
        Disk::writeBlock(buffer, blockNum);
    }
    // Iterate through all buffer blocks and write back dirty blocks
    for (int bufferIndex = 0; bufferIndex < BUFFER_CAPACITY; bufferIndex++) {
        if (metainfo[bufferIndex].free == false && metainfo[bufferIndex].dirty == true) {
            memcpy(buffer, blocks[bufferIndex], BLOCK_SIZE);
            Disk::writeBlock(blocks[bufferIndex], metainfo[bufferIndex].blockNum);
        }
    }
}

int StaticBuffer::getFreeBuffer(int blockNum) {
    // check bounds
    if (blockNum < 0 || blockNum > DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    int allocatedBuffer = -1;
    int maxTimeStamp = 0;
    int lruIndex = 0;

    // find free buffer OR track LRU buffer
    for (int i = 0; i < BUFFER_CAPACITY; i++) {

        if (metainfo[i].timeStamp > maxTimeStamp) {
            maxTimeStamp = metainfo[i].timeStamp;
            lruIndex = i;
        }

        if (metainfo[i].free) {
            allocatedBuffer = i;
            break;
        }
    }

    // if no free buffer, replace LRU
    if (allocatedBuffer == -1) {
        if (metainfo[lruIndex].dirty == true) {
            Disk::writeBlock(blocks[lruIndex], metainfo[lruIndex].blockNum);
        }
        allocatedBuffer = lruIndex;
    }

    // assign buffer
    metainfo[allocatedBuffer].free = false;
    metainfo[allocatedBuffer].blockNum = blockNum;
    metainfo[allocatedBuffer].dirty = false;
    metainfo[allocatedBuffer].timeStamp = 0;

    return allocatedBuffer;
}

int StaticBuffer::getBufferNum(int blockNum) {
    if (blockNum < 0 || blockNum > DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        if (metainfo[i].blockNum == blockNum) {
            return i;
        }
    }

    return E_BLOCKNOTINBUFFER;
}

int StaticBuffer::setDirtyBit(int blockNum) {
    int bufferNum = getBufferNum(blockNum);

    if (bufferNum == E_BLOCKNOTINBUFFER) {
        return E_BLOCKNOTINBUFFER;
    }

    if (bufferNum == E_OUTOFBOUND) {
        return E_OUTOFBOUND;
    }

    metainfo[bufferNum].dirty = true;
    return SUCCESS;
}

