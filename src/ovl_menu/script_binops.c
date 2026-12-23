#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A1AF0..0x800A37F0 — Opcodes binários, comparação e strings da VM (.osi)
 * ============================================================================ */

void heap_free(void *ptr);
s32 strcmp(const char *s1, const char *s2);
f64 pow(f64 x, f64 y);

/* 0x800A1AF0 - Opcode 0x6D: AND bit a bit (&) */
s32 vm_op_bit_and(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        err = 0;
    }

    if (err == 9)
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        err = vm_val_cast(vm, 0x10, &type2, &val2);
        if (err != 0)
        {
            return 9;
        }
        resType = 0x10;
        resVal = val1 & val2;
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A1C30 - Opcode 0x6E: OR bit a bit (|) */
s32 vm_op_bit_or(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF && type2 == type1)
    {
        resType = 0xF;
        err = 0;
    }

    if (err == 9)
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        err = vm_val_cast(vm, 0x10, &type2, &val2);
        if (err != 0)
        {
            return 9;
        }
        resType = 0x10;
        resVal = val1 | val2;
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A1D74 - Opcode 0x70: soma (int/float) ou concatenação de strings (+) */
s32 vm_op_add(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    f32 fRes;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF && type2 == 0x11)
    {
        resType = type2;
        resVal = (s32)vm_str_clone(vm, val2);
        err = 0;
        type2 = 0xF;
    }
    if (type2 == 0xF && type1 == 0x11)
    {
        resType = type1;
        resVal = (s32)vm_str_clone(vm, val1);
        err = 0;
        type1 = 0xF;
    }
    if (type1 == 0xF && type2 == 0x10)
    {
        resType = 0x10;
        resVal = val2;
        err = 0;
    }
    if (type2 == 0xF && type1 == 0x10)
    {
        resType = 0x10;
        resVal = val1;
        err = 0;
    }
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        resVal = 0;
        err = 0;
    }

    if (type1 == 0x11 && type2 == 0x10)
    {
        err = 0;
        resType = 0x11;
        val2 = (s32)vm_int_to_str(val2);
        type2 = 0x11;
        resVal = (s32)vm_str_concat(vm, val1, val2);
    }
    else if (type1 == 0x11 && type2 == 0x12)
    {
        err = 0;
        resType = 0x11;
        val2 = (s32)vm_float_to_str(*(f32 *)&val2);
        type2 = 0x11;
        resVal = (s32)vm_str_concat(vm, val1, val2);
    }
    else if (type1 == 0x10 && type2 == 0x11)
    {
        err = 0;
        resType = 0x11;
        val1 = (s32)vm_int_to_str(val1);
        type1 = 0x11;
        resVal = (s32)vm_str_concat(vm, val1, val2);
    }
    else if (type1 == 0x11 && type2 == 0x11)
    {
        err = 0;
        resType = 0x11;
        resVal = (s32)vm_str_concat(vm, val1, val2);
    }

    if (err == 9)
    {
        if (type1 == 0x12 || type2 == 0x12)
        {
            if (vm_val_cast(vm, 0x12, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x12, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            fRes = *(f32 *)&val1 + *(f32 *)&val2;
            resVal = *(s32 *)&fRes;
            resType = 0x12;
        }
        else
        {
            if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x10, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            resType = 0x10;
            resVal = val1 + val2;
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A20F4 - Opcode 0x71: subtração (int/float) (-) */
s32 vm_op_sub(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    f32 fRes;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if ((type1 == 0xF) & (type1 == 0x10))
    {
        resType = 0x10;
        err = 0;
        resVal = -val2;
    }
    if (type2 == 0xF && type1 == 0x10)
    {
        resType = 0x10;
        resVal = val1;
        err = 0;
    }
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        resVal = 0;
        err = 0;
    }

    if (err == 9)
    {
        if (type1 == 0x12 || type2 == 0x12)
        {
            if (vm_val_cast(vm, 0x12, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x12, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            fRes = *(f32 *)&val1 - *(f32 *)&val2;
            resVal = *(s32 *)&fRes;
            resType = 0x12;
        }
        else
        {
            if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x10, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            resType = 0x10;
            resVal = val1 - val2;
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A22FC - Opcode 0x72: multiplicação (int/float) (*) */
s32 vm_op_mul(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    f32 fRes;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        err = 0;
    }

    if (err == 9)
    {
        if (type1 == 0x12 || type2 == 0x12)
        {
            if (vm_val_cast(vm, 0x12, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x12, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            fRes = *(f32 *)&val1 * *(f32 *)&val2;
            resVal = *(s32 *)&fRes;
            resType = 0x12;
        }
        else
        {
            if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x10, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            resType = 0x10;
            resVal = val1 * val2;
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A24B4 - Opcode 0x73: divisão (int/float) (/) */
s32 vm_op_div(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    f32 fRes;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        err = 0;
    }

    if (err == 9)
    {
        if (type1 == 0x12 || type2 == 0x12)
        {
            if (vm_val_cast(vm, 0x12, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x12, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            if (*(f32 *)&val2 == 0.0f)
            {
                resType = 0xF;
                resVal = 0;
            }
            else
            {
                fRes = *(f32 *)&val1 / *(f32 *)&val2;
                resVal = *(s32 *)&fRes;
                resType = 0x12;
            }
        }
        else
        {
            if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x10, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            if (val2 == 0)
            {
                resType = 0xF;
                resVal = 0;
            }
            else
            {
                resType = 0x10;
                resVal = val1 / val2;
            }
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A26C0 - Opcode 0x75: resto da divisão inteira (%) */
s32 vm_op_mod(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        err = 0;
    }

    if (err == 9)
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        err = vm_val_cast(vm, 0x10, &type2, &val2);
        if (err != 0)
        {
            return 9;
        }
        if (val2 == 0)
        {
            resType = 0xF;
            resVal = 0;
        }
        resType = 0x10;
        resVal = val1 % val2;
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A2830 - Opcode 0x74: potenciação (int/float via pow) */
s32 vm_op_pow(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    f32 fRes;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }

    err = 9;
    if (type1 == 0xF || type2 == 0xF)
    {
        resType = 0xF;
        err = 0;
    }

    if (err == 9)
    {
        if (type1 == 0x12 || type2 == 0x12)
        {
            if (vm_val_cast(vm, 0x12, &type1, &val1) != 0)
            {
                return 9;
            }
            err = vm_val_cast(vm, 0x12, &type2, &val2);
            if (err != 0)
            {
                return 9;
            }
            fRes = (f32)pow((f64) * (f32 *)&val1, (f64) * (f32 *)&val2);
            resVal = *(s32 *)&fRes;
        }
        else
        {
            if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
            {
                return 9;
            }
            if (vm_val_cast(vm, 0x10, &type2, &val2) != 0)
            {
                return 9;
            }
            resVal = 1;
            while (val2 != 0)
            {
                resVal *= val1;
                val2--;
            }
            resType = 0x10;
            err = 0;
        }
    }

    if (type1 == 0x10 && type2 == 0x10)
    {
        resVal = 1;
        while (val2 != 0)
        {
            resVal *= val1;
            val2--;
        }
        resType = 0x10;
        err = 0;
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A2A5C - Opcode 0x64: comparação maior ou igual (>=) */
s32 vm_op_ge(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }
    err = 9;
    if (type1 == type2)
    {
        resType = 0x10;
        resVal = (type2 == 0xF);
        err = 0;
        if (type2 == 0x10 && val1 >= val2)
        {
            resVal = 1;
        }
        if (type1 == 0x12 && *(f32 *)&val1 >= *(f32 *)&val2)
        {
            resVal = 1;
        }
    }
    else if (type1 != 0xF && type2 != 0xF)
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        if (vm_val_cast(vm, 0x10, &type2, &val2) != 0)
        {
            return 9;
        }
        if (val1 >= val2)
        {
            resVal = 1;
        }
        err = 0;
    }
    else
    {
        resVal = 0;
        err = 0;
    }
    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A2C24 - Opcode 0x63: comparação menor ou igual (<=) */
s32 vm_op_le(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }
    err = 9;
    if (type1 == type2)
    {
        err = 0;
        resVal = (type2 == 0xF);
        resType = 0x10;
        if (type2 == 0x10 && val1 <= val2)
        {
            resVal = 1;
        }
        if (type1 == 0x12 && *(f32 *)&val1 <= *(f32 *)&val2)
        {
            resVal = 1;
        }
    }
    else if (type1 != 0xF && type2 != 0xF)
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        if (vm_val_cast(vm, 0x10, &type2, &val2) != 0)
        {
            return 9;
        }
        if (val1 <= val2)
        {
            resVal = 1;
        }
        err = 0;
    }
    else
    {
        resVal = 0;
        err = 0;
    }
    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A2DEC - Opcode 0x62: comparação maior que (>) */
s32 vm_op_gt(ScriptStack *vm)
{
    s32 err;
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }
    err = 9;
    if (type1 == type2)
    {
        err = 0;
        resVal = 0;
        resType = 0x10;
        if (type1 == 0x10)
        {
            resVal = (val1 > val2);
        }
        if (type1 == 0x12 && *(f32 *)&val1 > *(f32 *)&val2)
        {
            resVal = 1;
        }
    }
    else
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        err = vm_val_cast(vm, 0x10, &type2, &val2);
        if (err != 0)
        {
            return 9;
        }
        if (val1 > val2)
        {
            resVal = 1;
        }
    }
    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A2F84 - Opcode 0x61: comparação menor que (<) */
s32 vm_op_lt(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    resVal = 0;
    resType = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }
    err = 9;
    if (type1 == type2)
    {
        resType = 0x10;
        err = 0;
        if (type1 == 0x10)
        {
            resVal = (val1 < val2);
        }
        if (type1 == 0x12 && *(f32 *)&val1 < *(f32 *)&val2)
        {
            resVal = 1;
        }
    }
    else
    {
        if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
        {
            return 9;
        }
        err = vm_val_cast(vm, 0x10, &type2, &val2);
        if (err != 0)
        {
            return 9;
        }
        if (val1 < val2)
        {
            resVal = 1;
        }
    }
    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A3118 - Opcode 0x60: comparação de igualdade (int/float/string/null) (==) */
s32 vm_op_eq(ScriptStack *vm)
{
    s32 err;
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 resVal;
    u8 resType;

    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    if (err != 0)
    {
        return err;
    }
    resVal = 0;

    resType = 0x10;
    if (type1 == type2)
    {
        resVal = (type2 == 0xF);
        if (type2 == 0x10 && val1 == val2)
        {
            resVal = 1;
        }
        if (type1 == 0x12 && *(f32 *)&val1 == *(f32 *)&val2)
        {
            resVal = 1;
        }
        if (type1 == 0x11)
        {
            char *s1;
            char *s2;
            s32 free1;
            s32 free2;

            free1 = 0;
            if (val1 == val2)
            {
                resVal = 1;
            }
            else
            {
                free2 = 0;
                if (val1 < 0)
                {
                    s1 = (char *)val1;
                }
                else
                {
                    free1 = 1;
                    s1 = vm_pstr_to_cstr(vm_pstr_table_get(vm->stringTable, val1));
                }
                {
                    if (val2 < 0)
                    {
                        s2 = val2;
                    }
                    else
                    {
                        s2 = vm_pstr_to_cstr(vm_pstr_table_get(vm->stringTable, val2));
                        free2 = 1;
                    }
                }
                if (strcmp(s1, s2) == 0)
                {
                    resVal = 1;
                }
                if (free1 != 0)
                {
                    heap_free(s1);
                }
                if (free2 != 0)
                {
                    heap_free(s2);
                }
            }
        }
    }
    else
    {
        err = 9;
        if (type1 == 0xF)
        {
            err = 0;
        }
        else if (type2 == 0xF)
        {
            err = 0;
        }
        else
        {
            if (vm_val_cast(vm, 0x10, &type1, &val1) != 0)
            {
                return 9;
            }
            if (vm_val_cast(vm, 0x10, &type2, &val2) != 0)
            {
                return 9;
            }
            if (val1 == val2)
            {
                resVal = 1;
                err = 0;
            }
            else
            {
                err = 0;
            }
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A337C - Opcode 0x6A: AND lógico (&&) */
s32 vm_op_and(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    resVal = 1;
    if (err != 0)
    {
        return err;
    }

    resType = 0x10;
    if (type1 == 0xF || type2 == 0xF)
    {
        resVal = 0;
    }

    if (resVal == 1)
    {
        err = vm_val_cast(vm, 0x10, &type1, &val1);
        if (err != 0)
        {
            return err;
        }
        resVal = (val1 != 0);
        if (resVal == 1)
        {
            err = vm_val_cast(vm, 0x10, &type2, &val2);
            if (err != 0)
            {
                return err;
            }
            resVal = (val2 != 0);
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A34C4 - Opcode 0x6B: OR lógico (||) */
s32 vm_op_or(ScriptStack *vm)
{
    u8 type2;
    s32 val2;
    u8 type1;
    s32 val1;
    s32 err;
    s32 resVal;
    u8 resType;

    vm->pc++;
    err = vm_stack_pop(vm, &type2, &val2, 0);
    if (err != 0)
    {
        return err;
    }
    err = vm_stack_pop(vm, &type1, &val1, 0);
    resVal = 0;
    if (err != 0)
    {
        return err;
    }

    err = vm_val_cast(vm, 0x10, &type1, &val1);
    resType = 0x10;
    if (err != 0)
    {
        return err;
    }
    if (val1 != 0)
    {
        resVal = 1;
    }
    if (resVal == 0)
    {
        err = vm_val_cast(vm, 0x10, &type2, &val2);
        if (err != 0)
        {
            return err;
        }
        if (val2 != 0)
        {
            resVal = 1;
        }
    }

    if (err == 0)
    {
        err = vm_val_release(vm, type1, val1);
        if (err == 0)
        {
            err = vm_val_release(vm, type2, val2);
            if (err == 0)
            {
                return vm_stack_push(vm, resType, resVal);
            }
        }
    }
    return err;
}

/* 0x800A3600 - Opcode 0x6C: negação lógica (!) */
s32 vm_op_not(ScriptStack *vm)
{
    u8 type;
    s32 val;
    s32 err;

    type = 0;
    val = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type, &val, 1);
    if (err != 0)
    {
        return err;
    }
    if (vm_val_cast(vm, 0x10, &type, &val) != 0)
    {
        return 9;
    }
    if (val != 0)
    {
        val = 0;
    }
    else
    {
        val = 1;
    }
    err = vm_stack_push(vm, type, val);
    if (err != 0)
    {
        return err;
    }
    return 0;
}

/* 0x800A36AC - Opcode 0x7A: incremento no topo da pilha (+1) */
s32 vm_op_inc(ScriptStack *vm)
{
    u8 type;
    s32 val;
    s32 err;

    type = 0;
    val = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type, &val, 1);
    if (err != 0)
    {
        return err;
    }
    if (vm_val_cast(vm, 0x10, &type, &val) != 0)
    {
        return 9;
    }
    val++;
    err = vm_stack_push(vm, type, val);
    if (err != 0)
    {
        return err;
    }
    return 0;
}

/* 0x800A3748 - Opcode 0x7B: decremento no topo da pilha (-1) */
s32 vm_op_dec(ScriptStack *vm)
{
    u8 type;
    s32 val;
    s32 err;

    type = 0;
    val = 0;
    vm->pc++;
    err = vm_stack_pop(vm, &type, &val, 1);
    if (err != 0)
    {
        return err;
    }
    if (vm_val_cast(vm, 0x10, &type, &val) != 0)
    {
        return 9;
    }
    val--;
    err = vm_stack_push(vm, type, val);
    if (err != 0)
    {
        return err;
    }
    return 0;
}
