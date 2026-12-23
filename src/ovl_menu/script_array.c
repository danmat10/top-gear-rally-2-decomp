#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A3F60..0x800A4780 — Opcodes de manipulação de ScriptArray da VM (.osi)
 * (NEW, GET, LEN, SET, APPEND, REMOVE, INSERT — índices 1-based!)
 * ============================================================================ */

void *mem_alloc(s32 size);

/* ----------------------------------------------------------------------------
 * 0x800A3F60 - ARRAY_NEW: cria um ScriptArray vazio (refCount = 1) e empilha
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_new(ScriptStack *vm)
{
    ScriptArray *arr;

    arr = (ScriptArray *)mem_alloc(sizeof(ScriptArray));
    if (arr == NULL)
    {
        return 4;
    }

    vm->pc++;
    arr->values = NULL;
    arr->types = NULL;
    arr->capacity = 0;
    arr->count = 0;
    arr->refCount = 1;
    return vm_stack_push(vm, 5, (s32)arr);
}

/* ----------------------------------------------------------------------------
 * 0x800A3FCC - ARRAY_GET: lê o elemento `idx` (1-based) de um ScriptArray (5)
 *              ou tabela de Pascal strings externa (6, origType = 0x13)
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_get(ScriptStack *vm)
{
    u8 idxType;
    s32 idxVal;
    u8 arrType;
    s32 arrVal;
    u8 elemType;
    s32 elemVal;
    ScriptArray *arr;
    s32 ret;

    vm->pc++;
    ret = vm_stack_pop(vm, &idxType, &idxVal, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &arrType, &arrVal, 0);
    if (ret != 0)
    {
        return ret;
    }
    arr = (ScriptArray *)arrVal;
    ret = vm_val_cast(vm, 0x10, &idxType, &idxVal);
    if (ret != 0)
    {
        return ret;
    }
    if (arrType != 5 && arrType != 6)
    {
        return 0xE;
    }
    if (idxVal == 0)
    {
        return 0x15;
    }
    if (arrType == 6)
    {
        ScriptExtObj *ext = (ScriptExtObj *)arrVal;
        if (ext->origType != 0x13)
        {
            return 0xE;
        }
        idxVal--;
        elemVal = (s32)vm_pstr_to_cstr(vm_pstr_table_get((u8 *)ext->dataPtr + 2, idxVal));
        elemType = 0x11;
    }
    else
    {
        if ((u32)idxVal > arr->count)
        {
            return 0x16;
        }
        elemVal = arr->values[idxVal - 1];
        elemType = arr->types[idxVal - 1];
        ret = vm_val_add_ref(vm, &elemType, &elemVal);
        if (ret != 0)
        {
            return ret;
        }
    }
    ret = vm_stack_push(vm, elemType, elemVal);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_val_release(vm, idxType, idxVal);
    if (ret != 0)
    {
        return ret;
    }
    return vm_val_release(vm, arrType, arrVal);
}

/* ----------------------------------------------------------------------------
 * 0x800A414C - ARRAY_LEN: empilha o tamanho de um ScriptArray ou tabela externa
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_len(ScriptStack *vm)
{
    u8 type;
    s32 val;
    s32 ret;

    vm->pc++;
    ret = vm_stack_pop(vm, &type, &val, 0);
    if (ret == 0)
    {
        ScriptArray *arr = (ScriptArray *)val;
        if (type != 5 && type != 6)
        {
            return 0xE;
        }
        if (type == 6)
        {
            if (((ScriptExtObj *)val)->origType != 0x13)
            {
                return 0xE;
            }
            ret = vm_stack_push(vm, 0x10, *(u16 *)((ScriptExtObj *)val)->dataPtr);
        }
        else
        {
            ret = vm_stack_push(vm, 0x10, arr->count);
        }
        if (ret == 0)
        {
            ret = vm_val_release(vm, type, val);
        }
    }
    return ret;
}

/* ----------------------------------------------------------------------------
 * 0x800A4200 - ARRAY_SET: grava `val` na posição `idx` (1-based) do array,
 *              expandindo a capacidade se necessário
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_set(ScriptStack *vm)
{
    u8 valType;
    s32 val;
    u8 idxType;
    s32 idx;
    u8 arrType;
    s32 arrVal;
    ScriptArray *arr;
    s32 ret;

    vm->pc++;
    ret = vm_stack_pop(vm, &valType, &val, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &idxType, &idx, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &arrType, &arrVal, 0);
    if (ret != 0)
    {
        return ret;
    }
    arr = (ScriptArray *)arrVal;
    ret = vm_val_cast(vm, 0x10, &idxType, &idx);
    if (ret != 0)
    {
        return ret;
    }
    if (arrType != 5)
    {
        return 0xE;
    }
    if ((u32)(idx - 1) > arr->count)
    {
        return 0x16;
    }
    if (idx == 0)
    {
        return 0x15;
    }
    if ((u32)idx > arr->capacity)
    {
        ret = vm_array_grow(arr);
        if (ret != 0)
        {
            return ret;
        }
    }
    if ((u32)idx > arr->count)
    {
        arr->count++;
    }
    else
    {
        vm_val_release(vm, arr->types[idx - 1], arr->values[idx - 1]);
    }
    arr->values[idx - 1] = val;
    arr->types[idx - 1] = valType;
    ret = vm_val_release(vm, arrType, arrVal);
    if (ret != 0)
    {
        return ret;
    }
    return vm_val_release(vm, idxType, idx);
}

/* ----------------------------------------------------------------------------
 * 0x800A4388 - ARRAY_APPEND: adiciona `val` ao final do ScriptArray
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_append(ScriptStack *vm)
{
    u8 valType;
    s32 val;
    u8 arrType;
    s32 arrVal;
    ScriptArray *arr;
    s32 ret;

    vm->pc++;
    ret = vm_stack_pop(vm, &valType, &val, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &arrType, &arrVal, 0);
    if (ret != 0)
    {
        return ret;
    }
    arr = (ScriptArray *)arrVal;
    if (arrType != 5)
    {
        return 0xE;
    }
    arr->count++;
    if (arr->count > arr->capacity)
    {
        ret = vm_array_grow(arr);
        if (ret != 0)
        {
            return ret;
        }
    }
    arr->values[((ScriptArray *)arrVal)->count - 1] = val;
    arr->types[((ScriptArray *)arrVal)->count - 1] = valType;
    return vm_val_release(vm, arrType, arrVal);
}

/* ----------------------------------------------------------------------------
 * 0x800A4470 - ARRAY_REMOVE: remove o elemento `idx` (1-based), desloca os
 *              seguintes e reduz a capacidade se sobrar espaço (vm_array_shrink)
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_remove(ScriptStack *vm)
{
    u8 idxType;
    s32 idx;
    u8 arrType;
    s32 arrVal;
    ScriptArray *arr;
    s32 i;
    s32 ret;

    vm->pc++;
    ret = vm_stack_pop(vm, &idxType, &idx, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &arrType, &arrVal, 0);
    if (ret != 0)
    {
        return ret;
    }
    arr = (ScriptArray *)arrVal;
    ret = vm_val_cast(vm, 0x10, &idxType, &idx);
    if (ret != 0)
    {
        return ret;
    }
    if (arrType != 5)
    {
        return 0xE;
    }
    if ((u32)idx > arr->count)
    {
        return 0x16;
    }
    if (idx == 0)
    {
        return 0x15;
    }
    vm_val_release(vm, arr->types[idx - 1], arr->values[idx - 1]);
    for (i = idx - 1; i < arr->count; i++)
    {
        arr->values[i] = arr->values[i + 1];
        arr->types[i] = arr->types[i + 1];
    }
    arr->count--;
    ret = vm_array_shrink(arr);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_val_release(vm, arrType, arrVal);
    if (ret != 0)
    {
        return ret;
    }
    return vm_val_release(vm, idxType, idx);
}

/* ----------------------------------------------------------------------------
 * 0x800A45D8 - ARRAY_INSERT: insere `val` na posição `idx` (1-based),
 *              deslocando os elementos seguintes para a direita
 * ---------------------------------------------------------------------------- */
s32 vm_op_array_insert(ScriptStack *vm)
{
    u8 valType;
    s32 val;
    u8 idxType;
    s32 idx;
    u8 arrType;
    s32 arrVal;
    ScriptArray *arr;
    s32 i;
    s32 ret;

    vm->pc++;
    ret = vm_stack_pop(vm, &valType, &val, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &idxType, &idx, 0);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_stack_pop(vm, &arrType, &arrVal, 0);
    if (ret != 0)
    {
        return ret;
    }
    arr = (ScriptArray *)arrVal;
    ret = vm_val_cast(vm, 0x10, &idxType, &idx);
    if (ret != 0)
    {
        return ret;
    }
    if (arrType != 5)
    {
        return 0xE;
    }
    if ((u32)(idx - 1) > arr->count)
    {
        return 0x16;
    }
    if (idx == 0)
    {
        return 0x15;
    }
    if (arr->count >= arr->capacity)
    {
        ret = vm_array_grow(arr);
        if (ret != 0)
        {
            return ret;
        }
    }
    for (i = arr->count; (u32)i >= (u32)idx; i--)
    {
        arr->values[i] = arr->values[i - 1];
        arr->types[i] = arr->types[i - 1];
    }
    arr->count++;
    arr->values[idx - 1] = val;
    arr->types[idx - 1] = valType;
    ret = vm_val_release(vm, arrType, arrVal);
    if (ret != 0)
    {
        return ret;
    }
    return vm_val_release(vm, idxType, idx);
}
