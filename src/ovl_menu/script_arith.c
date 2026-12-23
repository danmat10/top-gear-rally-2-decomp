#include "types.h"
#include "script_vm.h"

/* ============================================================================
 * 0x800A4780..0x800A5DE0 — Opcodes de cor RGBA8888 (R/G/B/A) e módulo nativo
 *                          "Controller" da VM de scripts (.osi)
 * ============================================================================ */

typedef struct
{
    u16 buttons;      /* 0x00 - botões atualmente segurados */
    s8 stickX;        /* 0x02 - eixo X do analógico */
    s8 stickY;        /* 0x03 - eixo Y do analógico */
    u16 unk4;         /* 0x04 */
    u16 stickButtons; /* 0x06 - direções do analógico convertidas para digital */
    u16 pressed;      /* 0x08 - botões recém-pressionados neste frame */
    u16 stickPressed; /* 0x0A - direções digitais do analógico recém-pressionadas */
} ControllerData;

extern ControllerData *D_80073DBC[]; /* Array 1-based (1..4) de controles */
extern u8 D_800ABEC0[4];             /* Flags AnalogToDigital (por controle 0..3) */
extern u8 D_800ABEBF[];              /* Base 1-based de D_800ABEC0 */
extern s32 D_80033B40;               /* Quantidade de controles conectados */

void func_800101A0(s32 threshold);
void func_80010108(void);
void vm_error(ScriptStack *vm, const char *msg);
void vm_register_func(const char *module, const char *name, void *fn, s32 retType, s32 numArgs, ...);

/* === Opcodes de manipulação de canais RGBA8888 (tag 0x15) === */

/* 0x800A4780 - COLOR_SET_R: altera o canal R (bits 24..31) de uma cor RGBA8888 */
void vm_op_color_set_r(ScriptStack *vm)
{
    u8 type1;
    s32 val1;
    u8 type2;
    s32 val2;

    vm->pc++;
    if (vm_stack_pop(vm, &type1, &val1, 0) == 0 &&
        vm_stack_pop(vm, &type2, &val2, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type2, &val2) == 0 &&
        vm_val_cast(vm, 0x10, &type1, &val1) == 0)
    {
        if ((u32)val1 >= 0x100U)
        {
            val1 = 0xFF;
        }
        val2 &= 0x00FFFFFF;
        val2 |= val1 << 24;
        vm_stack_push(vm, type2, val2);
    }
}

/* 0x800A4874 - COLOR_SET_G: altera o canal G (bits 16..23) de uma cor RGBA8888 */
void vm_op_color_set_g(ScriptStack *vm)
{
    u8 type1;
    s32 val1;
    u8 type2;
    s32 val2;

    vm->pc++;
    if (vm_stack_pop(vm, &type1, &val1, 0) == 0 &&
        vm_stack_pop(vm, &type2, &val2, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type1, &val1) == 0 &&
        vm_val_cast(vm, 0x10, &type2, &val2) == 0)
    {
        if ((u32)val2 >= 0x100U)
        {
            val2 = 0xFF;
        }
        val1 &= 0xFF00FFFF;
        val1 |= val2 << 16;
        vm_stack_push(vm, type1, val1);
    }
}

/* 0x800A4968 - COLOR_SET_B: (bug original da Saffire: modifica val2 em vez de val1!) */
void vm_op_color_set_b(ScriptStack *vm)
{
    u8 type1;
    s32 val1;
    u8 type2;
    s32 val2;

    vm->pc++;
    if (vm_stack_pop(vm, &type1, &val1, 0) == 0 &&
        vm_stack_pop(vm, &type2, &val2, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type1, &val1) == 0 &&
        vm_val_cast(vm, 0x10, &type2, &val2) == 0)
    {
        if ((u32)val2 >= 0x100U)
        {
            val2 = 0xFF;
        }
        val2 &= 0xFFFF00FF;
        val2 |= val2 << 8;
        vm_stack_push(vm, type1, val1);
    }
}

/* 0x800A4A5C - COLOR_SET_A: (bug original da Saffire: modifica val2 em vez de val1!) */
void vm_op_color_set_a(ScriptStack *vm)
{
    u8 type1;
    s32 val1;
    u8 type2;
    s32 val2;

    vm->pc++;
    if (vm_stack_pop(vm, &type1, &val1, 0) == 0 &&
        vm_stack_pop(vm, &type2, &val2, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type1, &val1) == 0 &&
        vm_val_cast(vm, 0x10, &type2, &val2) == 0)
    {
        if ((u32)val2 >= 0x100U)
        {
            val2 = 0xFF;
        }
        val2 &= ~0xFF;
        vm_stack_push(vm, type1, val1);
    }
}

/* 0x800A4B40 - COLOR_GET_R: extrai canal R (byte 0 em big-endian) */
void vm_op_color_get_r(ScriptStack *vm)
{
    u8 type;
    union
    {
        s32 i;
        u8 b[4];
    } val;

    vm->pc++;
    if (vm_stack_pop(vm, &type, &val.i, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type, &val.i) == 0)
    {
        val.i = val.b[0];
        vm_stack_push(vm, 0x10, val.i);
    }
}

/* 0x800A4BB8 - COLOR_GET_G: extrai canal G (byte 1 em big-endian) */
void vm_op_color_get_g(ScriptStack *vm)
{
    u8 type;
    union
    {
        s32 i;
        u8 b[4];
    } val;

    vm->pc++;
    if (vm_stack_pop(vm, &type, &val.i, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type, &val.i) == 0)
    {
        val.i = val.b[1];
        vm_stack_push(vm, 0x10, val.i);
    }
}

/* 0x800A4C30 - COLOR_GET_B: extrai canal B (byte 2 em big-endian) */
void vm_op_color_get_b(ScriptStack *vm)
{
    u8 type;
    union
    {
        s32 i;
        u8 b[4];
    } val;

    vm->pc++;
    if (vm_stack_pop(vm, &type, &val.i, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type, &val.i) == 0)
    {
        val.i = val.b[2];
        vm_stack_push(vm, 0x10, val.i);
    }
}

/* 0x800A4CA8 - COLOR_GET_A: extrai canal A (byte 3 em big-endian) */
void vm_op_color_get_a(ScriptStack *vm)
{
    u8 type;
    union
    {
        s32 i;
        u8 b[4];
    } val;

    vm->pc++;
    if (vm_stack_pop(vm, &type, &val.i, 0) == 0 &&
        vm_val_cast(vm, 0x15, &type, &val.i) == 0)
    {
        val.i = val.b[3];
        vm_stack_push(vm, 0x10, val.i);
    }
}

/* === Módulo nativo "Controller" exposto para os scripts .osi === */

/* 0x800A4D20 - Controller.AnalogToDigital(id, enable, threshold) */
s32 ctrl_analog_to_digital(ScriptStack *vm, u32 *args)
{
    u32 id;

    id = args[0];
    if (id == 0)
    {
        if (args[1] != 0)
        {
            D_800ABEC0[0] |= 1;
            D_800ABEC0[1] |= 1;
            D_800ABEC0[2] |= 1;
            D_800ABEC0[3] |= 1;
        }
        else
        {
            D_800ABEC0[0] &= ~1;
            D_800ABEC0[1] &= ~1;
            D_800ABEC0[2] &= ~1;
            D_800ABEC0[3] &= ~1;
        }
    }
    else
    {
        if (args[1] != 0)
        {
            u8 *p = &D_800ABEBF[args[0]];
            *p |= 1;
        }
        else
        {
            u8 *p = &D_800ABEBF[args[0]];
            *p &= ~1;
        }
    }

    func_800101A0((s32)((f32)args[2] * 0.75f));
    return 0;
}

/* 0x800A4E5C - Controller.Lockout() */
s32 ctrl_lockout(void)
{
    func_80010108();
    return 0;
}

/* 0x800A4E7C - Controller.SButton(id, held) — botão Start (bit 12) */
s32 ctrl_s_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 12) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 12) & 1;
}

/* 0x800A4F10 - Controller.AButton(id, held) — botão A (bit 15) */
s32 ctrl_a_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 15) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 15) & 1;
}

/* 0x800A4FA0 - Controller.BButton(id, held) — botão B (bit 14) */
s32 ctrl_b_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 14) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 14) & 1;
}

/* 0x800A5034 - Controller.RButton(id, held) — botão R (bit 4) */
s32 ctrl_r_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 4) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 4) & 1;
}

/* 0x800A50C8 - Controller.LButton(id, held) — botão L (bit 5) */
s32 ctrl_l_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 5) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 5) & 1;
}

/* 0x800A515C - Controller.ZButton(id, held) — botão Z (bit 13) */
s32 ctrl_z_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 13) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 13) & 1;
}

/* 0x800A51F0 - Controller.CUButton(id, held) — C-Up (bit 3) */
s32 ctrl_cu_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 3) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 3) & 1;
}

/* 0x800A5284 - Controller.CDButton(id, held) — C-Down (bit 2) */
s32 ctrl_cd_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 2) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 2) & 1;
}

/* 0x800A5318 - Controller.CLButton(id, held) — C-Left (bit 1) */
s32 ctrl_cl_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return (D_80073DBC[args[0]]->buttons >> 1) & 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 1) & 1;
}

/* 0x800A53AC - Controller.CRButton(id, held) — C-Right (bit 0) */
s32 ctrl_cr_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        return D_80073DBC[args[0]]->buttons & 1;
    }
    return D_80073DBC[args[0]]->pressed & 1;
}

/* 0x800A543C - Controller.Buttons(id, held) — máscara completa de botões */
u16 ctrl_buttons(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        if (D_800ABEBF[args[0]] & 1)
        {
            return D_80073DBC[args[0]]->stickButtons | D_80073DBC[args[0]]->buttons;
        }
        return D_80073DBC[args[0]]->buttons;
    }
    if (D_800ABEBF[args[0]] & 1)
    {
        return D_80073DBC[args[0]]->stickPressed | D_80073DBC[args[0]]->buttons;
    }
    return D_80073DBC[args[0]]->pressed;
}

/* 0x800A551C - Controller.JUButton(id, held) — D-Pad Up / Stick Up (bit 11) */
s32 ctrl_ju_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickButtons & 0x800))
        {
            return 1;
        }
        return (D_80073DBC[args[0]]->buttons >> 11) & 1;
    }
    if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickPressed & 0x800))
    {
        return 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 11) & 1;
}

/* 0x800A5620 - Controller.JDButton(id, held) — D-Pad Down / Stick Down (bit 10) */
s32 ctrl_jd_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickButtons & 0x400))
        {
            return 1;
        }
        return (D_80073DBC[args[0]]->buttons >> 10) & 1;
    }
    if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickPressed & 0x400))
    {
        return 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 10) & 1;
}

/* 0x800A5724 - Controller.JLButton(id, held) — D-Pad Left / Stick Left (bit 9) */
s32 ctrl_jl_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickButtons & 0x200))
        {
            return 1;
        }
        return (D_80073DBC[args[0]]->buttons >> 9) & 1;
    }
    if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickPressed & 0x200))
    {
        return 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 9) & 1;
}

/* 0x800A5828 - Controller.JRButton(id, held) — D-Pad Right / Stick Right (bit 8) */
s32 ctrl_jr_button(ScriptStack *vm, u32 *args)
{
    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    if (args[1] != 0)
    {
        if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickButtons & 0x100))
        {
            return 1;
        }
        return (D_80073DBC[args[0]]->buttons >> 8) & 1;
    }
    if ((D_800ABEBF[args[0]] & 1) && (D_80073DBC[args[0]]->stickPressed & 0x100))
    {
        return 1;
    }
    return (D_80073DBC[args[0]]->pressed >> 8) & 1;
}

/* 0x800A592C - Controller.StickX(id) — eixo X escalado para [-100, 100] */
s32 ctrl_stick_x(ScriptStack *vm, u32 *args)
{
    s32 val;

    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    val = (s32)((f32)D_80073DBC[args[0]]->stickX * 1.6f);
    if (val > 100)
    {
        return 100;
    }
    if (val < -100)
    {
        return -100;
    }
    return val;
}

/* 0x800A59D4 - Controller.StickY(id) — eixo Y escalado para [-100, 100] */
s32 ctrl_stick_y(ScriptStack *vm, u32 *args)
{
    s32 val;

    if (args[0] == 0 || args[0] >= 5)
    {
        vm_error(vm, "Controller Id not within range 1 - 4");
    }
    val = (s32)((f32)D_80073DBC[args[0]]->stickY * 1.6f);
    if (val > 100)
    {
        return 100;
    }
    if (val < -100)
    {
        return -100;
    }
    return val;
}

/* 0x800A5A7C - Controller.NumControllers() */
s32 ctrl_num_controllers(void)
{
    return D_80033B40;
}

/* 0x800A5A88 - Registra todas as 20 funções nativas do módulo "Controller" */
void ctrl_register_bindings(void)
{
    vm_register_func("Controller", "SButton", ctrl_s_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "AButton", ctrl_a_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "BButton", ctrl_b_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "RButton", ctrl_r_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "LButton", ctrl_l_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "ZButton", ctrl_z_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "CUButton", ctrl_cu_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "CDButton", ctrl_cd_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "CLButton", ctrl_cl_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "CRButton", ctrl_cr_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "JUButton", ctrl_ju_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "JDButton", ctrl_jd_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "JLButton", ctrl_jl_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "JRButton", ctrl_jr_button, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "Buttons", ctrl_buttons, 0x10, 2, 0x10, 0x10);
    vm_register_func("Controller", "StickX", ctrl_stick_x, 0x10, 1, 0x10);
    vm_register_func("Controller", "StickY", ctrl_stick_y, 0x10, 1, 0x10);
    vm_register_func("Controller", "Lockout", ctrl_lockout, 0x10, 0);
    vm_register_func("Controller", "AnalogToDigital", ctrl_analog_to_digital, 0x10, 3, 0x10, 0x10, 0x10);
    vm_register_func("Controller", "NumControllers", ctrl_num_controllers, 0x10, 0);
}
