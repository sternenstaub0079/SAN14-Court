#pragma once
// SAN14 ModCore x64 ABI 1, recovered from the locally installed R43.35 source.
#include <stdint.h>
typedef uint8_t S14_U8;
typedef uint32_t S14_U32;
typedef int32_t S14_I32;
typedef uintptr_t S14_UPTR;

struct S14_Limits {
    S14_U32 officer_max, formation_max, tactic_max, trait_max;
    S14_U32 person_table, formation_table, tactic_table, trait_table;
    S14_U32 trait_slots, tactic_slots;
};
struct S14_Resolved {
    S14_U32 size, abi, layout_abi, symbol_count, offset_count, image_size;
    S14_U8* image;
    const S14_UPTR* symbols;
    const S14_U32* offsets;
    S14_I32 (*ReadLimits)(S14_Limits*);
    const char* profile;
};
struct S14_Hook {
    S14_U8* target;
    S14_U32 length;
    S14_U8 expected[16], replacement[16];
};
struct S14_CoreAPI {
    S14_U32 size, abi;
    const S14_Resolved* resolved;
    S14_I32 (*Readable)(const void*, S14_UPTR);
    S14_I32 (*InstallHooks)(const char*, const S14_Hook*, S14_U32);
    S14_U8* (*MakeRelay)(const void*, const void*);
    void (*FreeRelay)(void*);
    void (*Log)(const char*);
};
using S14_ModInit = S14_U32 (*)(const S14_CoreAPI*);

constexpr S14_U32 S14_ABI_V1 = 0x00010000u;
constexpr S14_U32 S14_LAYOUT_ABI_V1 = 1u;
