#include "types.h"
#include "script_vm.h"
#include "include_asm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A85A0..0x800A99A0 — Runtime central da VM (.osi), vm_error e vm_register_func
 * ============================================================================ */

typedef struct ScriptTypeEntry
{
    struct ScriptTypeEntry *next; /* 0x00 */
    void *dtor;                   /* 0x04 */
    u8 type;                      /* 0x08 */
    u8 pad9[3];                   /* 0x09 */
} ScriptTypeEntry;

typedef struct ScriptNativeVarEntry
{
    void *next; /* 0x00 */
    char *name; /* 0x04 */
    u32 type;   /* 0x08 */
    void *ptr;  /* 0x0C */
} ScriptNativeVarEntry;

typedef struct ScriptNativeFuncEntry
{
    struct ScriptNativeFuncEntry *next; /* 0x00 */
    const char *name;                   /* 0x04 */
    void *fn;                           /* 0x08 */
    s32 retType;                        /* 0x0C */
    u8 argCount;                        /* 0x10 */
    u8 pad11[3];                        /* 0x11 */
    s32 *argTypes;                      /* 0x14 */
} ScriptNativeFuncEntry;

typedef struct ScriptObjNode
{
    u16 classId;   /* 0x00 */
    u16 pad02;     /* 0x02 */
    void **values; /* 0x04 */
    u8 *types;     /* 0x08 */
    u8 *classDef;  /* 0x0C */
} ScriptObjNode;

typedef struct ScriptArrNode
{
    u16 pad00;     /* 0x00 */
    u16 count;     /* 0x02 */
    void *unk04;   /* 0x04 */
    void **values; /* 0x08 */
    u8 *types;     /* 0x0C */
} ScriptArrNode;

typedef struct ScriptRtList
{
    struct ScriptRtList *next;
} ScriptRtList;

typedef struct ScriptRtGlobals
{
    OSMesgQueue mq;                   /* 0x00 */
    OSMesg msg;                       /* 0x18 */
    ScriptRtList *vars[32];           /* 0x1C */
    ScriptNativeFuncEntry *funcs[32]; /* 0x9C */
} ScriptRtGlobals;

extern u8 D_80076210[];
extern ScriptRtGlobals D_80076DD8;
extern u8 D_80076EF4[32][20];
extern ScriptTypeEntry *D_80077174;
extern s32 D_80077178;

void func_80004C1C(void *);
void heap_free(void *);
void *mem_alloc(s32);
void *memcpy(void *, const void *, u32);
s32 strcmp(const char *, const char *);
char *strcpy(char *, const char *);
s32 func_8000EEA4(s32, s32 *, s32 *);
void func_8002B740(s32);
void func_8002BA24(s32, s32);
s32 func_8002B4C0(s32);
void func_8002BB30(s32, u32);
void func_8002BCFC(s32, u32);
void func_8002BB90(s32, u32);
void func_8002BC00(s32, f32, s32);
void func_8002BC70(s32, u32);
void func_8002BE74(s32);
void func_8002BE98(s32);
s32 func_8002BAD8(s32);
u32 func_80010BBC(s32);
void func_80010C04(s32, s32);
s32 func_80020980(void);

s32 vm_error();
s32 vm_register_func(const char *module, const char *name, void *fn, s32 retType, s32 argCount, ...);
s32 vm_register_type(void *dtor, s32 *outType);
s32 vm_exec(ScriptStack *vm);

/* 0x800A85A0 - Aguarda frames do Scheduler e libera dados de música */
void sound_free_song(s32 arg0)
{
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    func_80004C1C(D_80076210);
    if (arg0 != 0)
    {
        heap_free((void *)arg0);
    }
}

/* 0x800A8630 - Carrega arquivo de música do UFS e sincroniza cache */
s32 sound_load_song_data(s32 arg0)
{
    s32 sp10;
    s32 sp14;

    if (func_8000EEA4(arg0, &sp10, &sp14) == 0)
    {
        osWritebackDCacheAll();
        return sp10;
    }
    return 0;
}

/* 0x800A8664 - Sound.PlaySfx(sfxId) */
void sound_play_sfx(ScriptStack *vm, s32 *args)
{
    func_8002B740(args[0]);
}

/* 0x800A8680 - Sound.LoadSong(filename) */
void sound_load_song(ScriptStack *vm, s32 *args)
{
    sound_load_song_data(args[0]);
}

/* 0x800A869C - Destrutor de objeto Song na VM */
s32 sound_song_dtor(ScriptStack *vm, s32 *args)
{
    sound_free_song(args[0]);
    return 0;
}

/* 0x800A86BC - Destrutor de handle Sfx/Song na VM */
s32 sound_sfx_dtor(ScriptStack *vm, s32 *args)
{
    if (args[0] != 0)
    {
        func_8002BA24(args[0], 0);
    }
    return 0;
}

/* 0x800A86E8 - Sound.PlaySong(song) */
s32 sound_play_song(ScriptStack *vm, s32 *args)
{
    if (args[0] != 0)
    {
        return func_8002B4C0(args[0]);
    }
    return 0;
}

/* 0x800A8710 - Sound.Volume(handle, 0..255) */
s32 sound_set_volume(ScriptStack *vm, s32 *args)
{
    s32 handle;
    u32 val;

    handle = args[0];
    if (handle != 0)
    {
        val = (u32)args[1];
        if (val < 0x100U)
        {
            func_8002BB30(handle, val);
        }
        else
        {
            vm_error(vm, "Argument out of range (volume not 0-255)");
        }
    }
    return 0;
}

/* 0x800A8768 - Sound.Reverb(handle, 0..255) */
s32 sound_set_reverb(ScriptStack *vm, s32 *args)
{
    s32 handle;
    u32 val;

    handle = args[0];
    if (handle != 0)
    {
        val = (u32)args[1];
        if (val < 0x100U)
        {
            func_8002BCFC(handle, val);
        }
        else
        {
            vm_error(vm, "Argument out of range (reverb not 0-127)");
        }
    }
    return 0;
}

/* 0x800A87C0 - Sound.Pan(handle, 0..255) */
s32 sound_set_pan(ScriptStack *vm, s32 *args)
{
    s32 handle;
    u32 val;

    handle = args[0];
    if (handle != 0)
    {
        val = (u32)args[1];
        if (val < 0x100U)
        {
            func_8002BB90(handle, val);
        }
        else
        {
            vm_error(vm, "Argument out of range (pan not 0-255)");
        }
    }
    return 0;
}

/* 0x800A8818 - Sound.Frequency(handle, -127..127) */
s32 sound_set_frequency(ScriptStack *vm, s32 *args)
{
    s32 handle;
    f32 freq;

    handle = args[0];
    freq = ((f32 *)args)[1];
    if (handle != 0)
    {
        if (freq > 127.0f || freq < -127.0f)
        {
            vm_error(vm, "Argument out of range (frequency offset not -127 - 127)");
        }
        else
        {
            func_8002BC00(handle, (f32)((u32 *)args)[1], (s32)vm);
        }
    }
    return 0;
}

/* 0x800A88E0 - Sound.Tempo(handle, 0..255) */
s32 sound_set_tempo(ScriptStack *vm, s32 *args)
{
    s32 handle;
    u32 val;

    handle = args[0];
    if (handle != 0)
    {
        val = (u32)args[1];
        if (val < 0x100U)
        {
            func_8002BC70(handle, val);
        }
        else
        {
            vm_error(vm, "Argument out of range (frequency offset not 0 - 255)");
        }
    }
    return 0;
}

/* 0x800A8938 - Sound.Pause(handle) */
s32 sound_pause(ScriptStack *vm, s32 *args)
{
    if (args[0] != 0)
    {
        func_8002BE74(args[0]);
    }
    return 0;
}

/* 0x800A8964 - Sound.UnPause(handle) */
s32 sound_unpause(ScriptStack *vm, s32 *args)
{
    if (args[0] != 0)
    {
        func_8002BE98(args[0]);
    }
    return 0;
}

/* 0x800A8990 - Sound.Done(handle) */
s32 sound_is_done(ScriptStack *vm, s32 *args)
{
    if (args[0] != 0)
    {
        return func_8002BAD8(args[0]) != 0;
    }
    return 0;
}

/* 0x800A89BC - Registra todas as funções nativas do módulo "Sound" */
void sound_register_bindings(void)
{
    s32 songType;
    s32 sfxType;

    vm_register_type(sound_song_dtor, &songType);
    vm_register_type(sound_sfx_dtor, &sfxType);
    vm_register_func("Sound", "LoadSong", sound_load_song, songType, 1, 0x11);
    vm_register_func("Sound", "PlaySfx", sound_play_sfx, sfxType, 1, 0x10);
    vm_register_func("Sound", "PlaySong", sound_play_song, sfxType, 1, songType);
    vm_register_func("Sound", "Volume", sound_set_volume, 0x10, 2, sfxType, 0x10);
    vm_register_func("Sound", "Reverb", sound_set_reverb, 0x10, 2, sfxType, 0x10);
    vm_register_func("Sound", "Pan", sound_set_pan, 0x10, 2, sfxType, 0x10);
    vm_register_func("Sound", "Frequency", sound_set_frequency, 0x10, 2, sfxType, 0x12);
    vm_register_func("Sound", "Tempo", sound_set_tempo, 0x10, 2, sfxType, 0x10);
    vm_register_func("Sound", "Pause", sound_pause, 0x10, 1, sfxType);
    vm_register_func("Sound", "UnPause", sound_unpause, 0x10, 1, sfxType);
    vm_register_func("Sound", "Done", sound_is_done, 0x10, 1, sfxType);
}

/* 0x800A8BF0 - Random.SeedChannel(seed) */
s32 random_seed_channel(ScriptStack *vm, s32 *args)
{
    s32 seed = args[0];

    if (seed == 0)
    {
        s32 r;
        do
        {
            r = func_80020980();
        } while (r == 0);
        func_80010C04(3, r);
    }
    else
    {
        func_80010C04(3, seed);
    }
    return 0;
}

/* 0x800A8C30 - Random.GetNumber(min, max) */
s32 random_get_number(ScriptStack *vm, s32 *args)
{
    s32 range;

    range = (args[1] - args[0]) + 1;
    if (range <= 0)
    {
        vm_error(vm, "Random number error (parameter1 must be <= parameter2)");
        return 0;
    }
    return (s32)((func_80010BBC(3) % (u32)range) + args[0]);
}

/* 0x800A8CAC - Registra todas as funções nativas do módulo "Random" */
void random_register_bindings(void)
{
    vm_register_func("Random", "SeedChannel", random_seed_channel, 0x10, 1, 0x10);
    vm_register_func("Random", "GetNumber", random_get_number, 0x10, 2, 0x10, 0x10);
}

/* 0x800A8D30 - Loop principal (dispatch) de execução de bytecode da VM (.osi) */
s32 vm_exec(ScriptStack *vm)
{
    s32 ret;

    for (;;)
    {
        switch (*vm->pc)
        {
        case 0xFF:
            ret = vm_op_halt(vm);
            break;
        case 0x50:
            ret = vm_op_call(vm);
            break;
        case 0x52:
            ret = vm_op_return(vm);
            break;
        case 0x45:
            ret = vm_op_push_zero(vm);
            break;
        case 0x43:
            ret = vm_op_push_i8(vm);
            break;
        case 0x42:
            ret = vm_op_push_i16(vm);
            break;
        case 0x40:
            ret = vm_op_push_i32(vm);
            break;
        case 0x44:
            ret = vm_op_push_f32(vm);
            break;
        case 0x46:
            ret = vm_op_push_str_idx(vm);
            break;
        case 0x23:
            ret = vm_op_push_null_n(vm);
            break;
        case 0x22:
            ret = vm_op_store_var(vm);
            break;
        case 0x21:
            ret = vm_op_load_var(vm);
            break;
        case 0x24:
            ret = vm_op_inc_var(vm);
            break;
        case 0x25:
            ret = vm_op_inc_var_alt(vm);
            break;
        case 0x70:
            ret = vm_op_add(vm);
            break;
        case 0x71:
            ret = vm_op_sub(vm);
            break;
        case 0x72:
            ret = vm_op_mul(vm);
            break;
        case 0x73:
            ret = vm_op_div(vm);
            break;
        case 0x75:
            ret = vm_op_mod(vm);
            break;
        case 0x74:
            ret = vm_op_pow(vm);
            break;
        case 0x64:
            ret = vm_op_ge(vm);
            break;
        case 0x63:
            ret = vm_op_le(vm);
            break;
        case 0x62:
            ret = vm_op_gt(vm);
            break;
        case 0x61:
            ret = vm_op_lt(vm);
            break;
        case 0x60:
            ret = vm_op_eq(vm);
            break;
        case 0x6A:
            ret = vm_op_and(vm);
            break;
        case 0x6B:
            ret = vm_op_or(vm);
            break;
        case 0x6D:
            ret = vm_op_bit_and(vm);
            break;
        case 0x6E:
            ret = vm_op_bit_or(vm);
            break;
        case 0x6C:
            ret = vm_op_not(vm);
            break;
        case 0x7A:
            ret = vm_op_inc(vm);
            break;
        case 0x7B:
            ret = vm_op_dec(vm);
            break;
        case 0x47:
            ret = vm_op_push_null(vm);
            break;
        case 0x30:
            ret = vm_op_pop(vm);
            break;
        case 0x31:
            ret = vm_op_pop_n(vm);
            break;
        case 0x53:
            ret = vm_op_jz(vm);
            break;
        case 0x54:
            ret = vm_op_jump(vm);
            break;
        case 0x32:
            ret = vm_op_swap(vm);
            break;
        case 0x33:
            ret = vm_op_pick(vm);
            break;
        case 0x34:
            ret = vm_op_dup_n(vm);
            break;
        case 0x35:
            ret = vm_op_dup(vm);
            break;
        case 0x80:
            ret = vm_op_get_native_var(vm);
            break;
        case 0x81:
            ret = vm_op_set_native_var(vm);
            break;
        case 0x82:
            ret = vm_op_call_native(vm);
            break;
        case 0x13:
            ret = vm_op_new_obj(vm);
            break;
        case 0x12:
            ret = vm_op_obj_get_method(vm);
            break;
        case 0x10:
            ret = vm_op_obj_set_field(vm);
            break;
        case 0x11:
            ret = vm_op_obj_get_field(vm);
            break;
        case 0x14:
            ret = vm_op_check_pad_args(vm);
            break;
        case 0x15:
            ret = vm_op_this_set_field(vm);
            break;
        case 0x16:
            ret = vm_op_this_get_field(vm);
            break;
        case 0x17:
            ret = vm_op_this_get_method(vm);
            break;
        case 0x90:
            ret = vm_op_array_new(vm);
            break;
        case 0x91:
            ret = vm_op_array_get(vm);
            break;
        case 0x92:
            ret = vm_op_array_len(vm);
            break;
        case 0x93:
            ret = vm_op_array_set(vm);
            break;
        case 0x94:
            ret = vm_op_array_append(vm);
            break;
        case 0x95:
            ret = vm_op_array_remove(vm);
            break;
        case 0x96:
            ret = vm_op_array_insert(vm);
            break;
        case 0x48:
            ret = vm_op_push_rgba8888(vm);
            break;
        case 0xA0:
            ret = vm_op_color_set_r(vm);
            break;
        case 0xA1:
            ret = vm_op_color_set_g(vm);
            break;
        case 0xA2:
            ret = vm_op_color_set_b(vm);
            break;
        case 0xA3:
            ret = vm_op_color_set_a(vm);
            break;
        case 0xA4:
            ret = vm_op_color_get_r(vm);
            break;
        case 0xA5:
            ret = vm_op_color_get_g(vm);
            break;
        case 0xA6:
            ret = vm_op_color_get_b(vm);
            break;
        case 0xA7:
            ret = vm_op_color_get_a(vm);
            break;
        default:
            continue;
        }

        if (ret != 0)
        {
            break;
        }
    }

    return ret;
}

s32 vm_error(ScriptStack *vm)
{
    vm->pc = vm->types;
    return 0;
}

/* 0x800A91CC - Inicializa tabelas globais de módulos, funções e tipos nativos da VM */
s32 vm_runtime_init(void)
{
    s32 i;
    s32 j;

    osCreateMesgQueue(&D_80076DD8.mq, &D_80076DD8.msg, 1);
    for (i = 0; i < 32; i++)
    {
        D_80076DD8.funcs[i] = NULL;
        D_80076DD8.vars[i] = NULL;
    }
    D_80077174 = NULL;
    D_80077178 = 0x20;
    for (j = 0x26C; j >= 0; j -= 0x14)
    {
        ((u8 *)D_80076EF4)[j] = 0;
    }
    return 0;
}

/* 0x800A9258 - Libera todas as listas de módulos, funções e destrutores da VM */
s32 vm_runtime_shutdown(void)
{
    s32 i;
    ScriptRtList *node;
    ScriptRtList **head;

    for (i = 0; i < 32; i++)
    {
        while (D_80076DD8.vars[i] != NULL)
        {
            node = D_80076DD8.vars[i];
            D_80076DD8.vars[i] = node->next;
            heap_free(node);
        }
        while (D_80076DD8.funcs[i] != NULL)
        {
            node = (ScriptRtList *)D_80076DD8.funcs[i];
            D_80076DD8.funcs[i] = (ScriptNativeFuncEntry *)node->next;
            heap_free(node);
        }
    }

    node = (ScriptRtList *)&D_80077174; /* reaproveita node para sair em a0 */
    if (node->next != NULL)
    {
        head = (ScriptRtList **)node;
        do
        {
            node = *head;
            *head = node->next;
            heap_free(node);
        } while (*head != NULL);
    }
    return 0;
}

/* 0x800A9324 - Registra novo tipo externo (tag >= 0x20) e seu destrutor */
s32 vm_register_type(void *dtor, s32 *outType)
{
    ScriptTypeEntry *entry;
    s32 *counter;

    entry = mem_alloc(sizeof(ScriptTypeEntry));
    if (entry == NULL)
    {
        return 4;
    }

    entry->dtor = dtor;
    counter = &D_80077178;
    entry->type = (u8)(*counter)++;
    *outType = entry->type;
    entry->next = D_80077174;
    D_80077174 = entry;

    if ((u32)(*counter - 1) >= 0xFFU)
    {
        heap_free(entry);
        return 0x18;
    }
    return 0;
}

/* 0x800A93C0 - Registra destrutor da tag 0x13 (StringTable) */
s32 vm_register_strtable_dtor(void *dtor)
{
    ScriptTypeEntry *entry;
    ScriptTypeEntry **head;

    entry = mem_alloc(sizeof(ScriptTypeEntry));
    if (entry == NULL)
    {
        return 4;
    }

    head = &D_80077174;
    entry->dtor = dtor;
    entry->type = 0x13;
    entry->next = *head;
    *head = entry;
    return 0;
}

/* 0x800A941C - Registra variável C nativa acessível via opcode 0x80/0x81 */
s32 vm_register_var(const char *module, char *name, void *ptr, s32 type)
{
    ScriptNativeVarEntry *entry;
    s32 ret;

    entry = mem_alloc(sizeof(ScriptNativeVarEntry));
    if (entry == NULL)
    {
        return 4;
    }
    entry->name = name;
    entry->type = type;
    entry->ptr = ptr;
    ret = vm_register_native((ScriptEntry *)entry, (s8 *)module);
    if (ret != 0)
    {
        heap_free(entry);
    }
    return ret;
}

s32 vm_register_func(const char *module, const char *name, void *fn, s32 retType, s32 argCount, ...)
{
    ScriptNativeFuncEntry *entry;
    s32 *argTypes;
    s32 i;

    entry = mem_alloc(argCount * 4 + sizeof(ScriptNativeFuncEntry));
    argTypes = (s32 *)(entry + 1);
    if (entry == NULL)
    {
        return 4;
    }
    entry->argCount = (u8)argCount;
    entry->name = name;
    entry->fn = fn;
    entry->retType = retType;
    entry->argTypes = argTypes;
    memcpy(argTypes, &argCount + 1, argCount * 4);

    for (i = 0; i < 32; i++)
    {
        if (strcmp(module, (const char *)D_80076EF4[i]) == 0)
        {
            break;
        }
    }
    if (i == 32)
    {
        for (i = 0; i < 32; i++)
        {
            if (D_80076EF4[i][0] == '\0')
            {
                strcpy((char *)D_80076EF4[i], module);
                break;
            }
        }
    }
    entry->next = D_80076DD8.funcs[i];
    D_80076DD8.funcs[i] = entry;
    return 0;
}

/* 0x800A95F8 - Cria instância da VM e carrega arquivo .osi */
s32 vm_open_osi(u8 *data, ScriptStack **outVm)
{
    s32 ret;

    ret = vm_create(outVm);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_load_osi(*outVm, data);
    if (ret != 0)
    {
        vm_destroy(*outVm);
        return ret;
    }
    return 0;
}

/* 0x800A9668 - Resolve módulos, posiciona na função inicial e executa vm_exec() */
s32 vm_run_entry(s8 *entryName, ScriptStack *vm)
{
    s32 ret;

    vm_resolve_modules(vm);
    ret = vm_set_entry_func(vm, entryName);
    if (ret != 0)
    {
        return ret;
    }
    ret = vm_exec(vm);
    if (ret == 1)
    {
        ret = 0;
    }
    return ret;
}

/* 0x800A96D0 - Destrói uma instância da VM */
void vm_close(ScriptStack *vm)
{
    vm_destroy(vm);
}

/* 0x800A96EC - Atalho completo: abre .osi, executa função de entrada e fecha */
void vm_exec_osi(s8 *entryName, u8 *data)
{
    ScriptStack *vm;

    if (vm_open_osi(data, &vm) == 0 && vm_run_entry(entryName, vm) == 0)
    {
        vm_close(vm);
    }
}

/* 0x800A973C - Converte PCs em offsets relativos e libera o buffer .osi da RAM */
void vm_unload_code(ScriptStack *vm)
{
    s32 *vals;
    u8 *types;

    types = vm->types;
    vals = vm->values;
    vm->pc = (u8 *)((s32)vm->pc - (s32)vm->codeBase);
    while (types != vm->typeTop)
    {
        if (*types == 2)
        {
            *vals -= (s32)vm->codeBase;
        }
        types++;
        vals++;
    }
    heap_free(vm->codeBase);
    vm->codeBase = NULL;
}

/* 0x800A97BC - Atualiza recursivamente ponteiros classDef após recarregar .osi */
void vm_rebind_class_defs(ScriptStack *vm, u8 type, void *ptr)
{
    s32 i;
    ScriptArrNode *arr;
    ScriptObjNode *obj;
    u8 *types;
    void **vals;

    if (type == 5)
    {
        arr = (ScriptArrNode *)ptr;
        types = arr->types;
        vals = arr->values;
        for (i = 0; i < arr->count; i++, vals++, types++)
        {
            vm_rebind_class_defs(vm, *types, *vals);
        }
    }
    else if (type == 1)
    {
        obj = (ScriptObjNode *)ptr;
        types = obj->types;
        vals = obj->values;
        obj->classDef = vm_get_class_def(vm, obj->classId);
        for (i = 0; i < *obj->classDef; i++, types++, vals++)
        {
            vm_rebind_class_defs(vm, *types, *vals);
        }
    }
}

/* 0x800A98AC - Recarrega buffer .osi na RAM e restaura PCs e ponteiros de classe */
s32 vm_reload_code(ScriptStack *vm, u8 *data)
{
    s32 ret;
    u8 *types;
    s32 *vals;
    s32 i;
    u8 type;

    vm->codeBase = data;
    ret = vm_parse_osi_header(vm, data);
    types = vm->types;
    vals = vm->values;
    vm->pc = (u8 *)((s32)vm->pc + (s32)vm->codeBase);
    while (types != vm->typeTop)
    {
        type = *types;
        if (type == 2)
        {
            *vals = (s32)(*vals + (s32)vm->codeBase);
        }
        else
        {
            vm_rebind_class_defs(vm, type, (void *)*vals);
        }
        types++;
        vals++;
    }
    types = vm->globalTypes;
    vals = vm->globalValues;
    for (i = 0; i < vm->globalCount; i++, types++, vals++)
    {
        vm_rebind_class_defs(vm, *types, (void *)*vals);
    }
    return ret;
}
