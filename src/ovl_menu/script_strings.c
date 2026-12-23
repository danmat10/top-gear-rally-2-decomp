#include "types.h"
#include "script_vm.h"
#include "ultra64.h"

/* ============================================================================
 * 0x8009FEF0..0x800A0530 — Parser de arquivos .osi, módulos nativos e classes
 * ============================================================================ */

extern ScriptEntry *D_80076DF4[32]; /* Listas de funções nativas por módulo */
extern ScriptEntry *D_80076E74[32]; /* Listas de objetos/constantes nativos por módulo */
extern u8 D_80076EF4[32][0x14];     /* Nomes dos até 32 módulos nativos registrados */

void *mem_alloc(s32 size);
void heap_free(void *ptr);
s32 strcmp(const char *s1, const char *s2);     /* strcmp */
char *strcpy(char *dst, const char *src);       /* strcpy */
s32 strncmp(const char *s1, const char *s2, s32 n); /* strncmp */

/* ----------------------------------------------------------------------------
 * 0x8009FEF0 - Resolve os nomes dos módulos importados pelo .osi para seus
 *              índices (0..31) na tabela global D_80076EF4
 * ---------------------------------------------------------------------------- */
s32 vm_resolve_modules(ScriptStack *vm)
{
    s32 i;
    s32 j;
    char *name;

    for (i = 0; i < vm->unk520; i++)
    {
        name = vm_pstr_to_cstr(vm_pstr_table_get(vm->unk524, i));
        for (j = 0; j < 32; j++)
        {
            if (strcmp(name, (const char *)D_80076EF4[j]) == 0)
            {
                vm->unk5C4[i] = j;
                break;
            }
        }
        heap_free(name);
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x8009FFC0 - Retorna ponteiro para a definição da classe `index` na tabela
 *              de classes (unk53C): cada classe tem [nCampos, ids...] + [nMétodos, ...]
 * ---------------------------------------------------------------------------- */
u8 *vm_get_class_def(ScriptStack *vm, u16 index)
{
    u8 *ptr = vm->unk53C;
    u16 i;

    i = index;
    while ((i = i - 1) != 0xFFFF)
    {
        ptr += (*ptr * 2) + 1;
        ptr += (*ptr * 6) + 1;
    }
    return ptr;
}

/* ----------------------------------------------------------------------------
 * 0x800A0020 - Busca uma função nativa pelo nome (Pascal string) na lista
 *              D_80076DF4 do módulo `moduleIdx`
 * ---------------------------------------------------------------------------- */
ScriptEntry *vm_find_native_func(ScriptStack *vm, s32 moduleIdx, u8 *namePstr)
{
    ScriptEntry *entry;
    char *name;

    name = vm_pstr_to_cstr(namePstr);
    entry = D_80076DF4[vm->unk5C4[moduleIdx]];
    while (entry != NULL)
    {
        if (strcmp(entry->name, name) == 0)
        {
            heap_free(name);
            return entry;
        }
        entry = entry->next;
    }
    heap_free(name);
    return NULL;
}

/* ----------------------------------------------------------------------------
 * 0x800A00B4 - Busca uma entrada nativa pelo nome (Pascal string) na 2ª lista
 *              D_80076E74 do módulo `moduleIdx`
 * ---------------------------------------------------------------------------- */
ScriptEntry *vm_find_native_obj(ScriptStack *vm, s32 moduleIdx, u8 *namePstr)
{
    ScriptEntry *entry;
    char *name;

    name = vm_pstr_to_cstr(namePstr);
    entry = D_80076E74[vm->unk5C4[moduleIdx]];
    while (entry != NULL)
    {
        if (strcmp(entry->name, name) == 0)
        {
            heap_free(name);
            return entry;
        }
        entry = entry->next;
    }
    heap_free(name);
    return NULL;
}

/* ----------------------------------------------------------------------------
 * 0x800A0148 - Registra uma entrada nativa (`entry`) sob o módulo `name`
 *              (criando o módulo em D_80076EF4 caso ainda não exista)
 * ---------------------------------------------------------------------------- */
s32 vm_register_native(ScriptEntry *entry, const char *name)
{
    s32 i;

    for (i = 0; i < 32; i++)
    {
        if (strcmp(name, (const char *)D_80076EF4[i]) == 0)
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
                strcpy((char *)D_80076EF4[i], name);
                break;
            }
        }
    }

    entry->next = D_80076DF4[i];
    D_80076DF4[i] = entry;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A0220 - Faz parse do cabeçalho .osi (pula 7 bytes mágicos) e preenche
 *              os ponteiros das tabelas da VM sem alocar o array de globais
 * ---------------------------------------------------------------------------- */
s32 vm_parse_osi_header(ScriptStack *vm, u8 *data)
{
    u8 *ptr;
    u16 i;

    vm->codeBase = data;
    ptr = data + 7;

    vm_read_u16(&vm->unk520, &ptr);
    vm->unk524 = ptr;
    ptr = vm_pstr_table_get(ptr, vm->unk520);

    vm_read_u16(&vm->unk528, &ptr);
    vm->stringTable = ptr;
    ptr = vm_pstr_table_get(ptr, vm->unk528);

    vm_read_u16(&vm->globalCount, &ptr);
    vm_read_u16(&vm->unk532, &ptr);
    vm->unk534 = ptr;
    i = vm->unk532;
    while ((i = i - 1) != 0xFFFF)
    {
        ptr += *ptr + 5;
    }

    vm_read_u16(&vm->unk538, &ptr);
    vm->unk53C = ptr;
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A0308 - Faz parse completo do .osi e aloca o array de variáveis globais
 *              (inicializando todas com tag 0x0F = NULL)
 * ---------------------------------------------------------------------------- */
s32 vm_load_osi(ScriptStack *vm, u8 *data)
{
    u8 *ptr;
    u16 i;

    vm->codeBase = data;
    ptr = data + 7;

    vm_read_u16(&vm->unk520, &ptr);
    vm->unk524 = ptr;
    ptr = vm_pstr_table_get(ptr, vm->unk520);

    vm_read_u16(&vm->unk528, &ptr);
    vm->stringTable = ptr;
    ptr = vm_pstr_table_get(ptr, vm->unk528);

    vm_read_u16(&vm->globalCount, &ptr);
    vm->globalValues = (s32 *)mem_alloc(vm->globalCount * 5);
    vm->globalTypes = (u8 *)(vm->globalValues + vm->globalCount);
    memset(vm->globalTypes, 0xF, vm->globalCount);

    vm_read_u16(&vm->unk532, &ptr);
    vm->unk534 = ptr;
    i = vm->unk532;
    while ((i = i - 1) != 0xFFFF)
    {
        ptr += *ptr + 5;
    }

    vm_read_u16(&vm->unk538, &ptr);
    vm->unk53C = ptr;
    i = vm->unk520;
    while ((i = i - 1) != 0xFFFF)
    {
        vm->unk5C4[0] = -1;
    }
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800A045C - Procura uma função pelo nome na tabela de funções (unk534) e
 *              posiciona `vm->pc` no offset de bytecode dela (retorna 2 se não achar)
 * ---------------------------------------------------------------------------- */
s32 vm_set_entry_func(ScriptStack *vm, const char *name)
{
    s32 offset;
    u8 *ptr;
    s32 i;
    u8 len;

    i = vm->unk532;
    ptr = vm->unk534;
    for (i--; i != -1; i--)
    {
        len = *ptr++;
        if (strncmp(name, (const char *)ptr, len) == 0)
        {
            ptr += len;
            vm_read_s32(&offset, &ptr);
            vm->pc = vm->codeBase + offset;
            return 0;
        }
        ptr += len + 4;
    }
    return 2;
}
