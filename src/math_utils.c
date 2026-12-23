#include "ultra64.h"

/* ============================================================================
 * 0x8000A5B0..0x8000A9C0 — Utilitários matemáticos (escalares, intervalos e vetores 3D)
 * ============================================================================ */

/* ----------------------------------------------------------------------------
 * 0x8000A5B0 - Copia 16 floats (uma matriz 4x4) de src para dst
 * ---------------------------------------------------------------------------- */
void mat4_copy(f32 *dst, f32 *src)
{
    s32 i;

    for (i = 0; i < 16; i++)
    {
        *dst++ = *src++;
    }
}

/* ----------------------------------------------------------------------------
 * 0x8000A5D8 - Clamp: limita value ao intervalo [min, max]
 * ---------------------------------------------------------------------------- */
f32 math_clampf(f32 value, f32 min, f32 max)
{
    f32 result = value;

    if (result < min)
    {
        return min;
    }
    if (max < result)
    {
        result = max;
    }
    return result;
}

/* ----------------------------------------------------------------------------
 * 0x8000A610 - Se value estiver dentro de [min, max], empurra para a borda
 *              mais próxima (min se abaixo do ponto médio, senão max)
 * ---------------------------------------------------------------------------- */
f32 math_snap_edgef(f32 value, f32 min, f32 max)
{
    s32 belowMin;
    s32 aboveMax;

    belowMin = 1;
    if (!(value < min))
    {
        belowMin = 0;
    }
    aboveMax = 1;
    if (!(max < value))
    {
        aboveMax = 0;
    }
    if ((belowMin | aboveMax) == 0)
    {
        f32 range = (max - min);
        if (value < (min + (range * 0.5f)))
        {
            value = min;
        }
        else
        {
            value = max;
        }
    }
    return value;
}

/* ----------------------------------------------------------------------------
 * 0x8000A684 - Wrap-around (módulo contínuo) de value para o intervalo [min, max]
 *              (muito usado para manter ângulos dentro de [0, 360] ou [-PI, PI])
 * ---------------------------------------------------------------------------- */
f32 math_wrapf(f32 value, f32 min, f32 max)
{
    f32 normalized;
    f32 range;
    f32 offset;
    f32 result;
    s32 aboveMin;
    s32 belowMax;

    result = value;
    aboveMin = 1;
    if (!(min <= result))
    {
        aboveMin = 0;
    }
    belowMax = 1;
    if (!(result <= max))
    {
        belowMax = 0;
    }
    if (!(aboveMin & belowMax))
    {
        offset = result - min;
        range = max - min;
        normalized = (offset / range) + 10.0f;
        result = min + ((normalized - (s32)normalized) * range);
    }
    return result;
}

/* ----------------------------------------------------------------------------
 * 0x8000A70C - Retorna o maior valor entre a e b (maxf)
 * ---------------------------------------------------------------------------- */
f32 math_maxf(f32 a, f32 b)
{
    return (a < b) ? b : a;
}

/* ----------------------------------------------------------------------------
 * 0x8000A72C - Retorna o menor valor entre a e b (minf)
 * ---------------------------------------------------------------------------- */
f32 math_minf(f32 a, f32 b)
{
    return (b < a) ? b : a;
}

/* ----------------------------------------------------------------------------
 * 0x8000A74C - Retorna o valor absoluto de value (fabsf)
 * ---------------------------------------------------------------------------- */
f32 math_absf(f32 value)
{
    f32 result;

    result = value;
    if (!(result >= 0.0f))
    {
        result = -result;
    }
    return result;
}

/* ----------------------------------------------------------------------------
 * 0x8000A770 - Sinal: retorna 1.0f se value >= 0.0f, ou -1.0f caso contrário
 * ---------------------------------------------------------------------------- */
f32 math_signf(f32 value)
{
    f32 sign;

    sign = 1.0f;
    if (value < 0.0f)
    {
        sign = -1.0f;
    }
    return sign;
}

/* ----------------------------------------------------------------------------
 * 0x8000A79C - Normaliza o vetor 3D vec (se for (0,0,0), define vec = (0,0,1))
 * ---------------------------------------------------------------------------- */
void vec3_normalize(f32 *vec)
{
    f32 len;

    if (vec[0] != 0.0f || vec[1] != 0.0f || vec[2] != 0.0f)
    {
        len = sqrtf((vec[0] * vec[0]) + (vec[1] * vec[1]) + (vec[2] * vec[2]));
        if (len == 0.0f)
        {
            vec[0] = vec[1] = vec[2] = 0.0f;
        }
        else
        {
            len = 1.0f / len;
            vec[0] *= len;
            vec[1] *= len;
            vec[2] *= len;
        }
    }
    else
    {
        vec[2] = 1.0f;
    }
}

/* ----------------------------------------------------------------------------
 * 0x8000A8B4 - Retorna 1 se o vetor 3D vec for nulo (0, 0, 0), senão 0
 * ---------------------------------------------------------------------------- */
s32 vec3_is_zero(f32 *vec)
{
    if (vec[0] == 0.0f && vec[1] == 0.0f && vec[2] == 0.0f)
    {
        return 1;
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8000A900 - Multiplica os 3 componentes do vetor 3D vec por 100.0f
 * ---------------------------------------------------------------------------- */
void vec3_scale_100(f32 *vec)
{
    vec[0] *= 100.0f;
    vec[1] *= 100.0f;
    vec[2] *= 100.0f;
}

/* ----------------------------------------------------------------------------
 * 0x8000A934 - Retorna 1 se value estiver no intervalo fechado [min, max]
 * ---------------------------------------------------------------------------- */
s32 math_in_rangef(f32 value, f32 min, f32 max)
{
    s32 aboveMin;
    s32 belowMax;

    aboveMin = 1;
    if (!(min <= value))
    {
        aboveMin = 0;
    }
    belowMax = 1;
    if (!(value <= max))
    {
        belowMax = 0;
    }
    return aboveMin & belowMax;
}

/* ----------------------------------------------------------------------------
 * 0x8000A96C - Inicializa um vetor 3D de inteiros (x, y, z) em dst
 * ---------------------------------------------------------------------------- */
void vec3i_set(s32 *dst, s32 x, s32 y, s32 z)
{
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
}

/* ----------------------------------------------------------------------------
 * 0x8000A97C - Retorna 1 se value estiver dentro de [center - tolerance, center + tolerance]
 * ---------------------------------------------------------------------------- */
s32 math_in_tolerancef(f32 value, f32 center, f32 tolerance)
{
    s32 inRange;

    inRange = 0;
    if (((center - tolerance) <= value) && (value <= (center + tolerance)))
    {
        inRange = 1;
    }
    return inRange;
}
