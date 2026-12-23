#include "ultra64.h"
#include "script_vm.h"

/* ============================================================================
 * 0x8009FCA0..0x8009FEF0 — Leitor de bytecode e criação/destruição da VM (.osi)
 * ============================================================================ */

/* Alocador e liberador globais (main_loader.c / heap) */
void *mem_alloc(s32 size);
void heap_free(void *ptr);

/* ----------------------------------------------------------------------------
 * 0x8009FCA0 - Lê um u16 big-endian do stream de bytecode e avança o ponteiro
 * ---------------------------------------------------------------------------- */
void vm_read_u16(u16 *outVal, u8 **stream)
{
    u8 *byte0;
    u8 *byte1;

    byte0 = *stream;
    *stream = byte0 + 1;
    *outVal = *byte0 << 8;
    byte1 = *stream;
    *stream = byte1 + 1;
    *outVal |= *byte1;
}

/* ----------------------------------------------------------------------------
 * 0x8009FCD8 - Lê um s32 big-endian do stream de bytecode e avança o ponteiro
 * ---------------------------------------------------------------------------- */
void vm_read_s32(s32 *outVal, u8 **stream)
{
    u8 *byte0;
    u8 *byte1;
    u8 *byte2;
    u8 *byte3;

    byte0 = *stream;
    *stream = byte0 + 1;
    *outVal = *byte0 << 0x18;
    byte1 = *stream;
    *stream = byte1 + 1;
    *outVal |= *byte1 << 0x10;
    byte2 = *stream;
    *stream = byte2 + 1;
    *outVal |= *byte2 << 8;
    byte3 = *stream;
    *stream = byte3 + 1;
    *outVal |= *byte3;
}

/* ----------------------------------------------------------------------------
 * 0x8009FD50 - Avança `index` entradas em uma tabela de Pascal strings
 * (cada entrada começa com 1 byte de tamanho seguido pelos caracteres)
 * ---------------------------------------------------------------------------- */
u8 *vm_pstr_table_get(u8 *table, s32 index)
{
    s32 i = index;

    for (i--; i != -1; i--)
    {
        table += *table + 1;
    }
    return table;
}

/* ----------------------------------------------------------------------------
 * 0x8009FD80 - Cria e inicializa uma instância da VM de script (ScriptStack)
 * Aloca 0x644 bytes, empilha a sentinela 0xFF (-1) no fundo da pilha e
 * posiciona frameValues/frameTypes logo acima dela. Retorna 4 se faltar RAM.
 * ---------------------------------------------------------------------------- */
s32 vm_create(ScriptStack **outVm)
{
    s32 ret;

    *outVm = mem_alloc(sizeof(ScriptStack));
    if (*outVm == NULL)
    {
        return 4;
    }

    (*outVm)->pc = 0;
    (*outVm)->valueTop = (*outVm)->values;
    (*outVm)->typeTop = (*outVm)->types;

    ret = vm_stack_push(*outVm, 0xFF, -1);
    if (ret != 0)
    {
        return ret;
    }

    (*outVm)->frameValues = (*outVm)->valueTop;
    (*outVm)->frameTypes = (*outVm)->typeTop;
    (*outVm)->globalValues = 0;
    (*outVm)->globalTypes = 0;
    (*outVm)->unk5C0 = 0;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009FE20 - Destrói uma instância da VM de script (ScriptStack)
 * Desempilha todos os valores até a sentinela 0xFF, libera todas as variáveis
 * globais via vm_val_release e libera os buffers alocados.
 * ---------------------------------------------------------------------------- */
s32 vm_destroy(ScriptStack *vm)
{
    u8 type;
    s32 value;
    s32 i;

    while (*vm->typeTop != 0xFF)
    {
        vm_stack_pop(vm, &type, &value, 1);
    }

    for (i = 0; i < vm->globalCount; i++)
    {
        vm_val_release(vm, vm->globalTypes[i], vm->globalValues[i]);
    }

    if (vm->globalValues != NULL)
    {
        heap_free(vm->globalValues);
    }

    heap_free(vm);
    return 0;
}
