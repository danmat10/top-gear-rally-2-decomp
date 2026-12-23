#include "types.h"
#include "script_vm.h"

/* ============================================================================
 * 0x800A0F00..0x800A1870 — Opcodes de variáveis e manipulação de pilha da VM (.osi)
 * (STORE, LOAD, INC, PUSH_*, POP/POP_N, SWAP, PICK, DUP/DUP_N)
 * ============================================================================ */

/* ----------------------------------------------------------------------------
 * 0x800A0F00 - STORE_VAR: faz pop da pilha e grava em variável global (bit 15)
 *              ou local do frame atual (descartando referência anterior).
 * ---------------------------------------------------------------------------- */
s32 vm_op_store_var(ScriptStack *vm)
{
    u16 idx;
    u8 type;
    s32 value;
    s32 ret;

    vm->pc = vm->pc + 1;
    vm_read_u16(&idx, (u8 **)vm);
    ret = vm_stack_pop(vm, &type, &value, 0);
    if (ret == 0)
    {
        if (idx & 0x8000)
        {
            idx = idx & 0xFFF;
            if (idx >= (u16)vm->globalCount)
            {
                return 0xA;
            }
            ret = vm_val_release(vm, *(vm->globalTypes + idx), *((idx) + vm->globalValues));
            if (ret == 0)
            {
                *((idx) + vm->globalValues) = value;
                *(vm->globalTypes + idx) = type;
                goto done;
            }
            return ret;
        }
        ret = vm_local_set_release(vm, type, value, idx);
        if (ret == 0)
        {
        done:
            ret = 0;
        }
        return ret;
    }
    return ret;
}

/* ----------------------------------------------------------------------------
 * 0x800A0FF8 - LOAD_VAR: lê variável global (bit 15) ou local, chama addRef
 *              (vm_val_add_ref) e empilha o valor no topo da pilha.
 * ---------------------------------------------------------------------------- */
s32 vm_op_load_var(ScriptStack *vm)
{
    u16 idx;
    u8 type;
    s32 value;
    s32 ret;

    vm->pc++;
    vm_read_u16(&idx, &vm->pc);

    if (idx & 0x8000)
    {
        idx &= 0xFFF;
        if (idx >= vm->globalCount)
        {
            return 0xA;
        }
        value = vm->globalValues[idx];
        type = vm->globalTypes[idx];
    }
    else
    {
        ret = vm_local_get(vm, &type, &value, idx);
        if (ret != 0)
        {
            return ret;
        }
    }

    ret = vm_val_add_ref(vm, &type, &value);
    if (ret != 0)
    {
        return ret;
    }

    ret = vm_stack_push(vm, type, value);
    if (ret != 0)
    {
        return ret;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A10E0 - PUSH_NULL_N: empilha `count` valores NULL (tag 0x0F),
 *              usado para alocar slots de variáveis locais na pilha.
 * ---------------------------------------------------------------------------- */
s32 vm_op_push_null_n(ScriptStack *vm)
{
    u8 count;
    s32 ret;

    vm->pc += 2;
    count = vm->pc[-1];

    while (count != 0)
    {
        ret = vm_stack_push(vm, 0x0F, 0);
        if (ret != 0)
        {
            return ret;
        }
        count--;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A1148 - INC_VAR: incrementa em +1 uma variável inteira (tag 0x10),
 *              global ou local. Retorna 0xE se o tipo não for inteiro.
 * ---------------------------------------------------------------------------- */
s32 vm_op_inc_var(ScriptStack *vm)
{
    u16 idx;
    u8 type;
    s32 value;
    s32 ret;

    vm->pc++;
    vm_read_u16(&idx, &vm->pc);

    if (idx & 0x8000)
    {
        idx &= 0xFFF;
        if (idx >= vm->globalCount)
        {
            return 0xA;
        }
        if (vm->globalTypes[idx] != 0x10)
        {
            return 0xE;
        }
        vm->globalValues[idx]++;
        return 0;
    }

    ret = vm_local_get(vm, &type, &value, idx);
    if (ret != 0)
    {
        return ret;
    }

    if (type != 0x10)
    {
        return 0xE;
    }

    value++;
    return vm_local_set(vm, 0x10, value, idx);
}

/* ----------------------------------------------------------------------------
 * 0x800A122C - INC_VAR_ALT: opcode idêntico a INC_VAR (incrementa int em +1)
 * ---------------------------------------------------------------------------- */
s32 vm_op_inc_var_alt(ScriptStack *vm)
{
    u16 idx;
    u8 type;
    s32 value;
    s32 ret;

    vm->pc++;
    vm_read_u16(&idx, &vm->pc);

    if (idx & 0x8000)
    {
        idx &= 0xFFF;
        if (idx >= vm->globalCount)
        {
            return 0xA;
        }
        if (vm->globalTypes[idx] != 0x10)
        {
            return 0xE;
        }
        vm->globalValues[idx]++;
        return 0;
    }

    ret = vm_local_get(vm, &type, &value, idx);
    if (ret != 0)
    {
        return ret;
    }

    if (type != 0x10)
    {
        return 0xE;
    }

    value++;
    return vm_local_set(vm, 0x10, value, idx);
}

/* ----------------------------------------------------------------------------
 * 0x800A1310 - PUSH_ZERO: empilha o inteiro constante 0 (tag 0x10)
 * ---------------------------------------------------------------------------- */
void vm_op_push_zero(ScriptStack *vm)
{
    vm->pc += 1;
    vm_stack_push(vm, 0x10U, 0);
}

/* ----------------------------------------------------------------------------
 * 0x800A133C - PUSH_I8: lê s8 imediato do bytecode e empilha como int (0x10)
 * ---------------------------------------------------------------------------- */
s32 vm_op_push_i8(ScriptStack *vm)
{
    vm->pc += 2;
    return vm_stack_push(vm, 0x10, (s8)vm->pc[-1]);
}

/* ----------------------------------------------------------------------------
 * 0x800A1368 - PUSH_I16: lê s16 imediato do bytecode e empilha como int (0x10)
 * ---------------------------------------------------------------------------- */
void vm_op_push_i16(u8 **vm)
{
    u16 val;

    *vm += 1;
    vm_read_u16(&val, vm);
    vm_stack_push((ScriptStack *)vm, 0x10U, (s32)(s16)val);
}

/* ----------------------------------------------------------------------------
 * 0x800A13B0 - PUSH_I32: lê s32 imediato do bytecode e empilha como int (0x10)
 * ---------------------------------------------------------------------------- */
s32 vm_op_push_i32(ScriptStack *vm)
{
    s32 val;

    vm->pc++;
    vm_read_s32(&val, &vm->pc);
    return vm_stack_push(vm, 0x10, val);
}

/* ----------------------------------------------------------------------------
 * 0x800A13F8 - PUSH_TAG12: lê valor 32-bit (ex.: float) e empilha com tag 0x12
 * ---------------------------------------------------------------------------- */
void vm_op_push_f32(u8 **vm)
{
    s32 val;

    *vm += 1;
    vm_read_s32(&val, vm);
    vm_stack_push((ScriptStack *)vm, 0x12U, val);
}

/* ----------------------------------------------------------------------------
 * 0x800A1440 - PUSH_TAG11: lê u16 imediato e empilha com tag 0x11
 * ---------------------------------------------------------------------------- */
void vm_op_push_str_idx(u8 **vm)
{
    u16 val;

    *vm += 1;
    vm_read_u16(&val, vm);
    vm_stack_push((ScriptStack *)vm, 0x11U, (s32)val);
}

/* ----------------------------------------------------------------------------
 * 0x800A1488 - PUSH_TAG15: lê valor 32-bit imediato e empilha com tag 0x15
 * ---------------------------------------------------------------------------- */
void vm_op_push_rgba8888(u8 **vm)
{
    s32 val;

    *vm += 1;
    vm_read_s32(&val, vm);
    vm_stack_push((ScriptStack *)vm, 0x15U, val);
}

/* ----------------------------------------------------------------------------
 * 0x800A14D0 - PUSH_TAG14: lê u16 imediato e empilha com tag 0x14
 * ---------------------------------------------------------------------------- */
void vm_op_push_rgba5551(u8 **vm)
{
    u16 val;

    *vm += 1;
    vm_read_u16(&val, vm);
    vm_stack_push((ScriptStack *)vm, 0x14U, (s32)val);
}

/* ----------------------------------------------------------------------------
 * 0x800A1518 - PUSH_NULL: empilha um valor NULL (tag 0x0F)
 * ---------------------------------------------------------------------------- */
s32 vm_op_push_null(ScriptStack *vm)
{
    s32 ret;

    vm->pc++;
    ret = vm_stack_push(vm, 0x0F, 0);
    if (ret != 0)
    {
        return ret;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A1550 - POP: remove e descarta o item do topo da pilha (release = 1)
 * ---------------------------------------------------------------------------- */
s32 vm_op_pop(ScriptStack *vm)
{
    u8 type;
    s32 value;
    s32 ret;

    vm->pc += 1;
    ret = vm_stack_pop(vm, &type, &value, 1);
    if (ret != 0)
    {
        return ret;
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A158C - POP_N: remove e descarta `count` itens do topo da pilha
 * ---------------------------------------------------------------------------- */
s32 vm_op_pop_n(ScriptStack *vm)
{
    u8 type;
    s32 value;
    u8 count;
    s32 ret;

    vm->pc += 2;
    count = vm->pc[-1];

    while (count != 0)
    {
        ret = vm_stack_pop(vm, &type, &value, 1);
        if (ret != 0)
        {
            return ret;
        }
        count--;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A15F8 - SWAP: troca os 2 elementos do topo da pilha de lugar
 * ---------------------------------------------------------------------------- */
s32 vm_op_swap(ScriptStack *vm)
{
    u8 type1;
    s32 val1;
    u8 type2;
    s32 val2;
    s32 ret;

    vm->pc++;

    ret = vm_stack_pop(vm, &type1, &val1, 0);
    if (ret != 0)
    {
        return ret;
    }

    ret = vm_stack_pop(vm, &type2, &val2, 0);
    if (ret != 0)
    {
        return ret;
    }

    ret = vm_stack_push(vm, type1, val1);
    if (ret != 0)
    {
        return ret;
    }

    ret = vm_stack_push(vm, type2, val2);
    if (ret != 0)
    {
        return ret;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A1698 - PICK: copia para o topo o item na profundidade `n` da pilha
 * ---------------------------------------------------------------------------- */
s32 vm_op_pick(ScriptStack *vm)
{
    u8 type;
    s32 value;
    s32 ret;

    vm->pc += 2;
    ret = vm_stack_peek(vm, &type, &value, (u16)vm->pc[-1]);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_val_add_ref(vm, &type, &value);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_push(vm, type, value);
    if (ret != 0)
    {
        return ret;
    }
    return ret;
}

/* ----------------------------------------------------------------------------
 * 0x800A1724 - DUP_N: duplica os `count` itens do topo da pilha na mesma ordem
 * ---------------------------------------------------------------------------- */
s32 vm_op_dup_n(ScriptStack *vm)
{
    u8 type;
    s32 value;
    u8 i;
    u8 count;
    s32 ret;

    vm->pc += 2;
    count = vm->pc[-1];

    for (i = 0; i < count; i++)
    {
        ret = vm_stack_peek(vm, &type, &value, count);
        if (ret != 0)
        {
            return ret;
        }
        ret = vm_val_add_ref(vm, &type, &value);
        if (ret != 0)
        {
            return ret;
        }
        ret = vm_stack_push(vm, type, value);
        if (ret != 0)
        {
            return ret;
        }
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A17D8 - DUP: duplica o item no topo da pilha (equivalente a PICK 1)
 * ---------------------------------------------------------------------------- */
s32 vm_op_dup(ScriptStack *vm)
{
    u8 type;
    s32 value;
    s32 ret;

    vm->pc += 1;
    ret = vm_stack_peek(vm, &type, &value, 1U);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_val_add_ref(vm, &type, &value);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_push(vm, type, value);
    if (ret != 0)
    {
        return ret;
    }
    return 0;
}
