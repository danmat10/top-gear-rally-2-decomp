#ifndef TYPES_H
#define TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;

typedef float f32;
typedef double f64;

typedef s32 OSId;
typedef s32 OSPri;
typedef void *OSMesg;

/* Tipos opacos/mínimos da libultra — vamos expandindo conforme precisarmos */
typedef struct OSThread_s OSThread;
typedef struct OSMesgQueue_s OSMesgQueue;
typedef struct OSPiHandle_s OSPiHandle;
typedef struct OSSched_s OSSched;

struct OSMesgQueue_s
{
    OSThread *mtqueue;
    OSThread *fullqueue;
    s32 validCount;
    s32 first;
    s32 msgCount;
    OSMesg *msg;
};

/* === VI (Vídeo) === */
typedef struct
{
    u32 ctrl;
    u32 width;
    u32 burst;
    u32 vSync;
    u32 hSync;
    u32 leap;
    u32 hStart;
    u32 xScale;
    u32 vCurrent;
} OSViCommonRegs; /* 0x24 bytes */

typedef struct
{
    u32 origin;
    u32 yScale;
    u32 vStart;
    u32 vBurst;
    u32 vIntr;
} OSViFieldRegs; /* 0x14 bytes */

typedef struct
{
    u8 type;
    OSViCommonRegs comRegs;
    OSViFieldRegs fldRegs[2];
} OSViMode; /* 0x50 bytes */

/* === RSP / Scheduler === */
typedef struct
{
    u32 type;
    u32 flags;
    u64 *ucode_boot;
    u32 ucode_boot_size;
    u64 *ucode;
    u32 ucode_size;
    u64 *ucode_data;
    u32 ucode_data_size;
    u64 *dram_stack;
    u32 dram_stack_size;
    u64 *output_buff;
    u64 *output_buff_size;
    u64 *data_ptr;
    u32 data_size;
    u64 *yield_data_ptr;
    u32 yield_data_size;
} OSTask_t; /* 0x40 bytes */

typedef union
{
    OSTask_t t;
    u64 force_structure_alignment;
} OSTask; /* 0x40 bytes */

typedef struct OSScTask_s
{
    struct OSScTask_s *next; /* 0x00 */
    u32 state;               /* 0x04 */
    u32 flags;               /* 0x08 */
    void *framebuffer;       /* 0x0C */
    OSTask list;             /* 0x10 */
    OSMesgQueue *msgQ;       /* 0x50 */
    OSMesg msg;              /* 0x54 */
} OSScTask;                  /* 0x58 bytes */

typedef struct
{
    u64 *data_ptr;   /* 0x00 */
    u32 data_size;   /* 0x04 */
    u64 *ucode;      /* 0x08 */
    u64 *ucode_data; /* 0x0C */
} UnkAudioArg;

/* === PI / DMA === */
typedef struct
{
    u16 type;              /* 0x00 */
    u8 pri;                /* 0x02 */
    u8 status;             /* 0x03 */
    OSMesgQueue *retQueue; /* 0x04 */
} OSIoMesgHdr;             /* 0x08 bytes */

typedef struct
{
    OSIoMesgHdr hdr;      /* 0x00 */
    void *dramAddr;       /* 0x08 */
    u32 devAddr;          /* 0x0C */
    u32 size;             /* 0x10 */
    OSPiHandle *piHandle; /* 0x14 */
} OSIoMesg;               /* 0x18 bytes */

#endif /* TYPES_H */
