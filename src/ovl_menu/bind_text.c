#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A5DE0..0x800A6490 — Módulo nativo "Text" da VM (.osi)
 * (LoadFont, SetAlpha, DrawCentered, DrawRight, DrawLeft, ...)
 * ============================================================================ */

extern u8 D_80076DD4[];

void heap_free(void *ptr);
s32 func_8000EEA4(const char *name, void **outPtr, u32 *outSize);
s32 func_80012150(void *fontData);
void func_800121C4(s32 font);
s32 func_800121F4(s32 font, const char *str);
s32 func_80012328(s32 font, const char *str);
void func_80012368(s32 font, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2);
void func_8001239C(s32 font, u8 alpha);
s32 func_800123C8(void *glist, s32 font, s32 align, s16 x, s16 y, u16 w, u16 h, const char *str);
s32 func_800126E8(void *glist, s32 font, s16 x, s16 y, u16 w, u16 h, const char *str);
void func_80012734(void *glist, s32 font, s32 align, s16 x, s16 y, const char *str);
void vm_error(ScriptStack *vm, const char *msg);
void vm_register_type(void *dtor, s32 *outType);
void vm_register_strtable_dtor(void *dtor);
void vm_register_func(const char *module, const char *name, void *fn, s32 retType, s32 numArgs, ...);

/* 0x800A5DE0 - Text.SetAlpha(font, alpha) */
s32 text_set_alpha(ScriptStack *vm, u32 *args)
{
    if (args[1] >= 0x100U)
    {
        vm_error(vm, "Invalid alpha value (out of range)");
    }
    func_8001239C(args[0], (u8)args[1]);
    return 0;
}

/* 0x800A5E2C - Text.LoadFont(filename): carrega fonte do UFS */
s32 text_load_font(ScriptStack *vm, s32 *args)
{
    void *data;
    u32 size;
    s32 font;

    if (args[0] != 0 && func_8000EEA4((const char *)args[0], &data, &size) != 0)
    {
        vm_error(vm, "Unable to find font in UFS");
    }
    font = func_80012150(data);
    if (font == 0)
    {
        vm_error(vm, "Out of memory for font");
    }
    return font;
}

/* 0x800A5EAC - Destrutor de objeto Font na VM */
s32 text_font_dtor(ScriptStack *vm, s32 *args)
{
    func_800121C4(args[0]);
    return 0;
}

/* 0x800A5ECC - Text.DrawCentered(font, str, x, y) */
s32 text_draw_centered(ScriptStack *vm, s32 *args)
{
    func_80012734(D_80076DD4, args[0], 2, (s16)(args[2] * 4), (s16)(args[3] * 4), (const char *)args[1]);
    return 0;
}

/* 0x800A5F1C - Text.DrawLeft(font, str, x, y) */
s32 text_draw_left(ScriptStack *vm, s32 *args)
{
    func_80012734(D_80076DD4, args[0], 0, (s16)(args[2] * 4), (s16)(args[3] * 4), (const char *)args[1]);
    return 0;
}

/* 0x800A5F6C - Text.DrawRight(font, str, x, y) */
s32 text_draw_right(ScriptStack *vm, s32 *args)
{
    func_80012734(D_80076DD4, args[0], 1, (s16)(args[2] * 4), (s16)(args[3] * 4), (const char *)args[1]);
    return 0;
}

/* 0x800A5FBC - Text.DrawWrap(font, str, x, y, w, h) */
s32 text_draw_wrap(ScriptStack *vm, s32 *args)
{
    return func_800123C8(D_80076DD4, args[0], 0, (s16)args[2], (s16)args[3], (u16)args[4], (u16)args[5], (const char *)args[1]);
}

/* 0x800A6008 - Text.DrawWrapCenter(font, str, x, y, w, h) */
s32 text_draw_wrap_center(ScriptStack *vm, s32 *args)
{
    return func_800123C8(D_80076DD4, args[0], 2, (s16)args[2], (s16)args[3], (u16)args[4], (u16)args[5], (const char *)args[1]);
}

/* 0x800A6054 - Text.DrawWrapHeight(font, str, x, y, w, h) */
s32 text_draw_wrap_height(ScriptStack *vm, s32 *args)
{
    return func_800126E8(D_80076DD4, args[0], (s16)args[2], (s16)args[3], (u16)args[4], (u16)args[5], (const char *)args[1]);
}

/* 0x800A6098 - Text.Width(font, str): retorna largura em pixels */
s32 text_width(ScriptStack *vm, s32 *args)
{
    return func_800121F4(args[0], (const char *)args[1]);
}

/* 0x800A60B8 - Text.Height(font, str): retorna altura em pixels */
s32 text_height(ScriptStack *vm, s32 *args)
{
    return func_80012328(args[0], (const char *)args[1]);
}

/* 0x800A60D8 - Text.SetColors(font, r1, g1, b1, r2, g2, b2) */
s32 text_set_colors(ScriptStack *vm, s32 *args)
{
    func_80012368(args[0], (u8)args[1], (u8)args[2], (u8)args[3], (u8)args[4], (u8)args[5], (u8)args[6]);
    return 0;
}

/* 0x800A6120 - Destrutor de StringTable (tag 0x13) */
s32 text_string_table_dtor(ScriptStack *vm, void **args)
{
    if (args[0] != NULL)
    {
        heap_free(args[0]);
    }
    return 0;
}

void *text_load_string_table(ScriptStack *vm, const char **args)
{
    void *data;
    u32 size;

    if ((s16)func_8000EEA4(args[0], &data, &size) != 0)
    {
        vm_error(vm, "File Could not be retrieved from UFS");
        return NULL;
    }
    return data;
}

/* 0x800A61A4 - Registra todas as funções nativas do módulo "Text" */
void text_register_bindings(void)
{
    s32 fontType;

    vm_register_type(text_font_dtor, &fontType);
    vm_register_strtable_dtor(text_string_table_dtor);
    vm_register_func("Text", "LoadFont", text_load_font, fontType, 1, 0x11);
    vm_register_func("Text", "SetAlpha", text_set_alpha, 0x10, 2, fontType, 0x10);
    vm_register_func("Text", "DrawCentered", text_draw_centered, 0x10, 4, fontType, 0x11, 0x10, 0x10);
    vm_register_func("Text", "DrawRight", text_draw_right, 0x10, 4, fontType, 0x11, 0x10, 0x10);
    vm_register_func("Text", "DrawLeft", text_draw_left, 0x10, 4, fontType, 0x11, 0x10, 0x10);
    vm_register_func("Text", "DrawWrap", text_draw_wrap, 0x10, 6, fontType, 0x11, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Text", "DrawWrapCenter", text_draw_wrap_center, 0x10, 6, fontType, 0x11, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Text", "DrawWrapHeight", text_draw_wrap_height, 0x10, 6, fontType, 0x11, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Text", "Width", text_width, 0x10, 2, fontType, 0x11);
    vm_register_func("Text", "Height", text_height, 0x10, 2, fontType, 0x11);
    vm_register_func("Text", "SetColors", text_set_colors, 0x10, 7, fontType, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Text", "LoadStringTable", text_load_string_table, 0x13, 1, 0x11);
}
