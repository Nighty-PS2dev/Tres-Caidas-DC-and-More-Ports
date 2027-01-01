#pragma once
// One naturally big-endian DMA line. crt1 reserves r6 for __ea_local_store.
struct __attribute__((aligned(128))) Launch {
    unsigned magic,version,bytes,role,ack,frame,paper,result,token,key,check,pad[21];
    unsigned checksum() const {
        return magic^version^bytes^role^ack^frame^paper^result^token^key;
    }
    bool valid(unsigned task) const {
        return magic==0x54435350 && version==1 && bytes==128 && role==task &&
            ack && frame && paper && result && !(ack&127) && !(result&127) &&
            !((frame|paper)&15) && check==checksum();
    }
};
static_assert(sizeof(Launch)==128,"launch DMA");
