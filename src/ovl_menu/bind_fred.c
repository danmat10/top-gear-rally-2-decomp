#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A7680..0x800A85A0 — Módulo nativo "FredObject" (modelos 3D .f3d) da VM
 * (Load, Draw, ScaleDraw, AnimateTextureCoords, AttachBia, ...)
 * ============================================================================ */

typedef struct
{
    void *f3d; /* 0x00 */
    void *tex; /* 0x04 */
    void *vtx; /* 0x08 */
    void *bia; /* 0x0C */
} FredObject;

typedef union
{
    f32 f;
    s32 i;
} FloatBits;

typedef struct
{
    /* 0x00 */ FredObject *obj;
    /* 0x04 */ f32 rotX;
    /* 0x08 */ f32 rotY;
    /* 0x0C */ f32 rotZ;
    /* 0x10 */ FloatBits posX;
    /* 0x14 */ FloatBits posY;
    /* 0x18 */ FloatBits posZ;
    /* 0x1C */ f32 anim1;
    /* 0x20 */ f32 anim2;
    /* 0x24 */ f32 anim3;
    /* 0x28 */ f32 anim4;
    /* 0x2C */ FloatBits pivotX;
    /* 0x30 */ FloatBits pivotY;
    /* 0x34 */ FloatBits pivotZ;
    /* 0x38 */ f32 scaleX;
    /* 0x3C */ f32 scaleY;
    /* 0x40 */ f32 scaleZ;
    /* 0x44 */ s32 alpha;
    /* 0x48 */ s32 flags;
} FredDrawArgs; /* size = 0x4C */

typedef struct
{
    u32 w0;
    u32 w1;
} GfxCmd;

/* .rodata do módulo (0x800ACDD8..0x800ACF90) — strings nomeadas p/ casar com o objdiff */
const char D_800ACDD8[] = "%s.mtl";
const char D_800ACDE0[] = "%s.tex";
const char D_800ACDE8[] = "TEX|MTL cant be found in UFS";
const char D_800ACE08[] = "%s.mpa";
const char D_800ACE10[] = "MPA cant be found in UFS";
const char D_800ACE2C[] = "MTL cant be found in UFS";
const char D_800ACE48[] = "%s.vtx";
const char D_800ACE50[] = "VTX cant be found in UFS";
const char D_800ACE6C[] = "%s.f3d";
const char D_800ACE74[] = ".F3D file could not be retrieved from UFS";
const char D_800ACEA0[] = "alpha needs to be between 0 and 255\n";
const char D_800ACEC8[] = ".BIA File Could not be retrieved from UFS";
const char D_800ACEF4[] = "%s could not be retrieved from UFS";
const char D_800ACF18[] = "FredObject";
const char D_800ACF24[] = "Load";
const char D_800ACF2C[] = "Draw";
const char D_800ACF34[] = "ScaleDraw";
const char D_800ACF40[] = "AnimateTextureCoords";
const char D_800ACF58[] = "AttachBia";
const char D_800ACF64[] = "GetVTX";
const char D_800ACF6C[] = "SetVTX";
const char D_800ACF74[] = "LoadVTX";
const char D_800ACF7C[] = "WipeVTX";
/* Padding ate 0x800ACF90 (o proximo .rodata comeca alinhado a 16 bytes) */
const u8 D_800ACF84[0xC] = {0};

extern GfxCmd *D_80076DD4;
extern s16 D_8003EFB0;
extern u8 *D_800761AC;
extern s32 D_800AE1FC;
extern s32 D_800AE200;

void *mem_alloc(s32 size);
void heap_free(void *ptr);
s32 func_8000B2B4(void *mtl, void *mpa);
void func_8000B7F8(GfxCmd **glist, void *f3d, void *tex, void *vtx, s32 arg4);
void func_8000B9D0(void *vtx, s32 idx, s32 u, s32 v);
void func_8000E69C(void *mtx, f32 x, f32 y, f32 z);
s32 func_8000EEA4(const char *name, void **outPtr, u32 *outSize);
void func_8001DD60(void *src, void *dst);
void func_8001DFE0(void *a, void *b, void *dst);
void func_8001E170(void *a, void *b, void *dst);
void func_8001FAFC(void *mtx, f32 a, f32 b, f32 c, f32 d);
void func_80021C90(void *mtx, f32 x, f32 y, f32 z);
void func_80021D10(void *mtx, f32 x, f32 y, f32 z, f32 s, f32 rx, f32 ry, f32 rz);
void func_80021EE8(void *mtx, f32 x, f32 y, f32 z, f32 s, f32 rx, f32 ry, f32 rz);
s32 sprintf(char *buf, const char *fmt, ...);
void vm_error(ScriptStack *vm, const char *msg);
void vm_register_type(void *dtor, s32 *outType);
void vm_register_func(const char *module, const char *name, void *fn, s32 retType, s32 numArgs, ...);
void func_800B271C(void *bia, void *f3d, void *tex, void *vtx, s32 a, s32 b);
void func_800B2A18(void *bia);
s32 func_800B3044(void *bia, void *mtx, GfxCmd **glist);

FredObject *fred_load(ScriptStack *vm, s32 *args)
{
    char buf1[0x18];
    char buf2[0x18];
    u32 size;
    void *mpa;
    void *mtl;
    FredObject *obj;
    s16 mode;
    const char *name;
    const char *mtlName;
    const char *fmt;

    mode = args[0];
    name = (const char *)args[1];
    mtlName = (const char *)args[2];
    obj = (FredObject *)mem_alloc(sizeof(FredObject));
    obj->bia = NULL;

    if (mode == 0 || mode == 2)
    {
        if (mode == 2)
        {
            sprintf(buf1, D_800ACDD8, name);
        }
        else
        {
            sprintf(buf1, D_800ACDE0, name);
        }
        if ((s16)func_8000EEA4(buf1, &obj->tex, &size) != 0)
        {
            vm_error(vm, D_800ACDE8);
            return NULL;
        }
    }
    else
    {
        sprintf(buf1, D_800ACE08, name);
        if ((s16)func_8000EEA4(buf1, &mpa, &size) != 0)
        {
            vm_error(vm, D_800ACE10);
            return NULL;
        }
        sprintf(buf2, D_800ACDD8, mtlName);
        if ((s16)func_8000EEA4(buf2, &mtl, &size) != 0)
        {
            vm_error(vm, D_800ACE2C);
            return NULL;
        }
        obj->tex = (void *)func_8000B2B4(mtl, mpa);
        heap_free(mtl);
        heap_free(mpa);
    }

    sprintf(buf1, D_800ACE48, name);
    if ((s16)func_8000EEA4(buf1, &obj->vtx, &size) != 0)
    {
        vm_error(vm, D_800ACE50);
        return NULL;
    }

    sprintf(buf1, D_800ACE6C, name);
    if ((s16)func_8000EEA4(buf1, &obj->f3d, &size) != 0)
    {
        vm_error(vm, D_800ACE74);
        return NULL;
    }

    return obj;
}

/* 0x800A7880 - Destrutor de FredObject na VM */
s32 fred_dtor(ScriptStack *vm, FredObject **args)
{
    FredObject *obj = *args;

    if (obj->bia != NULL)
    {
        func_800B2A18(obj->bia);
        heap_free(obj->bia);
    }
    heap_free(obj->f3d);
    heap_free(obj->tex);
    if (obj->vtx != NULL)
    {
        heap_free(obj->vtx);
    }
    heap_free(obj);
    return 0;
}

s32 fred_scale_draw(ScriptStack *vm, FredDrawArgs *args);

/* 0x800A78EC - FredObject.Draw(obj, pivX, pivY, pivZ, posX, posY, posZ, alpha, flags) */
void fred_draw(ScriptStack *vm, s32 *args)
{
    FredDrawArgs draw;

    draw.obj = (FredObject *)args[0];
    draw.rotX = 0.0f;
    draw.rotY = 0.0f;
    draw.rotZ = 0.0f;
    draw.posX.i = args[4];
    draw.posY.i = args[5];
    draw.posZ.i = args[6];
    draw.anim1 = 0.0f;
    draw.pivotX.i = args[1];
    draw.pivotY.i = args[2];
    draw.pivotZ.i = args[3];
    draw.alpha = args[7];
    draw.flags = args[8];
    draw.anim2 = 0.0f;
    draw.anim4 = 0.0f;
    draw.anim3 = 1.0f;
    draw.scaleX = 1.0f;
    draw.scaleY = 1.0f;
    draw.scaleZ = 1.0f;
    fred_scale_draw(vm, &draw);
}

static inline void gcmd(u32 w0, u32 w1)
{
    GfxCmd *_g = D_80076DD4++;
    _g->w0 = w0;
    _g->w1 = w1;
}

#define GCMD(a, b) gcmd((a), (b))

/* 0x800A7980 - FredObject.ScaleDraw(...): configura RDP/RSP, matrizes e renderiza modelo 3D */
s32 fred_scale_draw(ScriptStack *vm, FredDrawArgs *args)
{
    u8 mtx1[0x40];
    u8 mtx2[0x40];
    u8 mtx3[0x40];
    u8 mtx4[0x40];
    u8 mtx5[0x40];
    FredObject *obj;
    f32 rx, ry, rz;
    f32 px, py, pz;
    f32 anim1, anim2;
    f32 anim3, anim4;
    f32 pivX, pivY, pivZ;
    f32 sx, sy, sz;
    u32 alpha;
    s32 flags;
    s32 flags2;
    s32 ret;
    void *dstMtx;

    obj = args->obj;
    rx = args->rotX;
    ry = args->rotY;
    rz = args->rotZ;
    px = args->posX.f;
    py = args->posY.f;
    pz = args->posZ.f;
    anim1 = args->anim1;
    anim2 = args->anim2;
    anim3 = args->anim3;
    anim4 = args->anim4;
    pivX = args->pivotX.f;
    pivY = args->pivotY.f;
    pivZ = args->pivotZ.f;
    sx = args->scaleX;
    sy = args->scaleY;
    sz = args->scaleZ;
    alpha = args->alpha;
    flags = args->flags;
    flags2 = flags;

    if (alpha >= 0x100U)
    {
        vm_error(vm, D_800ACEA0);
    }

    GCMD(0xE3000A01, 0x00000000);
    GCMD(0xE3000800, 0x00800000);
    GCMD(0xE2001E01, 0x00000000);
    GCMD(0xD9000000, 0x00000000);
    GCMD(0xD7000002, 0x80008000);
    GCMD(0xE3000D01, 0x00000000);
    GCMD(0xE3000C00, 0x00080000);
    GCMD(0xE3001402, 0x00000C00);

    if (alpha == 0xFF)
    {
        if (flags & 0x60)
        {
            GCMD(0xFC121824, 0xFF33FFFF);
        }
        else
        {
            GCMD(0xFCFFFFFF, 0xFFFCF279);
        }

        if (flags2 & 1)
        {
            if (flags2 & 2)
            {
                if (flags2 & 4)
                {
                    GCMD(0xE200001C, 0x00504DD8);
                }
                else
                {
                    GCMD(0xE200001C, 0x00504E50);
                }
            }
            else if (flags2 & 4)
            {
                GCMD(0xE200001C, 0x00552078);
            }
            else
            {
                GCMD(0xE200001C, 0x00552230);
            }
        }
        else if (flags2 & 4)
        {
            GCMD(0xE200001C, 0x00552048);
        }
        else
        {
            GCMD(0xE200001C, 0x0F0A4000);
        }
    }
    else
    {
        GCMD(0xFA000000, alpha & 0xFF);

        if (flags & 0x60)
        {
            GCMD(0xFC121624, 0xFF2FFFFF);
        }
        else if (flags & 0x80)
        {
            GCMD(0xFB000000, (0xFF - alpha) & 0xFF);
            GCMD(0xFCFFD3FF, 0xFFA4F67B);
        }
        else
        {
            GCMD(0xFCFF97FF, 0xFF2CFE7F);
        }

        if (flags2 & 1)
        {
            if (flags2 & 2)
            {
                if (flags2 & 4)
                {
                    GCMD(0xE200001C, 0x00504DD8);
                }
                else
                {
                    GCMD(0xE200001C, 0x00504E50);
                }
            }
            else if (flags2 & 4)
            {
                GCMD(0xE200001C, 0x005041F8);
            }
            else
            {
                GCMD(0xE200001C, 0x00504070);
            }
        }
        else if (flags2 & 4)
        {
            GCMD(0xE200001C, 0x005041C8);
        }
        else
        {
            GCMD(0xE200001C, 0x00504240);
        }
    }

    if (flags2 & 8)
    {
        GCMD(0xE3001201, 0x00000000);
    }
    else if (flags2 & 0x10)
    {
        GCMD(0xE3001201, 0x00003000);
    }
    else
    {
        GCMD(0xE3001201, 0x00002000);
    }

    GCMD(0xE3000F00, 0x00000000);

    if (flags2 & 1)
    {
        GCMD(0xD9FFFFFF, 0x00200005);
    }
    else
    {
        GCMD(0xD9FFFFFF, 0x00200004);
    }

    if (flags2 & 0x20)
    {
        GCMD(0xD9FFFFFF, 0x00020000);
    }

    if (sx * sy * sz < 0.0f)
    {
        GCMD(0xD9FFFFFF, 0x00000400);
    }
    else
    {
        GCMD(0xD9FFFFFF, 0x00000200);
    }

    dstMtx = D_800761AC + (D_8003EFB0 << 6);
    D_8003EFB0++;

    if (flags2 & 0x1000)
    {
        func_8000E69C(mtx4, px, py, pz);
        func_80021D10(mtx5, 0.0f, 0.0f, 0.0f, 1.0f, rx, ry, rz);
        func_8001DFE0(mtx4, mtx5, mtx4);
        func_8001DD60(mtx4, dstMtx);
    }
    else
    {
        func_80021EE8(dstMtx, px, py, pz, 1.0f, rx, ry, rz);
    }

    func_8001FAFC(mtx2, anim1, anim2, anim3, anim4);
    func_8001E170(dstMtx, mtx2, dstMtx);
    func_80021EE8(mtx3, 0.0f, 0.0f, 0.0f, 1.0f, pivX, pivY, pivZ);
    func_8001E170(dstMtx, mtx3, dstMtx);
    func_80021C90(mtx1, sx, sy, sz);
    func_8001E170(mtx1, dstMtx, dstMtx);

    if (obj->bia == NULL)
    {
        GCMD(0xDA380003, (u32)dstMtx);
        func_8000B7F8(&D_80076DD4, obj->f3d, obj->tex, obj->vtx, 0);
        ret = 0;
    }
    else
    {
        ret = func_800B3044(obj->bia, dstMtx, &D_80076DD4) & 0xFFFF;
    }
    flags = 0;
    return ret;
}

/* 0x800A8164 - FredObject.AttachBia(obj, filename): anexa animação .bia ao modelo */
void fred_attach_bia(ScriptStack *vm, s32 *args)
{
    u32 size;
    FredObject *obj = (FredObject *)args[0];

    if (func_8000EEA4((const char *)args[1], &obj->bia, &size) != 0)
    {
        vm_error(vm, D_800ACEC8);
    }
    func_800B271C(obj->bia, obj->f3d, obj->tex, obj->vtx, 0, 0x1000);
}

void *fred_get_vtx(ScriptStack *vm, FredObject **args)
{
    FredObject *obj = *args;
    void *vtx = obj->vtx;

    obj->vtx = NULL;
    return vtx;
}

/* 0x800A81E8 - FredObject.SetVTX(obj, vtx) */
s32 fred_set_vtx(ScriptStack *vm, s32 *args)
{
    ((FredObject *)args[0])->vtx = (void *)args[1];
    return 0;
}

/* 0x800A81FC - FredObject.WipeVTX(obj) */
s32 fred_wipe_vtx(ScriptStack *vm, FredObject **args)
{
    (*args)->vtx = NULL;
    return 0;
}

void *fred_load_vtx(ScriptStack *vm, const char **args)
{
    struct
    {
        void *data;
        u32 size;
    } file;

    char buf[100];
    const char *name = args[0];

    if (func_8000EEA4(name, &file.data, &file.size) != 0)
    {
        char *msg = buf;
        sprintf(msg, D_800ACEF4, name);
        vm_error(vm, msg);
    }
    return file.data;
}

/* 0x800A8280 - Destrutor de buffer VTX na VM */
s32 fred_vtx_dtor(ScriptStack *vm, void **args)
{
    heap_free(*args);
    return 0;
}

/* 0x800A82A0 - FredObject.AnimateTextureCoords(obj, idx, u, v) */
s32 fred_animate_tex_coords(ScriptStack *vm, s32 *args)
{
    func_8000B9D0(((FredObject *)args[0])->vtx, args[1], (s32)(*(f32 *)&args[2] * 64.0f), (s32)(*(f32 *)&args[3] * 64.0f));
    return 0;
}

/* 0x800A82F8 - Registra todas as funções nativas do módulo "FredObject" */
void fred_register_bindings(void)
{
    vm_register_type(fred_dtor, &D_800AE200);
    vm_register_func(D_800ACF18, D_800ACF24, fred_load, D_800AE200, 3, 0x10, 0x11, 0x11);
    vm_register_func(D_800ACF18, D_800ACF2C, fred_draw, 0x10, 9, D_800AE200, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x10, 0x10);
    vm_register_func(D_800ACF18, D_800ACF34, fred_scale_draw, 0x10, 19, D_800AE200, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x10, 0x10);
    vm_register_func(D_800ACF18, D_800ACF40, fred_animate_tex_coords, 0x10, 4, D_800AE200, 0x10, 0x12, 0x12);
    vm_register_func(D_800ACF18, D_800ACF58, fred_attach_bia, 0x10, 2, D_800AE200, 0x11);
    vm_register_type(fred_vtx_dtor, &D_800AE1FC);
    vm_register_func(D_800ACF18, D_800ACF64, fred_get_vtx, D_800AE1FC, 1, D_800AE200);
    vm_register_func(D_800ACF18, D_800ACF6C, fred_set_vtx, 0x10, 2, D_800AE200, D_800AE1FC);
    vm_register_func(D_800ACF18, D_800ACF74, fred_load_vtx, D_800AE1FC, 1, 0x11);
    vm_register_func(D_800ACF18, D_800ACF7C, fred_wipe_vtx, 0x10, 1, D_800AE200);
}
