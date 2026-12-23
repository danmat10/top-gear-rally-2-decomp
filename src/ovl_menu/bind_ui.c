#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x800A6490..0x800A7680 — Módulo nativo "Graph" (LineGraph / UI) da VM (.osi)
 * ============================================================================ */
typedef struct
{
    u8 x;
    u8 y;
} MorphPoint;

typedef struct
{
    s16 count;
    MorphPoint pts[1];
} GraphMorph;

typedef struct
{
    /* 0x00 */ u8 percent;
    /* 0x01 */ u8 dir;
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ f32 scaleA;
    /* 0x08 */ f32 scaleB;
    /* 0x0C */ GraphMorph *morph; /* s16 count + pares (u8,u8) */
    /* 0x10 */ s16 line[12];
    /* 0x28 */ s16 grad[16];
} LineGraph; /* size = 0x48 */

typedef struct
{
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ s16 flag;
    /* 0x08 */ s16 s;
    /* 0x0A */ s16 t;
    /* 0x0C */ u8 r;
    /* 0x0D */ u8 g;
    /* 0x0E */ u8 b;
    /* 0x0F */ u8 a;
} GraphVtx;

typedef struct
{
    u32 w0;
    u32 w1;
} GfxCmd;

extern GfxCmd *D_80076DD4;
extern s32 D_8003F110;
extern s16 D_80043310;

void *mem_alloc(s32 size);
void heap_free(void *ptr);
s32 func_8000EFF4(void);
void func_80010AC4(s32 handle, s32 file, s16 offset, s16 size, void *dst);
void vm_register_type(void *dtor, s32 *outType);
void vm_register_func(const char *module, const char *name, void *fn, s32 retType, s32 numArgs, ...);

void *graph_create(ScriptStack *vm, s32 *args);
s32 graph_dtor(ScriptStack *vm, void **args);
s32 graph_load_line_graph(ScriptStack *vm, s32 *args);
void *graph_create_morph(ScriptStack *vm, s32 *args);
s32 graph_morph_step(ScriptStack *vm, s32 *args);
s32 graph_set_line_thickness(ScriptStack *vm, s32 *args);
s32 graph_set_percent(ScriptStack *vm, s32 *args);
s32 graph_set_direction(ScriptStack *vm, s32 *args);
s32 graph_set_position(ScriptStack *vm, s32 *args);
s32 graph_set_position_3d(ScriptStack *vm, s32 *args);
s32 graph_set_gradient(ScriptStack *vm, s32 *args);
s32 graph_draw(ScriptStack *vm, s32 *args);
void graph_compute_vtx(LineGraph *g, GraphVtx *out, f32 fx, f32 fy);

#define GFX_CMD(a, b)              \
    {                              \
        GfxCmd *_g = D_80076DD4++; \
        _g->w0 = (a);              \
        _g->w1 = (b);              \
    }

/* 0x800A6490 - Registra todas as funções nativas do módulo "Graph" */
s32 graph_register_bindings(void)
{
    s32 type;

    vm_register_type(graph_dtor, &type);
    vm_register_func("Graph", "Create", graph_create, type, 0);
    vm_register_func("Graph", "LoadLineGraph", graph_load_line_graph, 0x10, 3, type, 0x11, 0x10);
    vm_register_func("Graph", "SetLineThickness", graph_set_line_thickness, 0x10, 3, type, 0x12, 0x12);
    vm_register_func("Graph", "CreateLineGraphMorph", graph_create_morph, type, 2, type, type);
    vm_register_func("Graph", "LineGraphMorph", graph_morph_step, 0x10, 4, type, type, 0x10);
    vm_register_func("Graph", "SetPercent", graph_set_percent, 0x10, 2, type, 0x10);
    vm_register_func("Graph", "SetDirection", graph_set_direction, 0x10, 2, type, 0x10);
    vm_register_func("Graph", "SetPosition", graph_set_position, 0x10, 5, type, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Graph", "SetPosition3D", graph_set_position_3d, 0x10, 0xD, type, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Graph", "SetGradient", graph_set_gradient, 0x10, 0x11, type, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10);
    vm_register_func("Graph", "Draw", graph_draw, 0x10, 1, type);
    return type;
}

void *graph_create(ScriptStack *vm, s32 *args)
{
    LineGraph *g = mem_alloc(0x48);

    g->grad[0] = 0xFF;
    g->grad[1] = 0xFF;
    g->grad[2] = 0xFF;
    g->grad[3] = 0xFF;
    g->grad[4] = 0xFF;
    g->grad[5] = 0;
    g->grad[6] = 0;
    g->grad[7] = 0xFF;
    g->grad[8] = 0xFF;
    g->grad[9] = 0xFF;
    g->grad[10] = 0xFF;
    g->grad[11] = 0xFF;
    g->grad[12] = 0xFF;
    g->grad[13] = 0;
    g->grad[14] = 0;
    g->grad[15] = 0xFF;
    g->line[0] = -100;
    g->line[1] = 20;
    g->line[2] = 0;
    g->line[3] = 100;
    g->line[4] = 20;
    g->line[5] = 0;
    g->line[6] = -100;
    g->line[7] = 0;
    g->line[8] = 100;
    g->line[9] = 100;
    g->line[10] = 0;
    g->line[11] = 100;
    g->morph = NULL;
    g->dir = 0;
    g->percent = 100;
    g->scaleA = 0.1f;
    g->scaleB = 0.1f;
    return g;
}

/* 0x800A6814 - Destrutor de LineGraph na VM */
s32 graph_dtor(ScriptStack *vm, void **args)
{
    LineGraph *g = *args;

    if (g->morph != NULL)
    {
        heap_free(g->morph);
    }
    heap_free(g);
    return 0;
}

/* 0x800A6854 - Graph.LoadLineGraph(graph, file, index) */
s32 graph_load_line_graph(ScriptStack *vm, s32 *args)
{
    LineGraph *g = (LineGraph *)args[0];
    s16 i;
    s16 off;
    s16 size;
    s32 handle;
    s32 file;
    s32 count;
    s16 len1[4];
    s16 len2;

    handle = func_8000EFF4();
    i = 0;
    count = args[2];
    file = args[1];
    off = 0;
    func_80010AC4(handle, file, 0, 2, len1);
    size = 2;
    while (i != (s16)count)
    {
        off = off + size;
        func_80010AC4(handle, file, off, 2, &len2);
        i = i + 1;
        size = len2 * 2 + 2;
    }
    g->morph = mem_alloc(size);
    func_80010AC4(handle, file, off, size, g->morph);
    return 0;
}

void *graph_create_morph(ScriptStack *vm, s32 *args)
{
    LineGraph *a = (LineGraph *)args[0];
    LineGraph *b = (LineGraph *)args[1];
    LineGraph *n = mem_alloc(0x48);
    s32 count;
    s32 i;
    u8 v3;
    u8 v2;

    if (a != NULL)
    {
        *n = *a;
        count = a->morph->count;
    }
    else if (b != NULL)
    {
        *n = *b;
        count = b->morph->count;
    }
    else
    {
        count = 0;
    }
    n->morph = mem_alloc(n->morph->count * 2 + 2);
    n->morph->count = count;
    for (i = 0; i < n->morph->count; i++)
    {
        if (a != NULL)
        {
            v2 = a->morph->pts[i].x;
            v3 = a->morph->pts[i].y;
        }
        else if (b != NULL)
        {
            v3 = 0;
            v2 = b->morph->pts[i].x;
        }
        else
        {
            v3 = 0;
            v2 = 0;
        }
        n->morph->pts[i].x = v2;
        n->morph->pts[i].y = v3;
    }
    return n;
}

/* 0x800A6B00 - Graph.LineGraphMorph(a, b, step): interpola curva Y em direção a b */
s32 graph_morph_step(ScriptStack *vm, s32 *args)
{
    LineGraph *a = (LineGraph *)args[0];
    LineGraph *b = (LineGraph *)args[1];
    s32 step = args[2];
    s32 i;
    s32 d;

    for (i = 0; i < a->morph->count; i++)
    {
        d = b->morph->pts[i].y - a->morph->pts[i].y;
        if (step < d)
        {
            d = step;
        }
        else if (d < -step)
        {
            d = -step;
        }
        a->morph->pts[i].y += d;
    }

    return 0;
}

/* 0x800A6B94 - Graph.SetLineThickness(graph, scaleA, scaleB) */
s32 graph_set_line_thickness(ScriptStack *vm, s32 *args)
{
    LineGraph *g = (LineGraph *)args[0];

    g->scaleA = *(f32 *)&args[1];
    g->scaleB = *(f32 *)&args[2];
    return 0;
}

/* 0x800A6BB0 - Graph.SetPercent(graph, percent) */
s32 graph_set_percent(ScriptStack *vm, s32 *args)
{
    ((LineGraph *)args[0])->percent = args[1];
    return 0;
}

/* 0x800A6BC4 - Graph.SetDirection(graph, dir) */
s32 graph_set_direction(ScriptStack *vm, s32 *args)
{
    ((LineGraph *)args[0])->dir = args[1];
    return 0;
}

/* 0x800A6BD8 - Graph.SetPosition(graph, x, y, w, h) */
s32 graph_set_position(ScriptStack *vm, s32 *args)
{
    s32 buf[13];
    s32 y;
    s32 x;

    buf[0] = args[0];

    x = args[1];
    buf[1] = x;

    y = args[2];
    buf[3] = 0;
    buf[2] = y;

    buf[4] = args[1] + args[3];
    buf[5] = y;
    buf[6] = 0;
    buf[7] = x;

    buf[8] = args[2] + args[4];
    buf[9] = 0;
    buf[10] = buf[4];
    buf[12] = 0;
    buf[11] = buf[8];

    return graph_set_position_3d(vm, buf);
}

/* 0x800A6C4C - Graph.SetPosition3D(graph, 4 vértices xyz) */
s32 graph_set_position_3d(ScriptStack *vm, s32 *args)
{
    LineGraph *g = (LineGraph *)args[0];

    g->line[0] = args[1];
    g->line[1] = args[2];
    g->line[2] = args[3];
    g->line[3] = args[4];
    g->line[4] = args[5];
    g->line[5] = args[6];
    g->line[6] = args[7];
    g->line[7] = args[8];
    g->line[8] = args[9];
    g->line[9] = args[10];
    g->line[10] = args[11];
    g->line[11] = args[12];
    return 0;
}

/* 0x800A6CB8 - Graph.SetGradient(graph, 4 cores RGBA) */
s32 graph_set_gradient(ScriptStack *vm, s32 *args)
{
    LineGraph *g = (LineGraph *)args[0];

    g->grad[0] = args[1];
    g->grad[1] = args[2];
    g->grad[2] = args[3];
    g->grad[3] = args[4];
    g->grad[4] = args[5];
    g->grad[5] = args[6];
    g->grad[6] = args[7];
    g->grad[7] = args[8];
    g->grad[8] = args[9];
    g->grad[9] = args[10];
    g->grad[10] = args[11];
    g->grad[11] = args[12];
    g->grad[12] = args[13];
    g->grad[13] = args[14];
    g->grad[14] = args[15];
    g->grad[15] = args[16];
    return 0;
}

/* 0x800A6D44 - Interpolação bilinear auxiliar */
s16 graph_bilerp(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f)
{
    f32 x = (c - a) * e;
    f32 y = (d - b) * e;

    return (s16)((y - x) * f);
}

#define LERP_COLOR(dst, a0, v1, p, q)                                            \
    {                                                                            \
        s16 lo = (s32)((f32)g->grad[a0] + (f32)(g->grad[p] - g->grad[a0]) * fy); \
        s16 hi = (s32)((f32)g->grad[v1] + (f32)(g->grad[q] - g->grad[v1]) * fy); \
        out->dst = (u8)(u32)((f32)lo + (f32)(hi - lo) * fx);                     \
    }

/* 0x800A6D8C - Calcula posição 3D e cor RGBA interpolada de um vértice do gráfico */
void graph_compute_vtx(LineGraph *g, GraphVtx *out, f32 fx, f32 fy)
{
    f32 t;

    out->flag = 0;
    t = (f32)g->line[6] + (f32)(g->line[6] - g->line[0]) * fy;
    out->x = (s16)(t + (((f32)g->line[9] + (f32)(g->line[9] - g->line[3]) * fy) - t) * fx);
    t = (f32)g->line[10] + (f32)(g->line[10] - g->line[7]) * fx;
    out->y = (s16)(t + (((f32)g->line[4] + (f32)(g->line[4] - g->line[1]) * fx) - t) * fy);
    t = (f32)g->line[8] + (f32)(g->line[8] - g->line[2]) * fy;
    out->z = (s16)(t + (((f32)g->line[11] + (f32)(g->line[11] - g->line[5]) * fy) - t) * fx);
    LERP_COLOR(r, 8, 12, 0, 4)
    LERP_COLOR(g, 9, 13, 1, 5)
    LERP_COLOR(b, 10, 14, 2, 6)
    LERP_COLOR(a, 11, 15, 3, 7)
}

/* 0x800A72AC - Graph.Draw(graph): emite comandos F3DEX para desenhar o gráfico */
s32 graph_draw(ScriptStack *vm, s32 *args)
{
    LineGraph *g = (LineGraph *)args[0];
    s16 *m;
    s32 n;
    s32 i;
    s32 j;
    s32 v0;
    s32 v1;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 tmp;

    GFX_CMD(0xE2001E01, 0);
    GFX_CMD(0xE3000800, 0x800000);
    GFX_CMD(0xE3000A01, 0);
    GFX_CMD(0xE200001C, 0x504240);
    GFX_CMD(0xFA000000, 0xFFFFFFFF);
    GFX_CMD(0xFCFFFFFF, 0xFFFE793C);
    GFX_CMD(0xD7000000, 0xFFFFFFFF);
    GFX_CMD(0xD9000000, 0);
    GFX_CMD(0xD9FFFFFF, 0x200004);
    i = 0;
    m = g->morph;
    if (m != NULL)
    {
        c = 1.0f;
        n = *m;
        d = 1.0f;
        b = 1.0f;
        a = 1.0f;
    }
    else
    {
        b = 1.0f;
        n = 1;
        a = 0.0f;
        d = 1.0f;
        c = (f32)g->percent / 100.0f;
    }
    v0 = D_8003F110 + D_80043310 * 0x10;
    v1 = v0 + 0x10;

    D_80043310 += 2 * (n + 1);

    do
    {
        u8 *mm = (u8 *)g->morph;

        if (mm != NULL)
        {
            s32 cur = i * 2;
            s32 next = (i + 1) * 2;

            a = (f32)(mm + cur)[2] / 100.0f;
            b = (f32)(mm + cur)[3] / 100.0f;
            c = (f32)(mm + next)[2] / 100.0f;
            d = (f32)(mm + next)[3] / 100.0f;
        }
        switch (g->dir)
        {
        case 0:
            break;
        case 1:
            a = 1.0f - a;
            c = 1.0f - c;
            break;
        case 2:
            tmp = a;
            a = b;
            b = 1.0f - tmp;
            tmp = c;
            c = d;
            d = 1.0f - tmp;
            break;
        case 3:
            a = 1.0f - b;
            tmp = c;
            c = 1.0f - d;
            d = tmp;
            b = a;
            break;
        }
        GFX_CMD(0x01004008, v0);
        GFX_CMD(0x06000204, 0x20406);
        if (i == 0)
        {
            graph_compute_vtx(g, (GraphVtx *)v0, a, b);
            graph_compute_vtx(g, (GraphVtx *)v1, a, 0.0f);
        }
        v1 += 0x20;
        v0 += 0x20;

        graph_compute_vtx(g, (GraphVtx *)v0, c, d);
        j += 2;
        i += 1;

        graph_compute_vtx(g, (GraphVtx *)v1, c, 0.0f);
    } while (i < n - 1);
    return 0;
}
