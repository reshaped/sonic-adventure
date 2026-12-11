/* the stand-ins for the SDK's sound library that aicaflow_sound.h names,
 * where dc.mk's AICAFLOW builds the game with AICAFLOW_SOUND.
 *
 * sdLibInit's stand-in takes the sound processor's DMA and interrupt, and
 * sdDrvInit's starts AICAflow from the driver the game read into its memory
 * block: masaru.drv, which on dc.mk's disc holds AICAflow's firmware in
 * place of the SDK's driver, and the table of QSound's places from that
 * driver behind it. the memory blocks keep what the game gives
 * them, and the MIDI ports their handles.
 *
 * a program bank goes to sound memory through AICAflow and a sequence bank
 * stays in main memory, and the MIDI messages the game sends its ports and
 * the sequences it starts on them play from them (sfx.h).
 *
 * the DSP's program and output banks are kept there too, and setting the
 * effect installs the program as AICAflow's DSP scene, whose levels and
 * QSound's places then change as the game gives them (fx.h).
 *
 * not yet: the one-shot banks, which are taken and dropped: nothing the
 * game calls plays them */
#include <engine/dc/aicaflow/aicaflow_shinobi.h>
#include <engine/dc/aicaflow/aicaflow_sound.h>
#include <engine/dc/aicaflow/fx.h>
#include <engine/dc/aicaflow/sfx.h>

#include <aicaflow/host.h>
#include <aicaflow/protocol.h>
#include <platform_shim.h>

#include <sg_xpt.h>
#include <shinobi.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* a bank's work runs on a stack of this many bytes. a thread of the game's
 * (src/system/thread.c) has 4 KB of the game's heap, its own record among
 * them, and a cutscene's thread loads the cutscene's banks. AICAflow's
 * upload and the effects' setup need more, 5128 bytes at most in the demos,
 * and what they wrote under the stack was the heap's block below it: a
 * task's record, which the game followed once the cutscene ended */
#define DOWNLOAD_STACK 0x3000
/* the memory blocks the game sets up at once */
#define MEMORY_BLOCKS 8
/* the program banks sound memory holds at once: the game numbers them from
 * 0 to 8 */
#define BANKS 16
/* the oldest multi unit sd_multi_unit_download.c takes as it stands */
#define MULTI_UNIT_VER 1
/* the kind of a MIDI message, and the first of the system messages */
#define MES_KIND 0xf0
#define MES_SYSTEM 0xf0

/* the head of a multi unit, as sd_multi_unit_download.c reads it, and the
 * record of each bank it carries */
struct multi_unit_head {
    SDE_DATA_TYPE type;
    Sint8 ver;
    Uint8 unk_05[3];
    Sint32 num;
    Uint8 unk_0c[20];
};
struct multi_unit_bank {
    SDE_DATA_TYPE type;
    Sint32 bank;
    Sint32 adr; /* where the SDK put the bank: AICAflow places its own */
    Sint32 size;
    Sint32 data_ofs; /* where its data lies, in bytes from the unit's start */
    Sint32 data_size; /* the data's bytes, or 0 or less for none */
    Sint32 unk_18[2];
};

struct memory_block {
    Bool used;
    const void *data;
    Sint32 size;
};

/* a program bank in sound memory: its number, and AICAflow's asset, which is
 * AFX_ASSET_INVALID, 0, for none */
struct bank {
    Sint32 number;
    afx_asset_t asset;
};

static Bool library;
static Bool started;
static struct memory_block memory_blocks[MEMORY_BLOCKS];
static struct bank banks[BANKS];
/* the stack a bank's work runs on, once sdDrvInit's stand-in has it from the
 * SDK's heap, and whether that work is on it now */
static Uint8 *download_stack;
static Bool download_stack_held;
static SDHANDLE handles[SDD_MIDI_PORT_MAX];
static Bool ports_open[SDD_MIDI_PORT_MAX];

SDE_ERR afx_sdLibInit(void *wrk_ptr, Sint32 mem_blk_handle_max,
                      Sint32 second_host_cmd_max)
{
    (void)wrk_ptr;
    (void)mem_blk_handle_max;
    (void)second_host_cmd_max;
    if (!library) {
        afx_mw_counts.init = afx_shinobi_init();
        if (afx_mw_counts.init != 0) {
            return SDE_ERR_NO_INIT;
        }
        library = TRUE;
    }
    return SDE_ERR_NOTHING;
}

/* the SDK's driver: AICAflow starts in its place, from the firmware the
 * block holds, whose header gives its size, as the game sets the block's
 * to 0. afx_init refuses any other file. the game calls again once it has
 * destroyed the block, which finds AICAflow started or not */
SDE_ERR afx_sdDrvInit(SDMEMBLK handle)
{
    const struct memory_block *block = (const struct memory_block *)handle;
    afx_firmware_info_t info;
    Uint32 began;

    if (started) {
        return SDE_ERR_NOTHING;
    }
    if (!library || block == NULL || !block->used || block->data == NULL) {
        return SDE_ERR_NO_INIT;
    }
    began = (Uint32)afx_host_timer_ms_gettime64();
    memcpy(&info, (const uint8_t *)block->data + AFX_FIRMWARE_INFO_OFFSET,
           sizeof(info));
    afx_mw_counts.init = afx_init(block->data, info.load_bytes);
    afx_mw_counts.init_ms = (Uint32)afx_host_timer_ms_gettime64() - began;
    if (afx_mw_counts.init != 0) {
        afx_shinobi_exit();
        library = FALSE;
        return SDE_ERR_NO_INIT;
    }
    started = TRUE;
    /* QSound's places follow the firmware in the file */
    (void)afx_fx_places_attach((const uint8_t *)block->data + info.load_bytes);
    /* without it, a bank's work runs where the game called from */
    download_stack = syMalloc(DOWNLOAD_STACK);
    return SDE_ERR_NOTHING;
}

/* the SDK's server runs in the vertical blank's interrupt, where AICAflow's
 * locked calls can't: aicaflow_sound_frame does the work */
SDE_ERR afx_sdSysServer(void)
{
    return SDE_ERR_NOTHING;
}

SDE_ERR afx_sdSysFlushHostCmd(void)
{
    return SDE_ERR_NOTHING;
}

void aicaflow_sound_frame(void)
{
    if (started) {
        afx_shinobi_poll();
        afx_mw_server();
    }
}

#ifdef AICAFLOW_REPORT
/* dc.mk's AICAFLOW_REPORT: under kos-tool's GD resident, which keeps a
 * header at 0x8c004000 (its magic, its version, the GD vector, then a write
 * to the host's console), a line of the sound's counts every REPORT_FRAMES
 * frames. the write holds the game while the line goes out */
#define RESIDENT ((volatile Uint32 *)0x8c004000)
#define RESIDENT_MAGIC 0x53524447U
#define REPORT_FRAMES 300
/* the 20 names' 150 characters, ten digits each and the newline */
#define REPORT_LINE 360

typedef int (*resident_write_t)(int fd, const void *buffer, unsigned count);

static char *report_value(char *at, const char *name, Uint32 value)
{
    char digits[10];
    int count = 0;

    while (*name != '\0') {
        *at++ = *name++;
    }
    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0);
    while (count > 0) {
        *at++ = digits[--count];
    }
    return at;
}

static void report(void)
{
    static Uint32 frames;
    char line[REPORT_LINE];
    char *at = line;
    Uint32 heap_free;
    Uint32 heap_biggest;

    if (++frames % REPORT_FRAMES != 0 || RESIDENT[0] != RESIDENT_MAGIC) {
        return;
    }
    at = report_value(at, "afx notes=", afx_sfx_counts.notes);
    at = report_value(at, " unplayed=", afx_sfx_counts.unplayed);
    at = report_value(at, " steals=", afx_sfx_counts.steals);
    at = report_value(at, " dropped=", afx_sfx_counts.dropped);
    at = report_value(at, " voices=", afx_sfx_counts.voices);
    at = report_value(at, " most=", afx_sfx_counts.voices_most);
    at = report_value(at, " flows=", afx_sfx_counts.flows);
    at = report_value(at, " bad=", afx_sfx_counts.bad_splits);
    at = report_value(at, " seqs=", afx_sfx_counts.sequences);
    at = report_value(at, " seqnotes=", afx_sfx_counts.sequence_notes);
    at = report_value(at, " fx=", afx_fx_counts.installs);
    at = report_value(at, " fxno=", afx_fx_counts.refused);
    at = report_value(at, " fxms=", afx_fx_counts.ms_most);
    at = report_value(at, " uploads=", afx_mw_counts.uploads);
    at = report_value(at, " failed=", afx_mw_counts.upload_failures);
    at = report_value(at, " streams=", afx_mw_counts.starts);
    at = report_value(at, " underruns=", afx_mw_counts.underruns);
    at = report_value(at, " early=", afx_mw_counts.underruns_early);
    at = report_value(at, " gap=", afx_mw_counts.gap_frames);
    /* what the SDK's heap has free */
    syMallocStat(&heap_free, &heap_biggest);
    at = report_value(at, " heap=", heap_free);
    *at++ = '\n';
    ((resident_write_t)RESIDENT[3])(1, line, (unsigned)(at - line));
}
#endif

void aicaflow_sound_effects(void)
{
    if (started) {
        afx_sfx_frame();
        afx_fx_frame();
#ifdef AICAFLOW_REPORT
        report();
#endif
    }
}

SDE_ERR afx_sdMemBlkCreate(SDMEMBLK *handle)
{
    Sint32 i;

    for (i = 0; i < MEMORY_BLOCKS; i++) {
        if (!memory_blocks[i].used) {
            memset(&memory_blocks[i], 0, sizeof(memory_blocks[i]));
            memory_blocks[i].used = TRUE;
            *handle = (SDMEMBLK)&memory_blocks[i];
            return SDE_ERR_NOTHING;
        }
    }
    *handle = NULL;
    return SDE_ERR_HANDLE_NO_ENOUGH;
}

SDE_ERR afx_sdMemBlkDestroy(SDMEMBLK handle)
{
    if (handle == NULL) {
        return SDE_ERR_HANDLE_NULL;
    }
    ((struct memory_block *)handle)->used = FALSE;
    return SDE_ERR_NOTHING;
}

SDE_ERR afx_sdMemBlkSetPrm(SDMEMBLK handle, const void *src_blk_ptr,
                           const Sint32 src_blk_sz,
                           const SD_MEMBLK_CALLBACK_FUNC callback_func,
                           const void *callback_first_arg)
{
    struct memory_block *block = (struct memory_block *)handle;

    (void)callback_func;
    (void)callback_first_arg;
    if (block == NULL) {
        return SDE_ERR_HANDLE_NULL;
    }
    block->data = src_blk_ptr;
    block->size = src_blk_sz;
    return SDE_ERR_NOTHING;
}

/* AICAflow's uploads take its own DMA path */
SDE_ERR afx_sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE transfer_mode)
{
    (void)transfer_mode;
    return SDE_ERR_NOTHING;
}

/* program bank number's place in banks, or a free one, or null */
static struct bank *bank_find(Sint32 number)
{
    struct bank *free_bank = NULL;
    Sint32 i;

    for (i = 0; i < BANKS; i++) {
        if (banks[i].asset == AFX_ASSET_INVALID) {
            if (free_bank == NULL) {
                free_bank = &banks[i];
            }
        } else if (banks[i].number == number) {
            return &banks[i];
        }
    }
    return free_bank;
}

/* program bank number leaves sound memory, with the effects attached to it.
 * a bank a flow still holds goes once that flow does */
static void bank_drop(Sint32 number)
{
    struct bank *bank = bank_find(number);

    afx_sfx_programs_detach(number);
    if (bank != NULL && bank->asset != AFX_ASSET_INVALID &&
        bank->number == number) {
        if (afx_asset_free(bank->asset) != 0) {
            (void)afx_asset_release(bank->asset);
        }
        bank->asset = AFX_ASSET_INVALID;
    }
}

/* take size bytes at data as the bank of type and number, in place of the
 * one there was. a program bank goes to sound memory, where its effects are
 * attached, and a sequence bank and the DSP's two stay in main memory. any
 * other is dropped, as the head of this file says */
static SDE_ERR bank_upload(SDE_DATA_TYPE type, Sint32 number, const void *data,
                           Sint32 size)
{
    struct bank *bank;
    int result;

    if (!started) {
        return SDE_ERR_NO_INIT;
    }
    if (type == SDE_DATA_TYPE_MIDI_SEQ_BANK) {
        return afx_sfx_sequences_attach(number, data, (uint32_t)size) == 0
                   ? SDE_ERR_NOTHING
                   : SDE_ERR_DATA_ILLEGAL_TYPE;
    }
    if (type == SDE_DATA_TYPE_FX_PRG_BANK ||
        type == SDE_DATA_TYPE_FX_OUT_BANK) {
        return (type == SDE_DATA_TYPE_FX_PRG_BANK
                    ? afx_fx_program_attach(data, (uint32_t)size)
                    : afx_fx_output_attach(data, (uint32_t)size)) == 0
                   ? SDE_ERR_NOTHING
                   : SDE_ERR_DATA_ILLEGAL_TYPE;
    }
    if (type != SDE_DATA_TYPE_MIDI_PRG_BANK) {
        return SDE_ERR_NOTHING;
    }
    bank = bank_find(number);
    if (bank == NULL || data == NULL || size <= 0) {
        afx_mw_counts.upload_failures++;
        return SDE_ERR_PTR_NULL;
    }
    bank_drop(number);
    result = afx_sample_bank_upload(data, (uint32_t)size, &bank->asset);
    if (result != 0) {
        bank->asset = AFX_ASSET_INVALID;
        afx_mw_counts.upload_failures++;
        /* sound memory has no room for it */
        return SDE_ERR_BANK_ILLEGAL_NUM;
    }
    bank->number = number;
    afx_mw_counts.uploads++;
    if (afx_sfx_programs_attach(number, data, (uint32_t)size, bank->asset) !=
        0) {
        return SDE_ERR_DATA_ILLEGAL_TYPE;
    }
    return SDE_ERR_NOTHING;
}

/* each bank the multi unit carries data for. where it carries none, the
 * bank keeps what it had */
static SDE_ERR multi_unit_upload(const struct multi_unit_head *head)
{
    const struct multi_unit_bank *bank;
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 i;

    if (head == NULL) {
        return SDE_ERR_PTR_NULL;
    }
    if (head->type != SDE_DATA_TYPE_MULTI_UNIT) {
        return SDE_ERR_DATA_ILLEGAL_TYPE;
    }
    if (head->ver < MULTI_UNIT_VER) {
        return SDE_ERR_DATA_ILLEGAL_VER;
    }
    /* every program bank the unit replaces leaves before the first of its
     * own arrives. the SDK keeps each bank a place of its own in sound
     * memory, and AICAflow finds one for each as it comes: bank for bank,
     * the room the old ones left lay in pieces, and a stage's bank found
     * none of its size among 750 KB free. the effect's delay leaves too,
     * which lay between them and had a bank refused the same way: the next
     * frame gives it what room the banks leave */
    afx_fx_release();
    bank = (const struct multi_unit_bank *)(head + 1);
    for (i = 0; i < head->num; i++, bank++) {
        if (bank->data_size > 0 && bank->type == SDE_DATA_TYPE_MIDI_PRG_BANK &&
            started) {
            bank_drop(bank->bank);
        }
    }
    bank = (const struct multi_unit_bank *)(head + 1);
    for (i = 0; i < head->num; i++, bank++) {
        if (bank->data_size > 0) {
            SDE_ERR error = bank_upload(bank->type, bank->bank,
                                        (const char *)head + bank->data_ofs,
                                        bank->data_size);

            if (result == SDE_ERR_NOTHING) {
                result = error;
            }
        }
    }
    return result;
}

/* a download the game asks for: the block's data as the bank of type and
 * number, or as a multi unit, where type says so */
struct download {
    const struct memory_block *block;
    SDE_DATA_TYPE type;
    Sint32 number;
};

static SDE_ERR download_run(const struct download *download)
{
    const struct memory_block *block = download->block;

    if (block == NULL) {
        return SDE_ERR_HANDLE_NULL;
    }
    if (download->type == SDE_DATA_TYPE_MULTI_UNIT) {
        return multi_unit_upload(block->data);
    }
    return bank_upload(download->type, download->number, block->data,
                       block->size);
}

/* call(download) with the stack's top at top, and back on the caller's
 * stack with its result. R8, which the call keeps, holds the caller's
 * stack pointer meanwhile. an interrupt in between takes the stack R15
 * names, as anywhere */
SDE_ERR afx_stack_call(void *top,
                       SDE_ERR (*call)(const struct download *download),
                       const struct download *download);
/* clang-format off */
__asm__("\t.pushsection\t.text.afx_stack_call,\"ax\",@progbits\n"
        "\t.align\t1\n"
        "\t.global\t_afx_stack_call\n"
        "_afx_stack_call:\n"
        "\tmov.l\tr8, @-r15\n"
        "\tsts.l\tpr, @-r15\n"
        "\tmov\tr15, r8\n"
        "\tmov\tr4, r15\n"
        "\tjsr\t@r5\n"
        "\tmov\tr6, r4\n"
        "\tmov\tr8, r15\n"
        "\tlds.l\t@r15+, pr\n"
        "\trts\n"
        "\tmov.l\t@r15+, r8\n"
        "\t.popsection\n");
/* clang-format on */

/* the download on the downloads' stack, as DOWNLOAD_STACK says, or where
 * the game called from when there is none */
static SDE_ERR download(SDMEMBLK handle, SDE_DATA_TYPE type, Sint32 number)
{
    struct download download = {(const struct memory_block *)handle, type,
                                number};
    SDE_ERR result;

    if (download_stack == NULL || download_stack_held) {
        return download_run(&download);
    }
    download_stack_held = TRUE;
    result = afx_stack_call(download_stack + DOWNLOAD_STACK, download_run,
                            &download);
    download_stack_held = FALSE;
    return result;
}

SDE_ERR afx_sdMultiUnitDownload(SDMEMBLK handle)
{
    return download(handle, SDE_DATA_TYPE_MULTI_UNIT, 0);
}

SDE_ERR afx_sdBankDownload(SDMEMBLK handle, const SDE_DATA_TYPE bank_type,
                           const Sint8 bank_num)
{
    return download(handle, bank_type, bank_num);
}

/* AICAflow places what it uploads itself */
SDE_ERR afx_sdSndMemAllocateBank(const SDE_DATA_TYPE data_type, int bank_num,
                                 Sint32 allocate_ptr, Sint32 allocate_size)
{
    (void)data_type;
    (void)bank_num;
    (void)allocate_ptr;
    (void)allocate_size;
    return SDE_ERR_NOTHING;
}

/* in mono the effects play centred */
SDE_ERR afx_sdSndSetSpace(const SDE_SPACE space)
{
    afx_sfx_mono(space == SDE_SPACE_MONO);
    return SDE_ERR_NOTHING;
}

/* the banks hold one program and one output, the game's 0 and 0 */
SDE_ERR afx_sdSndSetFxPrg(const Sint8 new_fx_prg_num,
                          const Sint8 new_fx_out_num)
{
    if (new_fx_prg_num != 0 || new_fx_out_num != 0) {
        return SDE_ERR_PRM_OVER_RANGE;
    }
    afx_fx_set();
    return SDE_ERR_NOTHING;
}

/* the game gives every output the pan 0, which leaves it the bank's */
SDE_ERR afx_sdSndSetFxOutPrm(const Sint8 out_num, const Sint8 out_pan,
                             const Sint8 out_lev)
{
    (void)out_pan;
    afx_fx_level(out_num, out_lev);
    return SDE_ERR_NOTHING;
}

SDE_ERR afx_sdQsndSetPos(const Sint8 *pos)
{
    afx_fx_place((const int8_t *)pos);
    return SDE_ERR_NOTHING;
}

/* whether handle is an open port's */
static Bool port_open(SDMIDI handle)
{
    ptrdiff_t index = handle - handles;

    return handle != NULL && index >= 0 && index < SDD_MIDI_PORT_MAX &&
           ports_open[index];
}

SDE_ERR afx_sdMidiOpenPort(SDMIDI *handle)
{
    Sint32 i;

    for (i = 0; i < SDD_MIDI_PORT_MAX; i++) {
        if (!ports_open[i]) {
            ports_open[i] = TRUE;
            *handle = &handles[i];
            return SDE_ERR_NOTHING;
        }
    }
    *handle = NULL;
    return SDE_ERR_HANDLE_NO_ENOUGH;
}

/* the sequence plays on the port, as the frames come (sfx.h) */
SDE_ERR afx_sdMidiPlay(SDMIDI handle, const Sint8 bank_num,
                       const Sint8 data_num, const Sint8 priority)
{
    if (!port_open(handle)) {
        return SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
    afx_sfx_sequence_start(handle - handles, bank_num, data_num,
                           priority < 0 ? 0 : (Uint8)priority);
    return SDE_ERR_NOTHING;
}

/* the port's notes are released */
SDE_ERR afx_sdMidiStop(SDMIDI handle)
{
    if (!port_open(handle)) {
        return SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
    afx_sfx_port_stop(handle - handles);
    return SDE_ERR_NOTHING;
}

/* pack the message as shinobi.h says: the second data byte, the first, the
 * port and channel, and the kind */
SDE_ERR afx_sdMidiSetMes(SDMIDI handle, SDS_MIDI_MES *midi_mes_ptr,
                         const Uint8 midi_mes, ...)
{
    ptrdiff_t index = handle - handles;
    Uint8 kind = midi_mes & MES_KIND;
    int first = 0;
    int second = 0;
    va_list data;

    memset(midi_mes_ptr, 0, sizeof(*midi_mes_ptr));
    if (midi_mes >= MES_SYSTEM) {
        return SDE_ERR_NOTHING;
    }
    va_start(data, midi_mes);
    first = va_arg(data, int);
    if (kind != SDD_MIDI_PRG_CHG && kind != SDD_MIDI_MONO_PRES) {
        second = va_arg(data, int);
    }
    va_end(data);
    if (midi_mes < SDD_MIDI_NOTE_OFF || first > 0x7f || second > 0x7f) {
        return SDE_ERR_PRM_OVER_RANGE;
    }
    midi_mes_ptr->m_Member[0] = (Uint8)second;
    midi_mes_ptr->m_Member[1] = (Uint8)first;
    midi_mes_ptr->m_Member[2] = (Uint8)((index << 4) | (midi_mes & 0x0f));
    midi_mes_ptr->m_Member[3] = (Uint8)((midi_mes >> 4) & 7);
    return SDE_ERR_NOTHING;
}

/* the message as afx_sdMidiSetMes packed it, to the port it names. a
 * note-off packs a kind of 0. so does a system message, which packs nothing
 * else, and reads as a note-off of key 0 on port 0's first channel */
SDE_ERR afx_sdMidiSendMes(SDMIDI handle, const SDS_MIDI_MES *midi_mes_ptr,
                          const Sint8 priority)
{
    const Uint8 *member = midi_mes_ptr->m_Member;

    if (!port_open(handle)) {
        return SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
    afx_sfx_midi(
        member[2] >> 4,
        (Uint8)(SDD_MIDI_NOTE_OFF | member[3] << 4 | (member[2] & 0x0f)),
        member[1], member[0], priority < 0 ? 0 : (Uint8)priority);
    return SDE_ERR_NOTHING;
}

/* the port's volume at once: the game gives no time to fade over */
SDE_ERR afx_sdMidiSetVol(SDMIDI handle, const Sint8 vol, const Sint32 fade_time)
{
    (void)fade_time;
    if (!port_open(handle)) {
        return SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
    afx_sfx_port_volume(handle - handles, vol);
    return SDE_ERR_NOTHING;
}
