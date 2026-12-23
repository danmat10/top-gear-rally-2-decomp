#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A37F0..0x800A3F60 — Chamadas de funções nativas (CALL_NATIVE) da VM (.osi)
 * ============================================================================ */

typedef struct
{
    void *next; /* 0x00 */
    char *name; /* 0x04 */
    u32 type;   /* 0x08 */
    void *ptr;  /* 0x0C */
} ScriptNativeVar;

typedef struct
{
    void *next;                      /* 0x00 */
    char *name;                      /* 0x04 */
    s32 (*fn)(ScriptStack *, s32 *); /* 0x08 */
    u32 retType;                     /* 0x0C */
    u8 argCount;                     /* 0x10 */
    u8 pad11[3];                     /* 0x11 */
    u32 *argTypes;                   /* 0x14 */
} ScriptNativeFunc;

void *mem_alloc(s32 size);
void heap_free(void *ptr);
char *strcpy(char *dst, const char *src);

/* 0x800A37F0 - Opcode 0x80: lê variável C nativa registrada e empilha */
s32 vm_op_get_native_var(ScriptStack *vm)
{
    u16 moduleIdx;
    u16 nameIdx;
    u8 type;
    s32 val;
    u8 *namePstr;
    ScriptNativeVar *var;
    s32 ret;

    vm->pc++;
    vm_read_u16(&moduleIdx, &vm->pc);
    vm_read_u16(&nameIdx, &vm->pc);

    namePstr = vm_pstr_table_get(vm->stringTable, nameIdx);
    if (namePstr == NULL)
    {
        return 0xC;
    }

    var = (ScriptNativeVar *)vm_find_native_func(vm, moduleIdx, namePstr);
    if (var == NULL)
    {
        return 0xD;
    }

    if (var->type == 0x111)
    {
        val = (s32)var->ptr;
        type = 0x11;
    }
    else
    {
        val = *(s32 *)var->ptr;
        type = (u8)var->type;
    }

    if (type == 0x13 || (u8)(type - 0x20) < 0xDFU)
    {
        ret = vm_ext_obj_wrap(&type, (void **)&val);
        if (ret != 0)
        {
            return ret;
        }
    }
    else if (type == 0x14)
    {
        val = *(u16 *)((u8 *)&val + 2);
    }
    else if (type == 0x11)
    {
        ret = vm_val_add_ref(vm, &type, &val);
        if (ret != 0)
        {
            return ret;
        }
    }

    return vm_stack_push(vm, type, val);
}

/* 0x800A3924 - Opcode 0x81: grava valor da pilha em variável C nativa */
s32 vm_op_set_native_var(ScriptStack *vm)
{
    u16 moduleIdx;
    u16 nameIdx;
    u8 type;
    s32 val;
    u8 *namePstr;
    ScriptNativeVar *var;
    s32 ret;
    char *cloned;

    vm->pc++;
    vm_read_u16(&moduleIdx, &vm->pc);
    vm_read_u16(&nameIdx, &vm->pc);

    namePstr = vm_pstr_table_get(vm->stringTable, nameIdx);
    if (namePstr == NULL)
    {
        return 0xC;
    }

    ret = vm_stack_pop(vm, &type, &val, 0);
    if (ret != 0)
    {
        return ret;
    }

    var = (ScriptNativeVar *)vm_find_native_func(vm, moduleIdx, namePstr);
    if (var == NULL)
    {
        return 0xD;
    }

    if (var->type == 0x13 && var->type == 6)
    {
        return 3;
    }

    if (var->type - 0x20 < 0xDFU && type == 6)
    {
        return 3;
    }

    if (var->type == 0x11)
    {
        goto handle_str;
    }

    if (var->type == 0x111)
    {
        if (type == 0x0F)
        {
            *(s32 *)var->ptr = 0;
        }
        else
        {
            ret = vm_val_cast(vm, 0x11, &type, &val);
            if (ret != 0)
            {
                return ret;
            }
            cloned = vm_str_clone(vm, val);
            strcpy((char *)var->ptr, cloned);
            vm_val_release(vm, 0x11, (s32)cloned);
        }
    }
    else if (var->type == 0x14)
    {
        ret = vm_val_cast(vm, 0x14, &type, &val);
        if (ret != 0)
        {
            return ret;
        }
        *(u16 *)var->ptr = (u16)val;
    }
    else if (var->type == type)
    {
        *(s32 *)var->ptr = val;
    }
    else
    {
        switch (var->type)
        {
        case 0x10:
            ret = vm_val_cast(vm, 0x10, &type, &val);
            if (ret != 0)
            {
                return ret;
            }
            *(s32 *)var->ptr = val;
            break;

        case 0x11:
        handle_str:
            ret = vm_val_cast(vm, 0x11, &type, &val);
            if (ret != 0)
            {
                return ret;
            }
            if (*(void **)var->ptr != NULL)
            {
                heap_free(*(void **)var->ptr);
            }
            *(char **)var->ptr = vm_str_clone(vm, val);
            break;

        default:
            return 3;
        }
    }
done:
    return vm_val_release(vm, type, val);
}

/* 0x800A3B50 - Opcode 0x82: converte argumentos, invoca função C nativa e empilha retorno */
s32 vm_op_call_native(ScriptStack *vm)
{
    u16 moduleIdx;
    u16 nameIdx;
    u8 type;
    s32 val;
    s32 dummy;
    u8 retType;
    u32 rawRetType;
    s32 (*fn)(ScriptStack *, s32 *);
    s32 *args;
    u8 *namePstr;
    ScriptNativeFunc *func;
    u8 numPushed;
    u8 remaining;
    s32 i;
    u32 expectedType;
    s32 ret;

    ret = 0;
    vm->pc++;
    vm_read_u16(&moduleIdx, &vm->pc);
    vm_read_u16(&nameIdx, &vm->pc);

    namePstr = vm_pstr_table_get(vm->stringTable, nameIdx);
    if (namePstr == NULL)
    {
        return 0xC;
    }

    numPushed = *vm->pc++;
    func = (ScriptNativeFunc *)vm_find_native_obj(vm, moduleIdx, namePstr);
    remaining = numPushed;
    if (func == NULL)
    {
        return 0xD;
    }

    rawRetType = func->retType;
    retType = (u8)rawRetType;
    fn = func->fn;

    if (vm->unk5C0 == 0 && func->argCount < 0x21U)
    {
        args = (s32 *)vm->unk540;
        vm->unk5C0 = 1;
    }
    else
    {
        args = (s32 *)mem_alloc(func->argCount * 4);
    }

    for (i = 0; i < func->argCount; i++)
    {
        expectedType = func->argTypes[i];
        if (remaining != 0)
        {
            ret = vm_stack_peek(vm, &type, &val, remaining);
            if (ret != 0)
            {
                break;
            }
            remaining--;

            switch (expectedType)
            {
            case 0x11:
                if (type != 0x11)
                {
                    ret = vm_val_cast(vm, 0x11, &type, &val);
                    if (ret != 0)
                    {
                        return ret;
                    }
                    vm_stack_set_rel(vm, type, val, remaining + 1);
                }
                if (val < 0)
                {
                    args[i] = val;
                }
                else
                {
                    args[i] = (s32)vm_pstr_to_cstr(vm_pstr_table_get(vm->stringTable, val));
                    vm_val_release(vm, type, val);
                    vm_stack_set_rel(vm, type, args[i], remaining + 1);
                }
                break;
            case 0x0F:
                args[i] = 0;
                break;
            case 0x10:
            case 0x12:
            case 0x14:
                ret = vm_val_cast(vm, (u8)expectedType, &type, &val);
                if (ret != 0)
                {
                    return ret;
                }
                args[i] = val;
                break;
            default:
                if (expectedType == 0x13 && type == 6)
                {
                    args[i] = *(s32 *)val;
                    ret = 0;
                }
                else if (expectedType - 0x20 < 0xDFU && type == 0x0F)
                {
                    args[i] = 0;
                    ret = 0;
                }
                else if (expectedType - 0x20 < 0xDFU && type == 6)
                {
                    args[i] = *(s32 *)val;
                    ret = 0;
                }
                else if (expectedType == type)
                {
                    args[i] = val;
                    ret = 0;
                }
                else
                {
                    ret = 3;
                }
                break;
            }

            if (ret != 0)
            {
                break;
            }
        }
        else
        {
            args[i] = 0;
        }
    }

    if (remaining != 0 && ret == 0)
    {
        ret = 0xF;
    }

    if (ret == 0)
    {
        val = fn(vm, args);
    }

    if (args == (s32 *)vm->unk540)
    {
        vm->unk5C0 = 0;
    }
    else
    {
        heap_free(args);
    }

    if (ret != 0)
    {
        return ret;
    }

    while ((numPushed = numPushed - 1) != 0xFF)
    {
        vm_stack_pop(vm, &type, &dummy, 1);
    }

    if ((u8)(retType - 0x20) < 0xDFU || retType == 0x13)
    {
        ret = vm_ext_obj_wrap(&retType, (void **)&val);
        if (ret != 0)
        {
            return ret;
        }
        if (rawRetType & 0x100)
        {
            ((ScriptExtObj *)val)->refCount++;
        }
    }

    return vm_stack_push(vm, retType, val);
}
