#include "types.h"

/* ============================================================================
 * 0x800A9AE0..0x800A9D60 — Biblioteca padrão C (compilado com -O1):
 *                          pow, atoi, atol e itoa
 * ============================================================================ */

extern u8 D_80035A00[]; /* Tabela ctype (bit 0 = espaço, bit 3 = dígito) */

f64 func_80022700(s32 err, const char *name, f64 x, f64 y, f64 ret);
f64 func_800A9E50(f64 x);  /* log */
f64 func_800AA060(f64 x);  /* exp */
char *func_800AA1F0(s32 val, char *buf, s32 base);
s32 atol(const char *s);

/* ----------------------------------------------------------------------------
 * 0x800A9AE0 - pow(x, y): calcula x^y via exp(log(|x|) * y)
 * ---------------------------------------------------------------------------- */
f64 pow(f64 x, f64 y)
{
    s32 sign = 1;
    s32 iy;

    if ((x == 1.0) | (y == 1.0))
    {
        return x;
    }

    if (x == 0.0)
    {
        if (y <= 0.0)
        {
            return func_80022700(2, "pow", x, y, 0.0);
        }
        return 0.0;
    }

    if (x < 0.0)
    {
        iy = (s32)y;
        if (y != (f64)iy)
        {
            return func_80022700(2, "pow", x, y, 0.0);
        }
        if (iy & 1)
        {
            sign = -1;
        }
        x = __builtin_fabs(x);
    }

    return func_800AA060(func_800A9E50(x) * y) * (f64)sign;
}

/* ----------------------------------------------------------------------------
 * 0x800A9C30 - atoi(s): converte string decimal para s32 (wrapper de atol)
 * ---------------------------------------------------------------------------- */
s32 atoi(const u8 *s)
{
    return atol((const char *)s);
}

/* ----------------------------------------------------------------------------
 * 0x800A9C4C - atol(s): pula espaços, lê sinal opcional e dígitos decimais
 * ---------------------------------------------------------------------------- */
s32 atol(const char *s)
{
    s32 n = 0;
    char sign;
    s8 c;

    while (D_80035A00[(u8)*s] & 1)
    {
        s++;
    }

    sign = *s;
    if (sign == '-')
    {
        goto skip_sign;
    }
    if (sign == '+')
    {
    skip_sign:
        s++;
    }

    while (D_80035A00[(u8)(c = *s++)] & 8)
    {
        n = n * 10 + (c - '0');
    }

    if (sign == '-')
    {
        n = -n;
    }

    return n;
}

/* ----------------------------------------------------------------------------
 * 0x800A9CF0 - itoa(val, buf, base): converte inteiro para string na base 2..36
 * ---------------------------------------------------------------------------- */
char *itoa(s32 val, char *buf, s32 base)
{
    char *p;

    if (base < 2 || base > 36)
    {
        *buf = '\0';
        return buf;
    }

    p = buf;
    if (base == 10 && val < 0)
    {
        *buf = '-';
        p = buf + 1;
        val = -val;
    }
    *func_800AA1F0(val, p, base) = '\0';
    return buf;
}
