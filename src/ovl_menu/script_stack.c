#include "script_vm.h"

/* ============================================================================
 * 0x8009EDD0..0x8009F0F0 — Pilha tipada da VM de script do Menu (ovl_menu)
 *
 * A VM de script (arquivos .osi) mantém duas pilhas paralelas:
 *   - uma pilha de valores de 32 bits (valueTop / frameValues)
 *   - uma pilha de tags de tipo de 8 bits (typeTop / frameTypes)
 * Tags especiais: 0x02 = marcador de call-frame, 0xFF = base da pilha.
 * ============================================================================ */

/* ----------------------------------------------------------------------------
 * 0x8009EDD0 - Pop: remove (type, value) do topo da pilha.
 * Se release != 0, chama vm_val_release para liberar o valor desempilhado.
 * ---------------------------------------------------------------------------- */
s32 vm_stack_pop(ScriptStack *stack, u8 *outType, s32 *outValue, s32 release)
{
    stack->valueTop--;
    stack->typeTop--;
    *outValue = *stack->valueTop;
    *outType = *stack->typeTop;

    if (release != 0)
    {
        return vm_val_release(stack, *outType, *outValue);
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009EE2C - Insert: insere (type, value) a `depth` posições abaixo do topo,
 * deslocando os elementos acima 1 posição para cima.
 * ---------------------------------------------------------------------------- */
s32 vm_stack_insert(ScriptStack *stack, u8 type, s32 value, s32 depth)
{
    s32 i = depth;
    s32 *valPtr = stack->valueTop;
    u8 *tagPtr = stack->typeTop;

    for (i--; i != -1; i--)
    {
        *valPtr = valPtr[-1];
        *tagPtr = tagPtr[-1];
        valPtr--;
        tagPtr--;
    }

    *valPtr = value;
    *tagPtr = type;
    stack->valueTop++;
    stack->typeTop++;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009EE90 - Push: empilha (type, value) no topo da pilha.
 * ---------------------------------------------------------------------------- */
s32 vm_stack_push(ScriptStack *stack, u8 type, s32 value)
{
    *stack->valueTop = value;
    *stack->typeTop = type;
    stack->valueTop++;
    stack->typeTop++;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009EEC0 - SetLocal: grava (type, value) na variável local `index` do
 * frame atual, liberando primeiro o valor antigo via vm_val_release.
 * ---------------------------------------------------------------------------- */
s32 vm_local_set_release(ScriptStack *stack, u8 type, s32 value, u16 index)
{
    s32 ret;

    ret = vm_val_release(stack, stack->frameTypes[index], stack->frameValues[index]);
    if (ret != 0)
    {
        return ret;
    }

    stack->frameValues[index] = value;
    stack->frameTypes[index] = type;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009EF50 - SetLocalRaw: grava (type, value) na variável local `index`
 * sem liberar o valor anterior.
 * ---------------------------------------------------------------------------- */
s32 vm_local_set(ScriptStack *stack, u8 type, s32 value, u16 index)
{
    stack->frameValues[index] = value;
    stack->frameTypes[index] = type;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009EF78 - SetFromTop: sobrescreve o elemento a `offset` posições abaixo
 * do topo, liberando primeiro o valor antigo via vm_val_release.
 * ---------------------------------------------------------------------------- */
s32 vm_stack_set_rel(ScriptStack *stack, u8 type, s32 value, u16 offset)
{
    s32 ret;

    ret = vm_val_release(stack, *(stack->typeTop - offset), *(stack->valueTop - offset));
    if (ret != 0)
    {
        return ret;
    }

    *(stack->valueTop - offset) = value;
    *(stack->typeTop - offset) = type;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F008 - PeekFromTop: lê (type, value) a `offset` posições abaixo do
 * topo sem remover da pilha.
 * ---------------------------------------------------------------------------- */
s32 vm_stack_peek(ScriptStack *stack, u8 *outType, s32 *outValue, u16 offset)
{
    *outValue = *(stack->valueTop - offset);
    *outType = *(stack->typeTop - offset);
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F038 - GetLocal: lê a variável local `index` do frame atual.
 * ---------------------------------------------------------------------------- */
s32 vm_local_get(ScriptStack *stack, u8 *outType, s32 *outValue, u16 index)
{
    *outValue = *(index + stack->frameValues);
    *outType = *(stack->frameTypes + index);
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F068 - UpdateFrameBase: recua a partir do topo até achar o marcador
 * de call-frame (tag == 2) ou a base da pilha (tag == 0xFF) e posiciona
 * frameValues/frameTypes no primeiro slot local acima dele.
 * ---------------------------------------------------------------------------- */
s32 vm_stack_pop_frame(ScriptStack *stack)
{
    stack->frameValues = stack->valueTop - 1;
    stack->frameTypes = stack->typeTop - 1;

    while (*stack->frameTypes != 2 && *stack->frameTypes != 0xFF)
    {
        stack->frameTypes--;
        stack->frameValues--;
    }

    stack->frameTypes++;
    stack->frameValues++;
    return 0;
}
