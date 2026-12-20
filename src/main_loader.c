#include "ultra64.h"

/* ============================================================================
 * 0x8000A0E0..0x8000A5B0 — Alocador com cache/eviction, DMA e troca de overlays
 * ============================================================================ */

/* Nó de recurso em cache (texturas, modelos, dados) gerenciado por func_8000A0E0 */
typedef struct CacheNode_s
{
    struct CacheNode_s *next; /* 0x00 - próximo nó na lista encadeada */
    u8 refCount;              /* 0x04 - 0 = livre para ser descartado se faltar RAM */
    void *dataPtr;            /* 0x08 - buffer principal alocado */
    void *auxPtr1;            /* 0x0C - buffer auxiliar opcional 1 */
    void *auxPtr2;            /* 0x10 - buffer auxiliar opcional 2 */
} CacheNode;

/* Gerenciador global de cache de recursos (0x800E6488) */
typedef struct
{
    s32 evictListIdx;         /* 0x00 (0x800E6488) - qual lista (0..2) tentar limpar */
    CacheNode *list0;         /* 0x04 (0x800E648C) - lista de recursos 0 */
    CacheNode *list1;         /* 0x08 (0x800E6490) - lista de recursos 1 */
    CacheNode *list2;         /* 0x0C (0x800E6494) - lista de recursos 2 */
    s32 unk10;                /* 0x10 (0x800E6498) */
    OSMesgQueue lockQ;        /* 0x14 (0x800E649C) - mutex via OSMesgQueue */
} CacheManager;

/* Globais de alocação, framebuffers e sistema de arquivos (UFS) */
extern s32 D_80030D88;        /* Flag: 0 = cache ainda não ativo; != 0 = cache ativo */
extern void *D_8003B8EC;      /* Framebuffer 0 (pintado de cinza em caso de OOM fatal) */
extern void *D_8003B8F0;      /* Framebuffer 1 */
extern s32 D_80030D4C;        /* Largura da tela (640) */
extern s32 D_80030D50;        /* Altura da tela (480) */
extern CacheManager D_800E6488;
extern OSPiHandle *D_8003CAD0;/* Handle PI do Cartucho */
extern OSMesgQueue D_8006FDF8;/* Fila de conclusão de DMA */
extern void *D_80033AE0;      /* Ponteiro em RAM para a tabela de diretório do UFS */
extern s32 D_80030E20;

/* Símbolos de fronteira de ROM/VRAM dos overlays e da tabela UFS */
extern u32 D_38900;           /* ovl_menu ROM start */
extern u32 D_4CC90;           /* ovl_menu ROM end */
extern u32 D_63120;           /* ovl_race ROM start */
extern u32 D_A0020;           /* ovl_race ROM end */
extern u32 D_80099220;        /* VRAM base compartilhada pelos overlays */
extern u32 D_80099220_a;      /* Alias: ovl_race VRAM start */
extern u32 D_80099220_b;      /* Alias: ovl_race .text start */
extern u32 D_80099220_c;      /* Alias: ovl_menu VRAM start */
extern u32 D_80099220_d;      /* Alias: ovl_menu .text start */
extern u32 D_800AA370;        /* ovl_menu .text end / .data start */
extern u32 D_800AE210;        /* ovl_menu VRAM end (fim do BSS) */
extern u32 D_800D4440;        /* ovl_race .text end / .data start */
extern u32 D_800EB100;        /* ovl_race VRAM end (fim do BSS) */
extern u8 D_AC380[];          /* Tabela de diretório UFS (ROM start) */
extern u8 D_ACC70[];          /* Tabela de diretório UFS (ROM end) / início dos assets */

/* Protótipos externos */
void *func_8000F544(s32 size);
void func_8000F6F0(void *ptr);
void func_800073DC(void);
void func_80009590(void);
void func_80010C04(s32, s32);
void func_80016830(u32 *, u32 *, u32 *, u32 *, u32 *, u32 *);
void func_8009A2B4(void);     /* Ponto de entrada do overlay de Menu (ovl_menu) */
void func_800B4870(void);     /* Ponto de entrada do overlay de Corrida (ovl_race) */

/* ----------------------------------------------------------------------------
 * 0x8000A0E0 - Alocador de memória com descarte automático de cache (eviction)
 * - Se o cache ainda não estiver ativo (D_80030D88 == 0), tenta alocar direto;
 *   se faltar RAM, pinta os dois framebuffers com 0x7F (tela de crash) e trava.
 * - Se o cache estiver ativo, tenta alocar e, quando falta RAM, adquire o lock
 *   e libera nós não utilizados (refCount == 0) das 3 listas encadeadas até
 *   conseguir espaço.
 * ---------------------------------------------------------------------------- */
void *func_8000A0E0(s32 size)
{
    void *ptr;
    CacheNode *node;
    CacheNode *prev;
    CacheNode *next;

    if (D_80030D88 == 0)
    {
        ptr = func_8000F544(size);
        if (ptr == NULL)
        {
            memset(D_8003B8EC, 0x7F, D_80030D4C * (D_80030D50 << 1));
            memset(D_8003B8F0, 0x7F, D_80030D4C * (D_80030D50 << 1));
            osWritebackDCacheAll();
            while (1)
            {
            }
        }
        return ptr;
    }

    D_800E6488.evictListIdx = 1;
    do
    {
        ptr = func_8000F544(size);
        if (ptr != NULL)
        {
            break;
        }
        osSendMesg(&D_800E6488.lockQ, NULL, OS_MESG_BLOCK);
        switch ((u32)D_800E6488.evictListIdx)
        {
        case 0:
            node = D_800E6488.list0;
            prev = node;
            if (node->refCount == 0)
            {
                D_800E6488.list0 = node->next;
                func_8000F6F0(node->dataPtr);
                if (node->auxPtr1 != NULL)
                {
                    func_8000F6F0(node->auxPtr1);
                }
                if (node->auxPtr2 != NULL)
                {
                    func_8000F6F0(node->auxPtr2);
                }
                func_8000F6F0(node);
                osRecvMesg(&D_800E6488.lockQ, NULL, OS_MESG_BLOCK);
                continue;
            }
            break;
        case 1:
            node = D_800E6488.list1;
            prev = node;
            if (node->refCount == 0)
            {
                D_800E6488.list1 = node->next;
                func_8000F6F0(node->dataPtr);
                if (node->auxPtr1 != NULL)
                {
                    func_8000F6F0(node->auxPtr1);
                }
                if (node->auxPtr2 != NULL)
                {
                    func_8000F6F0(node->auxPtr2);
                }
                func_8000F6F0(node);
                osRecvMesg(&D_800E6488.lockQ, NULL, OS_MESG_BLOCK);
                continue;
            }
            break;
        case 2:
            node = D_800E6488.list2;
            prev = node;
            if (node->refCount == 0)
            {
                D_800E6488.list2 = node->next;
                func_8000F6F0(node->dataPtr);
                func_8000F6F0(node);
                osRecvMesg(&D_800E6488.lockQ, NULL, OS_MESG_BLOCK);
                continue;
            }
            break;
        default:
            D_800E6488.evictListIdx = 1;
            osRecvMesg(&D_800E6488.lockQ, NULL, OS_MESG_BLOCK);
            continue;
        }

        next = node->next;
        if (next != NULL)
        {
            node = next;
            while (node->refCount != 0 && node->next != NULL)
            {
                prev = node;
                node = node->next;
            }
            if (node->refCount == 0 && node != NULL)
            {
                prev->next = node->next;
                func_8000F6F0(node->dataPtr);
                if (node->auxPtr1 != NULL)
                {
                    func_8000F6F0(node->auxPtr1);
                }
                if (node->auxPtr2 != NULL)
                {
                    func_8000F6F0(node->auxPtr2);
                }
                func_8000F6F0(node);
            }
            else
            {
                D_800E6488.evictListIdx++;
                D_800E6488.evictListIdx %= 4;
            }
        }
        else
        {
            D_800E6488.evictListIdx++;
            D_800E6488.evictListIdx %= 4;
        }
        osRecvMesg(&D_800E6488.lockQ, NULL, OS_MESG_BLOCK);
    } while (ptr == NULL);

    return ptr;
}

/* ----------------------------------------------------------------------------
 * 0x8000A3B0 - Executa uma corrida trocando overlays em 0x80099220
 * 1. Carrega o overlay de Corrida (ROM 0x063120..0x0A0020 -> RAM 0x80099220).
 * 2. Executa func_800B4870() (loop completo da corrida).
 * 3. Ao sair da corrida, recarrega o overlay de Menu (ROM 0x038900..0x04CC90).
 * ---------------------------------------------------------------------------- */
void func_8000A3B0(void)
{
    func_80016830(&D_63120, &D_A0020, &D_80099220_a, &D_800EB100, &D_80099220_b, &D_800D4440);
    func_800B4870();
    func_80016830(&D_38900, &D_4CC90, &D_80099220_c, &D_800AE210, &D_80099220_d, &D_800AA370);
}

/* ----------------------------------------------------------------------------
 * 0x8000A444 - Leitura síncrona via DMA do Cartucho (ROM -> RAM)
 * Invalida o cache de dados, dispara osEPiStartDma e bloqueia até concluir.
 * ---------------------------------------------------------------------------- */
void func_8000A444(u32 devAddr, u32 size, void *dramAddr)
{
    OSIoMesg dmaMesg;

    if (size != 0)
    {
        osInvalDCache(dramAddr, size);
        dmaMesg.size = size;
        dmaMesg.hdr.pri = OS_MESG_PRI_NORMAL;
        dmaMesg.devAddr = devAddr;
        dmaMesg.dramAddr = dramAddr;
        dmaMesg.hdr.retQueue = &D_8006FDF8;
        osEPiStartDma(D_8003CAD0, &dmaMesg, OS_READ);
        osRecvMesg(&D_8006FDF8, NULL, OS_MESG_BLOCK);
    }
}

/* ----------------------------------------------------------------------------
 * 0x8000A4C8 - Carrega a tabela de diretório do sistema de arquivos (UFS)
 * Aloca buffer em D_80033AE0 e lê ROM 0x0AC380..0x0ACC70 (0x8F0 bytes) via DMA.
 * ---------------------------------------------------------------------------- */
void func_8000A4C8(void)
{
    func_80009590();
    D_80033AE0 = func_8000A0E0(D_ACC70 - D_AC380);
    func_8000A444((u32)D_AC380, D_ACC70 - D_AC380, D_80033AE0);
}

/* ----------------------------------------------------------------------------
 * 0x8000A524 - Entrada principal do jogo (chamada ao final de boot.c / mainproc)
 * Inicializa subsistemas, carrega o overlay de Menu (0x038900..0x04CC90) em
 * 0x80099220, carrega a tabela UFS e salta para o Menu (func_8009A2B4).
 * ---------------------------------------------------------------------------- */
void func_8000A524(void)
{
    func_800073DC();
    func_80010C04(0, 0xD431);
    func_80010C04(1, D_80030E20);
    func_80016830(&D_38900, &D_4CC90, &D_80099220_c, &D_800AE210, &D_80099220_d, &D_800AA370);
    func_8000A4C8();
    func_8009A2B4();
}
