#ifndef SCRIPT_VM_H
#define SCRIPT_VM_H

#include "types.h"

/* ============================================================================
 * Estruturas e protótipos da Máquina Virtual de Scripts (.osi) — ovl_menu
 *
 * Tags de tipo descobertos na VM:
 *   0x01 = objeto de classe (ScriptObj*)
 *   0x02 = marcador de call-frame (guarda o PC de retorno)
 *   0x05 = array dinâmico (ScriptArray*)
 *   0x06 = objeto externo nativo (ScriptExtObj*)
 *   0x0F = nulo / falso
 *   0x10 = inteiro (s32) / offset de bytecode
 *   0x11 = string (positivo = índice em stringTable; negativo = char* na RAM)
 *   0x12 = float (f32)
 *   0x14 = cor RGBA5551 (16 bits)
 *   0x15 = cor RGBA8888 (32 bits)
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
    u16 unk520;         /* 0x520 — quantidade de módulos importados */
    u8 *unk524;         /* 0x524 — tabela de nomes de módulos (Pascal strings) */
    u16 unk528;         /* 0x528 — quantidade de strings */
    u8 *stringTable;    /* 0x52C — tabela de strings (Pascal strings) */
    u16 globalCount;    /* 0x530 — quantidade de variáveis globais */
    u16 unk532;         /* 0x532 — quantidade de funções */
    u8 *unk534;         /* 0x534 — tabela de funções (Pascal string + u32 offset) */
    u16 unk538;         /* 0x538 — quantidade de classes */
    u8 *unk53C;         /* 0x53C — tabela de definições de classes */
    u8 unk540[0x80];    /* 0x540 */
    u8 unk5C0;          /* 0x5C0 */
    s32 unk5C4[32];     /* 0x5C4 — índices de módulos nativos resolvidos */
} ScriptStack;          /* size = 0x644 */

typedef struct
{
    u16 refCount;       /* 0x00 — contagem de referências */
    u16 count;          /* 0x02 — quantidade atual de elementos */
    u16 capacity;       /* 0x04 — capacidade alocada (múltiplos de 16) */
    u16 pad06;          /* 0x06 — padding */
    s32 *values;        /* 0x08 — array de valores (capacity * 4 bytes) */
    u8 *types;          /* 0x0C — array de tipos   (capacity * 1 byte) */
} ScriptArray;          /* size = 0x10 */

typedef struct
{
    u16 classId;        /* 0x00 — ID da classe na tabela de classes */
    u16 refCount;       /* 0x02 — contagem de referências */
    s32 *fieldValues;   /* 0x04 — array de valores dos campos */
    u8 *fieldTypes;     /* 0x08 — array de tipos dos campos */
    u8 *classDef;       /* 0x0C — ponteiro para a definição da classe no .osi */
} ScriptObj;            /* size = 0x10 */

typedef struct
{
    void *dataPtr;      /* 0x00 — ponteiro C nativo encapsulado */
    s32 origType;       /* 0x04 — tag de tipo original do objeto externo */
    u16 refCount;       /* 0x08 — contagem de referências */
    u16 flags;          /* 0x0A — padding/flags */
} ScriptExtObj;         /* size = 0x0C */

typedef struct ScriptEntry_s
{
    struct ScriptEntry_s *next; /* 0x00 */
    char *name;                 /* 0x04 */
} ScriptEntry;

typedef struct ScriptDestructor_s
{
    struct ScriptDestructor_s *next;         /* 0x00 */
    void (*callback)(ScriptStack *, void *); /* 0x04 */
    u8 type;                                 /* 0x08 */
} ScriptDestructor;

/* Operações da pilha (script_stack.c) */
s32 vm_stack_pop(ScriptStack *stack, u8 *outType, s32 *outValue, s32 release);
s32 vm_stack_insert(ScriptStack *stack, u8 type, s32 value, s32 depth);
s32 vm_stack_push(ScriptStack *stack, u8 type, s32 value);
s32 vm_local_set_release(ScriptStack *stack, u8 type, s32 value, u16 index);
s32 vm_local_set(ScriptStack *stack, u8 type, s32 value, u16 index);
s32 vm_stack_set_rel(ScriptStack *stack, u8 type, s32 value, u16 offset);
s32 vm_stack_peek(ScriptStack *stack, u8 *outType, s32 *outValue, u16 offset);
s32 vm_local_get(ScriptStack *stack, u8 *outType, s32 *outValue, u16 index);
s32 vm_stack_pop_frame(ScriptStack *stack);

/* Tipos, arrays, strings, addRef/decRef e cast (script_types.c) */
s32 vm_array_grow(ScriptArray *arr);
s32 vm_array_shrink(ScriptArray *arr);
s32 vm_val_add_ref(ScriptStack *stack, u8 *type, s32 *value);
s32 vm_ext_obj_wrap(u8 *type, void **ptr);
s32 vm_val_release(ScriptStack *stack, u8 type, s32 value);
char *vm_str_clone(ScriptStack *stack, s32 strRef);
char *vm_str_concat(ScriptStack *stack, s32 strRef1, s32 strRef2);
char *vm_float_to_str(f32 val);
s32 vm_pstr_is_int(ScriptStack *stack, s32 strRef);
s32 vm_str_to_int(ScriptStack *stack, s32 strRef);
char *vm_int_to_str(s32 val);
char *vm_pstr_to_cstr(u8 *pstr);
s32 vm_val_cast(ScriptStack *vm, u8 targetType, u8 *type, s32 *val);

/* Leitura de bytecode e ciclo de vida (script_reader.c) */
void vm_read_u16(u16 *outVal, u8 **stream);
void vm_read_s32(s32 *outVal, u8 **stream);
u8 *vm_pstr_table_get(u8 *table, s32 index);
s32 vm_create(ScriptStack **outVm);
s32 vm_destroy(ScriptStack *vm);

/* Carregamento de .osi, módulos nativos e classes (script_strings.c) */
s32 vm_resolve_modules(ScriptStack *vm);
u8 *vm_get_class_def(ScriptStack *vm, u16 index);
ScriptEntry *vm_find_native_func(ScriptStack *vm, s32 moduleIdx, u8 *namePstr);
ScriptEntry *vm_find_native_obj(ScriptStack *vm, s32 moduleIdx, u8 *namePstr);
s32 vm_register_native(ScriptEntry *entry, const char *name);
s32 vm_parse_osi_header(ScriptStack *vm, u8 *data);
s32 vm_load_osi(ScriptStack *vm, u8 *data);
s32 vm_set_entry_func(ScriptStack *vm, const char *name);

/* Controle de fluxo / opcodes de salto e chamada (script_call.c) */
s32 vm_op_call(ScriptStack *vm);
s32 vm_op_return(ScriptStack *vm);
s32 vm_op_jz(ScriptStack *vm);
s32 vm_op_jump(ScriptStack *vm);

#endif /* SCRIPT_VM_H */
