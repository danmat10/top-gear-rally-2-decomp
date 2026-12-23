#ifndef ULTRA64_H
#define ULTRA64_H

#include "types.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

/* === Constantes === */
#define OS_PRIORITY_IDLE  0
#define OS_PRIORITY_PIMGR 150

#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK   1

#define OS_MESG_PRI_NORMAL 0
#define OS_MESG_PRI_HIGH   1

#define OS_READ  0
#define OS_WRITE 1

#define OS_TV_PAL  0
#define OS_TV_NTSC 1
#define OS_TV_MPAL 2

#define OS_VI_GAMMA_ON          0x0001
#define OS_VI_GAMMA_OFF         0x0002
#define OS_VI_GAMMA_DITHER_ON   0x0004
#define OS_VI_GAMMA_DITHER_OFF  0x0008
#define OS_VI_DIVOT_ON          0x0010
#define OS_VI_DIVOT_OFF         0x0020
#define OS_VI_DITHER_FILTER_ON  0x0040
#define OS_VI_DITHER_FILTER_OFF 0x0080

#define M_GFXTASK          1
#define M_AUDTASK          2
#define SP_UCODE_SIZE      0x1000
#define SP_UCODE_DATA_SIZE 0x800

/* === Variáveis globais === */
extern u32 osTvType;
extern u32 osMemSize;

/* === Protótipos === */
/* OS / Threads / Interrupções */
void osInitialize(void);
void osUnmapTLBAll(void);
void osCreateThread(OSThread *t, OSId id, void (*entry)(void *), void *arg, void *sp, OSPri p);
void osStartThread(OSThread *t);
void osSetThreadPri(OSThread *t, OSPri p);
void osYieldThread(void);
u32 osSetIntMask(u32 mask);

/* Scheduler (OSSched) */
void osCreateScheduler(void *sc, void *mode, u8 retraceCount);
OSMesgQueue *osScGetCmdQ(void *sc);
OSMesgQueue *osScGetInterruptQ(void *sc);
void osScAddClient(void *sc, void *client, OSMesgQueue *msgQ);

/* Mensagens / Cache / Memória */
s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);
s32 osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag);
s32 osJamMesg(OSMesgQueue *mq, OSMesg msg, s32 flag);
void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 count);
void osInvalDCache(void *vaddr, s32 nbytes);
void osWritebackDCache(void *vaddr, s32 nbytes);
void osWritebackDCacheAll(void);
void *memset(void *dst, s32 val, u32 size);

/* PI (Cartucho / 64DD) */
OSPiHandle *osCartRomInit(void);
OSPiHandle *osDriveRomInit(void);
void osCreatePiManager(OSPri pri, OSMesgQueue *cmdQ, OSMesg *cmdBuf, s32 cmdMsgCnt);
s32 osEPiStartDma(OSPiHandle *pihandle, OSIoMesg *mb, s32 direction);
OSMesgQueue *osPiGetCmdQueue(void);

/* AI / DP / SP / VI (Áudio, RDP, RSP e Vídeo) */
u32 osAiGetStatus(void);
void osDpSetStatus(u32 status);
void osViSetSpecialFeatures(u32 func);

/* Matemática */
f32 sqrtf(f32 x);

#endif /* ULTRA64_H */
