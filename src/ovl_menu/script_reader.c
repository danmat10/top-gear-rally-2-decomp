#include "ultra64.h"
#include "script_vm.h"

/* ============================================================================
 * 0x8009FCA0..0x8009FEF0 — Leitor de bytecode e criação/destruição da VM (.osi)
 * ============================================================================ */

/* Alocador e liberador globais (main_loader.c / heap) */
void *func_8000A0E0(s32 size);
void func_8000F6F0(void *ptr);

/* ----------------------------------------------------------------------------
 * 0x8009FCA0 - Lê um u16 big-endian do stream de bytecode e avança o ponteiro
 * ---------------------------------------------------------------------------- */
void func_8009FCA0(u16 *outVal, u8 **stream)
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
void func_8009FCD8(s32 *outVal, u8 **stream)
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
u8 *func_8009FD50(u8 *table, s32 index)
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
s32 func_8009FD80(ScriptStack **outVm)
{
    s32 ret;

    *outVm = func_8000A0E0(sizeof(ScriptStack));
    if (*outVm == NULL)
    {
        return 4;
    }

    (*outVm)->pc = 0;
    (*outVm)->valueTop = (*outVm)->values;
    (*outVm)->typeTop = (*outVm)->types;

    ret = func_8009EE90(*outVm, 0xFF, -1);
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
 * globais via func_8009F3B4 e libera os buffers alocados.
 * ---------------------------------------------------------------------------- */
s32 func_8009FE20(ScriptStack *vm)
{
    u8 type;
    s32 value;
    s32 i;

    while (*vm->typeTop != 0xFF)
    {
        func_8009EDD0(vm, &type, &value, 1);
    }

    for (i = 0; i < vm->globalCount; i++)
    {
        func_8009F3B4(vm, vm->globalTypes[i], vm->globalValues[i]);
    }

    if (vm->globalValues != NULL)
    {
        func_8000F6F0(vm->globalValues);
    }

    func_8000F6F0(vm);
    return 0;
}
