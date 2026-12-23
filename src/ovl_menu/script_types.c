#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x8009F0F0..0x8009FCA0 — Sistema de tipos, arrays, strings, GC (addRef/decRef)
 *                          e conversões (cast) da VM (.osi)
 * ============================================================================ */

extern ScriptDestructor *D_80077174; /* Lista de destrutores de objetos externos (tag 0x06) */

void *mem_alloc(s32 size);
void heap_free(void *ptr);
s32 sprintf(char *buf, const char *fmt, ...);    /* sprintf */
s32 strlen(const char *str);                    /* strlen */
void *memcpy(void *dst, const void *src, u32 size);    /* memcpy */
char *strcpy(char *dst, const char *src);       /* strcpy */
char *strcat(char *dst, const char *src);       /* strcat */
s32 atoi(const char *str);                    /* atoi */
char *itoa(s32 value, char *buf, s32 radix);  /* itoa */

#define COLOR_5551_TO_8888(dst, src)                                                      \
    do                                                                                    \
    {                                                                                     \
        u32 _c = (u32)(src);                                                              \
        u32 _r = ((_c >> 11) << 27) | (((_c >> 6) & 0x1F) << 19) | ((_c << 10) & 0xF800); \
        if (_c & 1)                                                                       \
        {                                                                                 \
            _r |= 0xFF;                                                                   \
        }                                                                                 \
        (dst) = _r;                                                                       \
    } while (0)

#define COLOR_8888_TO_5551(dst, src)                                                           \
    do                                                                                         \
    {                                                                                          \
        u32 _c = (u32)(src);                                                                   \
        (dst) = ((_c >> 16) & 0xF800) | ((_c >> 13) & 0x7C0) | ((_c >> 10) & 0x3E) | (_c & 1); \
    } while (0)

/* ----------------------------------------------------------------------------
 * 0x8009F0F0 - Expande a capacidade de um ScriptArray em +16 elementos
 * ---------------------------------------------------------------------------- */
s32 vm_array_grow(ScriptArray *arr)
{
    s32 *oldValues;
    u8 *oldTypes;

    if (arr->capacity + 0x10 > 0xFDE8)
    {
        return 0x17;
    }

    oldValues = arr->values;
    oldTypes = arr->types;
    arr->capacity += 0x10;
    arr->values = (s32 *)mem_alloc(arr->capacity * 5);
    if (arr->values == NULL)
    {
        return 4;
    }

    arr->types = (u8 *)(arr->values + arr->capacity);
    if (oldValues != NULL)
    {
        memcpy(arr->values, oldValues, arr->count * sizeof(s32));
        memcpy(arr->types, oldTypes, arr->count);
        heap_free(oldValues);
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F1AC - Reduz a capacidade de um ScriptArray em -16 elementos
 * ---------------------------------------------------------------------------- */
s32 vm_array_shrink(ScriptArray *arr)
{
    s32 *newValues;
    u8 *newTypes;

    if (arr->count >= arr->capacity - 0x10)
    {
        return 0;
    }

    arr->capacity -= 0x10;
    newValues = (s32 *)mem_alloc(arr->capacity * 5);
    if (newValues == NULL)
    {
        return 4;
    }

    memcpy(newValues, arr->values, arr->capacity * sizeof(s32));
    heap_free(arr->values);
    arr->values = newValues;

    newTypes = (u8 *)(newValues + arr->capacity);
    if (newTypes == NULL)
    {
        return 4;
    }

    memcpy(newTypes, arr->types, arr->capacity);
    heap_free(arr->types);
    arr->types = newTypes;

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F270 - addRef: retém/clona um valor da VM (duplica strings dinâmicas
 *              em RAM e incrementa refCount de objetos, extObjs e arrays)
 * ---------------------------------------------------------------------------- */
s32 vm_val_add_ref(ScriptStack *stack, u8 *type, s32 *value)
{
    char *str;

    switch (*type)
    {
    case 0x11:
        str = (char *)*value;
        if ((s32)str < 0)
        {
            *value = (s32)mem_alloc(strlen(str) + 1);
            strcpy((char *)*value, str);
        }
        return 0;
    case 1:
        ((ScriptObj *)*value)->refCount++;
        break;
    case 6:
        ((ScriptExtObj *)*value)->refCount++;
        break;
    case 5:
        ((ScriptArray *)*value)->refCount++;
        break;
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F344 - Encapsula um ponteiro C nativo em um ScriptExtObj (tag 0x06)
 * ---------------------------------------------------------------------------- */
s32 vm_ext_obj_wrap(u8 *type, void **ptr)
{
    ScriptExtObj *extObj;

    extObj = (ScriptExtObj *)mem_alloc(sizeof(ScriptExtObj));
    if (extObj == NULL)
    {
        return 4;
    }

    extObj->dataPtr = *ptr;
    extObj->origType = *type;
    extObj->refCount = 1;
    extObj->flags = 0;
    *ptr = extObj;
    *type = 6;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F3B4 - decRef / destrutor: libera strings dinâmicas e decrementa o
 *              refCount de arrays, objetos externos (chamando callback) e
 *              ScriptObj (liberando campos recursivamente ao zerar)
 * ---------------------------------------------------------------------------- */
s32 vm_val_release(ScriptStack *stack, u8 type, s32 value)
{
    s32 i;
    u8 count;
    ScriptArray *arr;
    ScriptObj *obj;
    ScriptExtObj *ext;
    ScriptDestructor *node;
    void (*cb)(ScriptStack *, void *);

    if (type == 0x10 || type == 0x12)
    {
        return 0;
    }

    switch (type)
    {
    case 0x11:
        if (value < 0)
        {
            heap_free((void *)value);
        }
        return 0;
    case 5:
        arr = (ScriptArray *)value;
        arr->refCount--;
        if (arr->refCount == 0)
        {
            for (i = 0; i < arr->count; i++)
            {
                vm_val_release(stack, arr->types[i], arr->values[i]);
            }
            if (arr->values != NULL)
            {
                heap_free(arr->values);
            }
            if (!(value & 0x40000000))
            {
                heap_free(arr);
            }
        }
        break;
    case 6:
        ((ScriptExtObj *)value)->refCount--;
        if (((ScriptExtObj *)value)->refCount == 0)
        {
            node = D_80077174;
            cb = NULL;
            while (node != NULL)
            {
                if (node->type == ((ScriptExtObj *)value)->origType)
                {
                    cb = node->callback;
                }
                node = node->next;
            }
            if (cb != NULL)
            {
                cb(stack, (void *)value);
            }
            heap_free((void *)value);
        }
        break;
    case 1:
        ((ScriptObj *)value)->refCount--;
        if (((ScriptObj *)value)->refCount == 0)
        {
            count = *vm_get_class_def(stack, ((ScriptObj *)value)->classId);
            i = 0;
            while (--count != 0xFF)
            {
                vm_val_release(stack, ((ScriptObj *)value)->fieldTypes[i], ((ScriptObj *)value)->fieldValues[i]);
                i++;
            }
            heap_free((void *)value);
        }
        break;
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F5D4 - Clona uma string da VM (se < 0 é char* em RAM; senão é índice
 *              na tabela de Pascal strings `stringTable`)
 * ---------------------------------------------------------------------------- */
char *vm_str_clone(ScriptStack *stack, s32 strRef)
{
    char *res;

    if (strRef < 0)
    {
        res = (char *)mem_alloc(strlen((char *)strRef) + 1);
        strcpy(res, (char *)strRef);
        return res;
    }
    return vm_pstr_to_cstr(vm_pstr_table_get(stack->stringTable, strRef));
}

/* ----------------------------------------------------------------------------
 * 0x8009F640 - Concatena duas strings da VM (cada uma pode ser char* ou índice)
 * ---------------------------------------------------------------------------- */
char *vm_str_concat(ScriptStack *stack, s32 strRef1, s32 strRef2)
{
    s32 free1 = 0;
    s32 free2 = 0;
    s32 len1;
    char *res;

    if ((strRef1 & 0x80000000) == 0)
    {
        free1++;
        strRef1 = (s32)vm_pstr_to_cstr(vm_pstr_table_get(stack->stringTable, strRef1));
    }
    if ((strRef2 & 0x80000000) == 0)
    {
        u8 *tmp = vm_pstr_table_get(stack->stringTable, strRef2);
        free2 = 1;
        strRef2 = (s32)vm_pstr_to_cstr(tmp);
    }
    len1 = strlen((char *)strRef1);
    res = (char *)mem_alloc(len1 + strlen((char *)strRef2) + 1);
    if (res == NULL)
    {
        return NULL;
    }

    strcpy(res, (char *)strRef1);
    strcat(res, (char *)strRef2);
    if (free1)
    {
        heap_free((void *)strRef1);
    }
    if (free2)
    {
        heap_free((void *)strRef2);
    }
    return res;
}

/* ----------------------------------------------------------------------------
 * 0x8009F748 - Converte um float para string alocada com formato "%1.2f"
 * ---------------------------------------------------------------------------- */
char *vm_float_to_str(f32 val)
{
    char buf[0x38];
    char *res;

    sprintf(buf, "%1.2f", val);
    res = (char *)mem_alloc(strlen(buf) + 1);
    strcpy(res, buf);
    return res;
}

/* ----------------------------------------------------------------------------
 * 0x8009F7A4 - Verifica se uma Pascal string representa um inteiro válido
 *              (sinal '-' opcional seguido apenas de dígitos '0'..'9')
 * ---------------------------------------------------------------------------- */
s32 vm_pstr_is_int(ScriptStack *stack, s32 strRef)
{
    u8 *ptr;
    u8 len;

    if (strRef < 0)
    {
        ptr = (u8 *)strRef;
    }
    else
    {
        ptr = vm_pstr_table_get(stack->stringTable, strRef);
    }
    len = *ptr++;
    if (len != 0 && *ptr == '-')
    {
        len--;
        ptr++;
    }

    while (len != 0)
    {
        if (*ptr < '0' || *ptr > '9')
        {
            break;
        }
        len--;
        ptr++;
    }

    return len == 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009F824 - Converte uma string da VM para inteiro (atoi)
 * ---------------------------------------------------------------------------- */
s32 vm_str_to_int(ScriptStack *stack, s32 strRef)
{
    s32 freeStr = 0;
    s32 res;
    char *s;

    if (strRef < 0)
    {
        s = (char *)strRef;
    }
    else
    {
        freeStr = 1;
        s = vm_pstr_to_cstr(vm_pstr_table_get(stack->stringTable, strRef));
    }

    res = atoi(s);
    if (freeStr)
    {
        heap_free(s);
    }
    return res;
}

/* ----------------------------------------------------------------------------
 * 0x8009F894 - Converte um inteiro para string decimal alocada (itoa base 10)
 * ---------------------------------------------------------------------------- */
char *vm_int_to_str(s32 val)
{
    char buf[0x38];
    char *res;

    itoa(val, buf, 10);
    res = (char *)mem_alloc(strlen(buf) + 1);
    strcpy(res, buf);
    return res;
}

/* ----------------------------------------------------------------------------
 * 0x8009F8E0 - Converte uma Pascal string (1º byte = tamanho) para C string
 *              alocada na heap terminada em '\0'
 * ---------------------------------------------------------------------------- */
char *vm_pstr_to_cstr(u8 *pstr)
{
    char *res;

    res = (char *)mem_alloc(*pstr + 1);
    memcpy(res, pstr + 1, *pstr);
    res[*pstr] = 0;
    return res;
}

/* ----------------------------------------------------------------------------
 * 0x8009F938 - Conversão de tipos (cast) da VM entre:
 *              int (0x10), string (0x11), float (0x12),
 *              RGBA5551 (0x14) e RGBA8888 (0x15)
 * ---------------------------------------------------------------------------- */
s32 vm_val_cast(ScriptStack *vm, u8 targetType, u8 *type, s32 *val)
{
    s32 tmp;
    f32 ftmp;

    if (targetType == *type)
    {
        return 0;
    }

    switch (targetType)
    {
    case 0x10:
    {
        s32 out;

        switch (*type)
        {
        case 0x0F:
            *val = 0;
            *type = 0x10;
            return 0;
        case 0x12:
            tmp = (s32) * (f32 *)val;
            *val = *(s32 *)&tmp;
            *type = 0x10;
            return 0;
        case 0x11:
            if (!vm_pstr_is_int(vm, *val))
            {
                return 0xE;
            }
            tmp = vm_str_to_int(vm, *val);
            vm_val_release(vm, *type, *val);
            out = *(s32 *)&tmp;
            break;
        case 0x15:
            *type = 0x10;
            return 0;
        case 0x14:
        {
            u32 c = (u32)*val;
            out = ((c >> 11) << 27) | (((c >> 6) & 0x1F) << 19) | ((c << 10) & 0xF800);
            if (c & 1)
            {
                out |= 0xFF;
            }
            break;
        }
        default:
            return 0xE;
        }
        *val = out;
        *type = 0x10;
        return 0;
    }
    case 0x11:
        switch (*type)
        {
        case 0x0F:
            *val = (s32)mem_alloc(2);
            *(char *)*val = *"";
            *type = 0x11;
            return 0;
        case 0x10:
            *val = (s32)vm_int_to_str(*val);
            *type = 0x11;
            return 0;
        case 0x12:
            return 3;
        default:
            return 0xE;
        }
    case 0x12:
        switch (*type)
        {
        case 0x10:
            ftmp = (f32)*val;
            break;
        case 0x0F:
            ftmp = 0.0f;
            break;
        default:
            return 0xE;
        }
        *val = *(s32 *)&ftmp;
        *type = 0x12;
        return 0;
    case 0x15:
        switch (*type)
        {
        case 0x11:
            *val = (s32)vm_int_to_str(*val);
            *type = 0x11;
            return 0;
        case 0x14:
            *type = 0x15;
            COLOR_5551_TO_8888(*val, *val);
            return 0;
        case 0x10:
            *type = 0x15;
            return 0;
        default:
            return 0xE;
        }
    case 0x14:
        switch (*type)
        {
        case 0x10:
        case 0x15:
        {
            u32 c;
            *type = 0x14;
            c = *val;
            *val = ((c >> 16) & 0xF800) | ((c >> 13) & 0x7C0) | ((c >> 10) & 0x3E) | (c & 1);
            return 0;
        }
        case 0x11:
            COLOR_8888_TO_5551(*val, *val);
            *val = (s32)vm_int_to_str(*val);
            *type = 0x11;
            return 0;
        default:
            return 0xE;
        }

    default:
        return 0xE;
    }
}
