// Yoshi's colours of the coin bank, put on him in every file MP3 unpacks (src/yoshi.cpp, docs/characters.md).
#include "patches.h"
#include "decode.h"

// What is Yoshi's in the file at data, its size size, in the colour he has on (a native, src/yoshi.cpp).
s32 combined_yoshi_file(void* data, s32 size);
__asm__(".globl combined_yoshi_file\n combined_yoshi_file = 0x8F000FF4\n");

// MP3's DecodeData, every file read's.
RECOMP_PATCH void DecodeData(u32 src, void* dest, s32 len, EDecodeType type) {
    DecodeStruct decode;

    decode.src = src;
    decode.dest = dest;
    decode.len = len;
    decode.chunkLen = 1024;
    switch (type) {
        case 0:
            HuDecodeNone(&decode);
            break;
        case 1:
            HuDecodeLZ(&decode);
            break;
        case 2:
            HuDecodeSlide(&decode);
            break;
        case 3:
        case 4:
            HuDecodeFslide(&decode);
            break;
        case 5:
            HuDecodeRLE(&decode);
            break;
    }
    combined_yoshi_file(dest, len);
}
