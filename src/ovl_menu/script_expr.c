#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A0550..0x800A0F00 — Opcodes de orientação a objetos da VM (.osi)
 * (NEW, GET_METHOD, SET_FIELD, GET_FIELD, PAD_ARGS e variantes em `this`)
 * ============================================================================ */

void *mem_alloc(s32 size);

/* ----------------------------------------------------------------------------
 * 0x800A0550 - NEW_OBJ: instancia um objeto da classe `id` (tag 0x01),
 *              alocando campos (inicializados com 0 / NULL) e refCount = 1
 * ---------------------------------------------------------------------------- */
s32 vm_op_new_obj(ScriptStack *vm)
{
    u16 id;
    u8 *def;
    u8 count;
    ScriptObj *obj;

    vm->pc++;
    vm_read_u16(&id, &vm->pc);

    def = vm_get_class_def(vm, id);
    count = *def;
    obj = (ScriptObj *)mem_alloc(sizeof(ScriptObj) + count * sizeof(s32) + count);

    if (obj == NULL)
    {
        return 4;
    }

    obj->classDef = def;
    obj->classId = id;
    if (count != 0)
    {
        obj->fieldValues = (s32 *)(obj + 1);
        obj->fieldTypes = (u8 *)(obj->fieldValues + count);
        memset(obj->fieldValues, 0, count * sizeof(s32));
        memset(obj->fieldTypes, 0x0F, count);
    }
    else
    {
        obj->fieldValues = NULL;
        obj->fieldTypes = NULL;
    }

    obj->refCount = 1;
    return vm_stack_push(vm, 1, (s32)obj);
}

/* ----------------------------------------------------------------------------
 * 0x800A0640 - OBJ_GET_METHOD: faz pop de um ScriptObj, procura `methodId`
 *              na definição da classe e empilha o offset de bytecode (tag 0x10)
 * ---------------------------------------------------------------------------- */
s32 vm_op_obj_get_method(ScriptStack *vm)
{
    u8 objType;
    ScriptObj *obj;
    u16 methodId;
    u16 curMethodId;
    u8 *defPtr;
    s32 offset;
    u8 count;
    s32 ret;

    ret = vm_stack_pop(vm, &objType, (s32 *)&obj, 0);
    if (ret != 0)
    {
        return ret;
    }

    if (objType != 1)
    {
        return 0x10;
    }

    vm->pc++;
    vm_read_u16(&methodId, &vm->pc);

    defPtr = obj->classDef;
    ret = vm_val_release(vm, objType, (s32)obj);
    if (ret != 0)
    {
        return ret;
    }

    count = *defPtr++;
    while (--count != 0xFF)
    {
        defPtr += 2;
    }

    count = *defPtr++;
    while (--count != 0xFF)
    {
        vm_read_u16(&curMethodId, &defPtr);
        if (curMethodId == methodId)
        {
            vm_read_s32(&offset, &defPtr);
            return vm_stack_push(vm, 0x10, offset);
        }
        defPtr += 4;
    }

    return 0x14;
}

/* ----------------------------------------------------------------------------
 * 0x800A07B0 - OBJ_SET_FIELD: faz pop do objeto e do valor e grava no campo
 *              `fieldId` do objeto (liberando referência anterior do campo e do obj)
 * ---------------------------------------------------------------------------- */
s32 vm_op_obj_set_field(ScriptStack *vm)
{
    u8 objType;
    ScriptObj *obj;
    u16 fieldId;
    u16 curFieldId;
    u8 *defPtr;
    u8 valType;
    s32 val;
    u8 count;
    u16 idx;
    s32 ret;

    vm->pc++;

    ret = vm_stack_pop(vm, &objType, (s32 *)&obj, 0);
    if (ret != 0)
    {
        return ret;
    }

    if (objType != 1)
    {
        return 0x10;
    }

    vm_read_u16(&fieldId, &vm->pc);

    defPtr = obj->classDef;
    count = *defPtr++;
    idx = 0;

    while (--count != 0xFF)
    {
        vm_read_u16(&curFieldId, &defPtr);
        if (curFieldId == fieldId)
        {
            ret = vm_stack_pop(vm, &valType, &val, 0);
            if (ret != 0)
            {
                return ret;
            }

            ret = vm_val_release(vm, obj->fieldTypes[idx], obj->fieldValues[idx]);
            if (ret != 0)
            {
                return ret;
            }

            obj->fieldValues[idx] = val;
            obj->fieldTypes[idx] = valType;
            return vm_val_release(vm, objType, (s32)obj);
        }
        idx++;
    }

    return 0x14;
}

/* ----------------------------------------------------------------------------
 * 0x800A0914 - OBJ_GET_FIELD: faz pop do objeto, lê o campo `fieldId`,
 *              chama addRef, empilha o valor e libera a referência do objeto
 * ---------------------------------------------------------------------------- */
s32 vm_op_obj_get_field(ScriptStack *vm)
{
    u8 objType;
    s32 objVal;
    u16 fieldId;
    u16 curFieldId;
    u8 *defPtr;
    u8 valType;
    s32 val;
    ScriptObj *obj;
    u8 count;
    u16 idx;
    s32 ret;

    ret = vm_stack_pop(vm, &objType, &objVal, 0);
    if (ret != 0)
    {
        return ret;
    }

    if (objType != 1)
    {
        return 0x10;
    }

    vm->pc++;
    obj = (ScriptObj *)objVal;
    vm_read_u16(&fieldId, &vm->pc);

    defPtr = ((ScriptObj *)objVal)->classDef;
    count = *defPtr++;
    idx = 0;

    while (--count != 0xFF)
    {
        vm_read_u16(&curFieldId, &defPtr);
        if (curFieldId == fieldId)
        {
            val = obj->fieldValues[idx];
            valType = obj->fieldTypes[idx];

            ret = vm_val_add_ref(vm, &valType, &val);
            if (ret != 0)
            {
                return ret;
            }

            ret = vm_stack_push(vm, valType, val);
            if (ret != 0)
            {
                return ret;
            }

            return vm_val_release(vm, objType, objVal);
        }
        idx++;
    }

    return 0x14;
}

/* ----------------------------------------------------------------------------
 * 0x800A0A6C - CHECK_PAD_ARGS: verifica se o frame atual não excede `targetCount`
 *              argumentos e preenche os faltantes com NULL (tag 0x0F)
 * ---------------------------------------------------------------------------- */
s32 vm_op_check_pad_args(ScriptStack *vm)
{
    u8 targetCount;
    u8 curCount;
    s32 ret;

    vm->pc += 2;
    targetCount = vm->pc[-1];
    curCount = vm->typeTop - vm->frameTypes;

    if (curCount > targetCount)
    {
        return 0xF;
    }

    while (curCount < targetCount)
    {
        ret = vm_stack_push(vm, 0x0F, 0);
        if (ret != 0)
        {
            return ret;
        }
        curCount++;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A0B04 - THIS_SET_FIELD: grava no campo `fieldId` do objeto `this`
 *              (local 0 do frame atual) usando o valor no topo da pilha
 * ---------------------------------------------------------------------------- */
s32 vm_op_this_set_field(ScriptStack *vm)
{
    u8 objType;
    ScriptObj *obj;
    u16 fieldId;
    u16 curFieldId;
    u8 *defPtr;
    u8 valType;
    s32 val;
    u8 count;
    u16 idx;
    s32 ret;

    vm->pc++;

    ret = vm_local_get(vm, &objType, (s32 *)&obj, 0);
    if (ret != 0)
    {
        return ret;
    }

    if (objType != 1)
    {
        return 0x10;
    }

    vm_read_u16(&fieldId, &vm->pc);

    defPtr = obj->classDef;
    count = *defPtr++;
    idx = 0;

    while (--count != 0xFF)
    {
        vm_read_u16(&curFieldId, &defPtr);
        if (curFieldId == fieldId)
        {
            ret = vm_stack_pop(vm, &valType, &val, 0);
            if (ret != 0)
            {
                return ret;
            }

            ret = vm_val_release(vm, obj->fieldTypes[idx], obj->fieldValues[idx]);
            if (ret != 0)
            {
                return ret;
            }

            obj->fieldValues[idx] = val;
            obj->fieldTypes[idx] = valType;
            return 0;
        }
        idx++;
    }

    return 0x14;
}

/* ----------------------------------------------------------------------------
 * 0x800A0C58 - THIS_GET_FIELD: lê o campo `fieldId` do objeto `this` (local 0),
 *              chama addRef e empilha o valor
 * ---------------------------------------------------------------------------- */
s32 vm_op_this_get_field(ScriptStack *vm)
{
    u8 objType;
    s32 objVal;
    u16 fieldId;
    u16 curFieldId;
    u8 *defPtr;
    u8 valType;
    s32 val;
    ScriptObj *obj;
    u8 count;
    u16 idx;
    s32 ret;

    ret = vm_local_get(vm, &objType, &objVal, 0);
    if (ret != 0)
    {
        return ret;
    }

    if (objType != 1)
    {
        return 0x10;
    }

    vm->pc++;
    obj = (ScriptObj *)objVal;
    vm_read_u16(&fieldId, &vm->pc);

    defPtr = ((ScriptObj *)objVal)->classDef;
    count = *defPtr++;
    idx = 0;

    while (--count != 0xFF)
    {
        vm_read_u16(&curFieldId, &defPtr);
        if (curFieldId == fieldId)
        {
            val = obj->fieldValues[idx];
            valType = obj->fieldTypes[idx];

            ret = vm_val_add_ref(vm, &valType, &val);
            if (ret != 0)
            {
                return ret;
            }

            return vm_stack_push(vm, valType, val);
        }
        idx++;
    }

    return 0x14;
}

/* ----------------------------------------------------------------------------
 * 0x800A0D98 - THIS_GET_METHOD: procura `methodId` no objeto `this` (local 0)
 *              e empilha o offset de bytecode (tag 0x10)
 * ---------------------------------------------------------------------------- */
s32 vm_op_this_get_method(ScriptStack *vm)
{
    u8 objType;
    ScriptObj *obj;
    u16 methodId;
    u16 curMethodId;
    u8 *defPtr;
    s32 offset;
    u8 count;
    s32 ret;

    ret = vm_local_get(vm, &objType, (s32 *)&obj, 0);
    if (ret != 0)
    {
        return ret;
    }

    if (objType != 1)
    {
        return 0x10;
    }

    vm->pc++;
    vm_read_u16(&methodId, &vm->pc);

    defPtr = obj->classDef;
    count = *defPtr++;
    while (--count != 0xFF)
    {
        defPtr += 2;
    }

    count = *defPtr++;
    while (--count != 0xFF)
    {
        vm_read_u16(&curMethodId, &defPtr);
        if (curMethodId == methodId)
        {
            vm_read_s32(&offset, &defPtr);
            return vm_stack_push(vm, 0x10, offset);
        }
        defPtr += 4;
    }

    return 0x14;
}
