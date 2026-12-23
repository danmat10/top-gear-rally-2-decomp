#include "ultra64.h"
#include "include_asm.h"

/* ============================================================================
 * 0x80003870..0x80004000 — Módulo inicial de boot, threads, vídeo e áudio
 * ============================================================================ */

/* Globais de threads, PI, vídeo (VI/Scheduler) e framebuffers */
extern OSThread D_80037D08;      /* Thread idle */
extern u8 D_800380B8[];          /* Stack da thread idle */
extern OSPiHandle *D_8003CAD0;   /* Handle do Cartucho (Cart ROM) */
extern OSPiHandle *D_8003CB18;   /* Handle do 64DD (Drive ROM) */
extern OSMesg *D_8003EFB8;       /* Buffer de mensagens do PI Manager */
extern u32 D_80072510;           /* Stack da thread principal (mainproc) */
extern OSThread *D_80075E68;     /* Thread principal do jogo (mainproc) */
extern OSMesgQueue *D_80077180;  /* Fila de comandos do PI Manager */
extern u32 D_800AE210;           /* Fim de segmento (usado para calcular início da heap) */
extern u32 D_800EB100;           /* Fim de segmento (usado para calcular início da heap) */

extern OSViMode D_80034670;      /* OSViMode NTSC (640x480) */
extern OSViMode D_80034F30;      /* OSViMode MPAL (640x480) */
extern OSViMode D_80043238;      /* OSViMode ativo do jogo */
extern void *D_8003B8EC[];       /* Framebuffer 0 (640x480, 16-bit) */
extern s32 D_8003B8F0;           /* Framebuffer 1 (640x480, 16-bit) */
extern s32 D_800411F4;           /* Framebuffer 2 / Z-buffer (640x480, 16-bit) */
extern s32 D_80076210;           /* Instância global do Scheduler (OSSched) */
extern s32 D_80030D4C;           /* Largura da tela (640) */
extern s32 D_80030D50;           /* Altura da tela (480) */

extern s32 D_80041180;           /* Buffer de mensagens de retrace (VSync) */
extern s32 D_800432A4;           /* Cliente do Scheduler para VSync */
extern s32 D_800432B8;           /* Fila de mensagens de VSync */
extern s32 D_80037D00;           /* 2º cliente do Scheduler */
extern OSMesg D_8003EF90;        /* Buffer de mensagens do 2º cliente do Scheduler */
extern OSMesgQueue D_80043288;   /* Fila de mensagens do 2º cliente do Scheduler */
extern OSMesgQueue D_8006FDF8;   /* Fila de mensagens principal */
extern OSMesg D_800761A8;        /* Buffer da fila de mensagens principal */

/* Globais de Áudio / RSP */
extern OSMesgQueue D_800991E8;   /* Fila de conclusão das tarefas de áudio no RSP */
extern u64 D_80001270[];         /* rspbootTextStart (microcode de boot do RSP) */
extern u64 D_80001340[];         /* rspbootTextEnd */
extern s32 D_80030D6C;           /* Flag/ponteiro de pendência antes de enviar áudio */
extern s32 D_80030D40;
extern s32 D_8003171C;
extern s32 D_8003178C;
extern s32 D_80035B00;           /* Nome/descritor de arquivo de áudio 1 */
extern s32 D_80035B0C;           /* Nome/descritor de arquivo de áudio 2 */
extern s32 D_80035B18;           /* Nome/descritor de banco de samples (ROM) */
extern s32 D_8003EFB4;
extern s32 D_80041160;
extern s32 D_80041168;
extern OSMesg D_80041178[];      /* Buffer de 1 mensagem para D_800991E8 */
extern s32 D_800411E8;
extern s32 D_80043320;           /* Heap de áudio (~183 KB) */
extern u8 D_ACC70[];             /* Offset base de assets na ROM */

/* Structs locais usadas na inicialização do subsistema de áudio */
typedef struct
{
    s32 unk00;    /* 0x00 */
    s32 unk04;    /* 0x04 */
    s32 unk08;    /* 0x08 */
    s32 unk0C;    /* 0x0C - prioridade da thread de áudio (0x69 = 105) */
    void *unk10;  /* 0x10 - ponteiro para heap de áudio (&D_80043320) */
    s32 unk14;    /* 0x14 - tamanho da heap de áudio (0x2CAD8 bytes) */
    s32 unk18;    /* 0x18 */
    u32 unk1C;    /* 0x1C - endereço ROM do banco de áudio */
    s32 unk20;    /* 0x20 */
    s32 unk24;    /* 0x24 */
    s32 unk28;    /* 0x28 */
    s32 unk2C;    /* 0x2C - taxa de amostragem (0x2B11 = 11025 Hz) */
    s32 unk30;    /* 0x30 - tamanho de buffer (0x1000 = 4096) */
    s32 unk34;    /* 0x34 */
    s32 unk38;    /* 0x38 - taxa de atualização (0x3C = 60 Hz) */
    s32 unk3C;    /* 0x3C */
    s32 unk40;    /* 0x40 - não inicializado */
    s32 unk44;    /* 0x44 - não inicializado */
} UnkAudioConfig; /* 0x48 bytes */

typedef struct
{
    s32 pad00[6];
    u32 unk18;    /* Offset do arquivo no sistema de arquivos (UFS) */
} UnkFileEntry;

/* Protótipos internos e externos */
void idle_thread_entry(void *arg);
void main_thread_entry(void *arg);
void framebuffers_alloc(void);
void game_main(void);
void func_8000EA90(void);
void func_8000EEA4(void *, s32 *, s32 *);
void func_800106D4(s32, void *, UnkFileEntry **);
void func_8002B1FC(UnkAudioConfig *, s32);
s32 func_8002BFD0(s32);
void func_8002C00C(void *);

/* ----------------------------------------------------------------------------
 * 0x80003870 - boot()
 * Ponto de entrada em C (chamado pelo stub assembly entrypoint em 0x80000400).
 * Inicializa a libultra, limpa o TLB e cria/inicia a thread idle (ID 1).
 * ---------------------------------------------------------------------------- */
void boot(void)
{
    osInitialize();
    osUnmapTLBAll();
    osCreateThread(&D_80037D08, 1, idle_thread_entry, NULL, D_800380B8, 10);
    osStartThread(&D_80037D08);
}

/* ----------------------------------------------------------------------------
 * 0x800038D4 - Stub vazio (retorna sempre 0; provável código de debug removido)
 * ---------------------------------------------------------------------------- */
s32 func_800038D4(void)
{
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800038DC - Stub vazio (retorna sempre 0; provável código de debug removido)
 * ---------------------------------------------------------------------------- */
s32 func_800038DC(s32 arg0, s32 arg1)
{
    return 0;
}

/* ----------------------------------------------------------------------------
 * 0x800038E4 - Thread idle (ID 1)
 * 1. Inicializa os drivers de Cartucho (PI) e 64DD e inicia o PI Manager.
 * 2. Inicializa o gerenciador de memória (heap) até o fim da RDRAM (4MB ou 8MB).
 * 3. Cria e inicia a thread principal do jogo (main_thread_entry, ID 4, pri 8).
 * 4. Rebaixa a própria prioridade para OS_PRIORITY_IDLE (0) e entra no loop ocioso.
 * ---------------------------------------------------------------------------- */
void idle_thread_entry(void *arg)
{
    void *heapStart;

    D_8003CAD0 = osCartRomInit();
    D_8003CB18 = osDriveRomInit();
    osCreatePiManager(OS_PRIORITY_PIMGR, &D_80077180, &D_8003EFB8, 10);

    heapStart = &D_800EB100;
    if ((u32)&D_800EB100 < (u32)&D_800AE210)
    {
        heapStart = &D_800AE210;
    }

    /* osMemSize - 0x80000000 em aritmética u32 equivale a 0x80000000 + osMemSize (fim da RDRAM) */
    func_8000F000(heapStart, osMemSize - 0x80000000);
    func_8000F0E8(1);
    func_800038DC(0, 0);

    osCreateThread(&D_80075E68, 4, main_thread_entry, arg, &D_80072510, 8);
    osStartThread(&D_80075E68);
    osSetThreadPri(NULL, OS_PRIORITY_IDLE);
    func_80010C30();
}

/* ----------------------------------------------------------------------------
 * 0x800039D4 - Inicializa vídeo (VI), framebuffers (640x480) e Scheduler (OSSched)
 * Seleciona modo NTSC ou MPAL conforme osTvType (trava se PAL na ROM USA),
 * inicia o Scheduler com retraceCount=1 e configura opções do VI.
 * ---------------------------------------------------------------------------- */
void video_init(void)
{
    D_800411F4 = NULL;
    D_8003B8F0 = NULL;
    D_8003B8EC[0] = NULL;
    framebuffers_alloc();

    if (osTvType == OS_TV_MPAL)
    {
        D_80043238 = D_80034F30;
    }
    else if (osTvType == OS_TV_NTSC)
    {
        D_80043238 = D_80034670;
    }
    else
    {
        while (1)
        {
        }
    }

    osCreateScheduler(&D_80076210, &D_80043238, 1);
    osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
    osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
}

/* ----------------------------------------------------------------------------
 * 0x80003AE0 - Cria fila de mensagens de VSync e registra cliente no Scheduler
 * ---------------------------------------------------------------------------- */
void vsync_client_init(void)
{
    osCreateMesgQueue(&D_800432B8, &D_80041180, 3);
    osScAddClient(&D_80076210, &D_800432A4, &D_800432B8);
}

/* ----------------------------------------------------------------------------
 * 0x80003B30 - Aguarda o próximo retrace (VSync) e descarta mensagens excedentes
 * ---------------------------------------------------------------------------- */
void vsync_wait(void)
{
    OSMesg msg;

    do
    {
        osRecvMesg(&D_800432B8, &msg, OS_MESG_BLOCK);
    } while (msg != (OSMesg)&D_80076210);

    while (osRecvMesg(&D_800432B8, NULL, OS_MESG_NOBLOCK) != -1)
    {
    }
}

/* ----------------------------------------------------------------------------
 * 0x80003B94 - Envia uma tarefa de Áudio (M_AUDTASK) para o RSP via Scheduler
 * Monta a estrutura OSScTask com o microcode de boot + microcode de áudio,
 * envia para a fila do Scheduler e aguarda o término da execução no RSP.
 * ---------------------------------------------------------------------------- */
void audio_submit_rsp_task(UnkAudioArg *audioArg)
{
    OSScTask task;

    task.next = NULL;
    task.msgQ = &D_800991E8;
    task.msg = NULL;
    task.list.t.data_ptr = audioArg->data_ptr;
    task.list.t.data_size = audioArg->data_size;
    task.list.t.type = M_AUDTASK;
    task.list.t.ucode_boot = D_80001270;
    task.list.t.ucode_boot_size = (u32)D_80001340 - (u32)D_80001270;
    task.list.t.flags = 0;
    task.list.t.ucode = audioArg->ucode;
    task.list.t.ucode_data = audioArg->ucode_data;
    task.list.t.ucode_size = SP_UCODE_SIZE;
    task.list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    task.list.t.dram_stack = NULL;
    task.list.t.dram_stack_size = 0;
    task.list.t.output_buff = NULL;
    task.list.t.output_buff_size = NULL;
    task.list.t.yield_data_ptr = NULL;
    task.list.t.yield_data_size = 0;

    if (D_80030D6C != 0)
    {
        func_80011F44(D_80030D6C);
        while (D_80030D6C != 0)
        {
            osYieldThread();
        }
    }

    osSendMesg(osScGetCmdQ(&D_80076210), (OSMesg)&task, OS_MESG_BLOCK);
    osRecvMesg(&D_800991E8, NULL, OS_MESG_BLOCK);
}

/* ----------------------------------------------------------------------------
 * 0x80003C98 - Inicializa o subsistema de Áudio
 * Carrega os bancos de som, configura taxa de 11025 Hz / 60 Hz e heap de áudio
 * (~183 KB em D_80043320) e inicia o driver/player de áudio.
 * ---------------------------------------------------------------------------- */
void audio_init(void)
{
    UnkAudioConfig audioCfg;
    s32 fileSize;
    UnkFileEntry *fileEntry;

    osCreateMesgQueue(&D_800991E8, D_80041178, 1);
    func_8002C00C(&D_80030D40);
    func_8000EEA4(&D_80035B00, &D_8003EFB4, &fileSize);
    func_8000EEA4(&D_80035B0C, &D_800411E8, &fileSize);
    osWritebackDCacheAll();
    func_800106D4(D_80041168, &D_80035B18, &fileEntry);

    audioCfg.unk00 = 0;
    audioCfg.unk04 = 0x30;
    audioCfg.unk08 = 0;
    audioCfg.unk0C = 0x69;
    audioCfg.unk10 = &D_80043320;
    audioCfg.unk14 = 0x2CAD8;
    audioCfg.unk18 = D_8003EFB4;
    audioCfg.unk24 = 0x40;
    audioCfg.unk1C = fileEntry->unk18 + (u32)D_ACC70;
    audioCfg.unk20 = D_800411E8;
    audioCfg.unk2C = 0x2B11; /* 11025 Hz */
    audioCfg.unk28 = 0x100;

    audioCfg.unk30 = 0x1000;
    audioCfg.unk34 = 1;
    audioCfg.unk38 = 0x3C;   /* 60 Hz */
    audioCfg.unk3C = 0x400;

    D_80041160 = D_8003171C;
    func_8002B1FC(&audioCfg, D_8003171C);
    D_8003178C = func_8002BFD0(D_800411E8);
}

/* ----------------------------------------------------------------------------
 * 0x80003DF0 - Registra um 2º cliente (provavelmente gráficos) no Scheduler
 * ---------------------------------------------------------------------------- */
void gfx_client_init(void)
{
    osCreateMesgQueue(&D_80043288, &D_8003EF90, 1);
    osScAddClient(&D_80076210, &D_80037D00, &D_80043288);
}

/* ----------------------------------------------------------------------------
 * 0x80003E40 - Inicializa subsistemas auxiliares antes do loop principal
 * ---------------------------------------------------------------------------- */
void func_80003E40(void)
{
    func_8000FC80(1);
    func_8001206C();
}

/* ----------------------------------------------------------------------------
 * 0x80003E64 - Thread principal do jogo (mainproc, ID 4)
 * Orquestra toda a inicialização: vídeo, filas, sistema de arquivos, áudio,
 * Scheduler e finalmente chama game_main() (loop principal do jogo).
 * ---------------------------------------------------------------------------- */
void main_thread_entry(void *arg)
{
    video_init();
    osCreateMesgQueue(&D_8006FDF8, &D_800761A8, 1);
    func_8000EA90();
    audio_init();
    gfx_client_init();
    func_80003E40();
    game_main();
}

/* ----------------------------------------------------------------------------
 * 0x80003EC0 - Aloca os 3 framebuffers em alta resolução (640x480, 16-bit)
 * Cada buffer tem 0x96000 bytes (640 * 480 * 2 = 614.400 bytes).
 * Libera buffers anteriores se existirem e trava em loop se faltar memória.
 * ---------------------------------------------------------------------------- */
void framebuffers_alloc(void)
{
    if (D_8003B8EC[0] != NULL)
    {
        heap_free(D_8003B8EC[0]);
    }
    if (D_8003B8F0 != NULL)
    {
        heap_free(D_8003B8F0);
    }
    if (D_800411F4 != NULL)
    {
        heap_free(D_800411F4);
    }

    D_80030D4C = 640;
    D_80030D50 = 480;

    D_8003B8EC[0] = func_8000F5B0(0x96000, osMemSize + 0x7FD69000);
    if (D_8003B8EC[0] == NULL)
    {
        func_8000F7C4();
        while (1)
        {
        }
    }

    D_8003B8F0 = func_8000F5B0(0x96000, osMemSize + 0x7FF00000);
    if (D_8003B8F0 == NULL)
    {
        func_8000F7C4();
        while (1)
        {
        }
    }

    D_800411F4 = func_8000F5B0(0x96000, 0x80260000);
    if (D_800411F4 == NULL)
    {
        func_8000F7C4();
        while (1)
        {
        }
    }
}

/* ----------------------------------------------------------------------------
 * 0x80003FDC - Wrapper simples que consulta o registrador de status de áudio (AI)
 * ---------------------------------------------------------------------------- */
void audio_get_status(void)
{
    osAiGetStatus();
}
