#include "script_vm.h"

/* ============================================================================
 * 0x800A1870..0x800A1AF0 — Controle de fluxo da VM de script (.osi)
 * Implementa os opcodes de chamada (CALL), retorno (RET) e saltos (JZ / JMP).
 * ============================================================================ */

/* ----------------------------------------------------------------------------
 * 0x800A1870 - Opcode CALL: chama uma função de script.
 * Lê o número de argumentos (1 byte), desempilha o offset de destino (tipo 0x10),
 * insere o marcador de retorno (tag=2, pc) abaixo dos argumentos, salta para
 * codeBase + offset e atualiza a base do frame local.
 * ---------------------------------------------------------------------------- */
s32 func_800A1870(ScriptStack *vm)
{
    u8 type;
    s32 targetOffset;
    u8 argCount;
    s32 ret;

    vm->pc += 2;
    argCount = vm->pc[-1];

    ret = func_8009EDD0(vm, &type, &targetOffset, 1);
    if (ret != 0)
    {
        return ret;
    }

    if (type != 0x10)
    {
        return 8;
    }

    ret = func_8009EE2C(vm, 2, (s32)vm->pc, argCount);
    if (ret != 0)
    {
        return ret;
    }

    vm->pc = vm->codeBase + targetOffset;

    ret = func_8009F068(vm);
    if (ret != 0)
    {
        return ret;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A1918 - Opcode RETURN: retorna de uma função de script.
 * Salva o valor de retorno do topo, desempilha tudo até o marcador de frame
 * (tag == 2), restaura o PC salvo, reempilha o valor de retorno e atualiza o
 * frame local. Se atingir a sentinela 0xFF, sinaliza fim do script (retorna 1).
 * ---------------------------------------------------------------------------- */
s32 func_800A1918(ScriptStack *vm)
{
    u8 retType;
    s32 retVal;
    u8 type;
    s32 savedPc;
    s32 ret;

    ret = func_8009EDD0(vm, &retType, &retVal, 0);
    if (ret != 0)
    {
        return ret;
    }

    do
    {
        ret = func_8009EDD0(vm, &type, &savedPc, 1);
        if (ret != 0)
        {
            return ret;
        }

        if (type == 0xFF)
        {
            ret = func_8009EE90(vm, 0xFF, -1);
            if (ret != 0)
            {
                return ret;
            }
            return 1;
        }
    } while (type != 2);

    vm->pc = (u8 *)savedPc;
    ret = func_8009EE90(vm, retType, retVal);
    if (ret != 0)
    {
        return ret;
    }

    ret = func_8009F068(vm);
    if (ret != 0)
    {
        return ret;
    }

    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A19F8 - Opcode BRANCH_IF_FALSE (JZ): salto condicional.
 * Desempilha o valor; se for nulo (tipo 0x0F) ou converter para 0 (falso),
 * executa o salto relativo via func_800A1AA0. Caso contrário, avança 3 bytes.
 * ---------------------------------------------------------------------------- */
s32 func_800A19F8(ScriptStack *vm)
{
    u8 type;
    s32 value;
    s32 cond;
    s32 ret;

    ret = func_8009EDD0(vm, &type, &value, 1);
    if (ret != 0)
    {
        return ret;
    }

    cond = (type != 0x0F);
    if (cond)
    {
        if (func_8009F938(vm, 0x10, &type, &value) != 0)
        {
            return 9;
        }
        if (value == 0)
        {
            cond = 0;
        }
    }

    if (!cond)
    {
        return func_800A1AA0(vm);
    }
    vm->pc += 3;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A1AA0 - Opcode JUMP (JMP): salto relativo incondicional de 16 bits.
 * Pula o byte do opcode, lê um deslocamento s16 big-endian e soma ao PC.
 * ---------------------------------------------------------------------------- */
s32 func_800A1AA0(ScriptStack *vm)
{
    s16 offset;

    vm->pc += 1;
    func_8009FCA0((u16 *)&offset, &vm->pc);
    vm->pc += offset;
    return 0;
}
