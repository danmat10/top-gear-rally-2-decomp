#ifndef SCRIPT_VM_H
#define SCRIPT_VM_H

#include "types.h"

/* ============================================================================
 * Estruturas e protótipos da Máquina Virtual de Scripts (.osi) — ovl_menu
 *
 * Tags de tipo conhecidos:
 *   0x02 = marcador de call-frame (guarda o PC de retorno)
 *   0x0F = nulo / falso
 *   0x10 = inteiro (32 bits) / offset de bytecode
 *   0xFF = sentinela do fundo da pilha
 * ============================================================================ */

typedef struct
{
    u8 *pc;             /* 0x000 — Program Counter (ponteiro para o bytecode atual) */
    s32 *valueTop;      /* 0x004 — topo da pilha de valores (próximo slot livre) */
    u8 *typeTop;        /* 0x008 — topo da pilha de tipos   (próximo slot livre) */
    s32 *frameValues;   /* 0x00C — base dos valores locais do frame atual */
    u8 *frameTypes;     /* 0x010 — base dos tipos locais do frame atual */
    s32 values[256];    /* 0x014 — buffer da pilha de valores (256 slots) */
    u8 types[256];      /* 0x414 — buffer da pilha de tipos   (256 slots) */
    s32 *globalValues;  /* 0x514 — array dinâmico de valores globais da VM */
    u8 *globalTypes;    /* 0x518 — array dinâmico de tipos globais da VM */
    u8 *codeBase;       /* 0x51C — endereço base do buffer de bytecode (.osi) */
    u8 unk520[0x10];    /* 0x520 */
    u16 globalCount;    /* 0x530 — quantidade de variáveis globais */
    u8 unk532[0x8E];    /* 0x532 */
    u8 unk5C0;          /* 0x5C0 */
    u8 unk5C1[0x83];    /* 0x5C1 */
} ScriptStack;          /* size = 0x644 */

/* Operações da pilha (script_stack.c) */
s32 func_8009EDD0(ScriptStack *stack, u8 *outType, s32 *outValue, s32 release);
s32 func_8009EE2C(ScriptStack *stack, u8 type, s32 value, s32 depth);
s32 func_8009EE90(ScriptStack *stack, u8 type, s32 value);
s32 func_8009EEC0(ScriptStack *stack, u8 type, s32 value, u16 index);
s32 func_8009EF50(ScriptStack *stack, u8 type, s32 value, u16 index);
s32 func_8009EF78(ScriptStack *stack, u8 type, s32 value, u16 offset);
s32 func_8009F008(ScriptStack *stack, u8 *outType, s32 *outValue, u16 offset);
s32 func_8009F038(ScriptStack *stack, u8 *outType, s32 *outValue, u16 index);
s32 func_8009F068(ScriptStack *stack);

/* Leitura de bytecode e ciclo de vida (script_reader.c) */
void func_8009FCA0(u16 *outVal, u8 **stream);
void func_8009FCD8(s32 *outVal, u8 **stream);
u8 *func_8009FD50(u8 *table, s32 index);
s32 func_8009FD80(ScriptStack **outVm);
s32 func_8009FE20(ScriptStack *vm);

/* Controle de fluxo / opcodes de salto e chamada (script_call.c) */
s32 func_800A1870(ScriptStack *vm);
s32 func_800A1918(ScriptStack *vm);
s32 func_800A19F8(ScriptStack *vm);
s32 func_800A1AA0(ScriptStack *vm);

/* Auxiliares da VM (ainda em assembly) */
s32 func_8009F3B4(ScriptStack *stack, u8 type, s32 value);              /* decRef / destrutor */
s32 func_8009F938(ScriptStack *vm, u8 targetType, u8 *type, s32 *val);  /* conversão de tipo (cast) */

#endif /* SCRIPT_VM_H */
