/* AICAflow's platform calls on Shinobi. AICAflow's SH4 library calls the
 * functions its driver/host/shim headers name afx_host_*; its PC build
 * defines them over a software sound chip, and this file over the SDK.
 *
 * Shinobi has no threads. the sound processor's interrupt only masks itself
 * and leaves a note, and the library's handler runs later from
 * afx_host_poll() in the main program */
#include <engine/dc/aicaflow/aicaflow_shinobi.h>

#include <dc/asic.h>
#include <kos/mutex.h>
#include <platform_shim.h>

#include <machine.h>
#include <sg_chain.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdlib.h>
#include <string.h>
#include "engine/dc/owner.h"
/* by its path, as the AICAflow sources find it under this directory */
#include "include/malloc.h"

#define SOUND_REG(offset) (0xa0700000U + (offset))
#define SOUND_RAM 0xa0800000U
#define ARM_RESET_REG SOUND_REG(0x2c00)
#define MASTER_REG SOUND_REG(0x2800)
#define CHANNELS 64
#define CHANNEL_BYTES 0x80
/* syG2Write masks every interrupt while it runs, so a long copy goes in
 * pieces of this many bytes */
#define PIECE_BYTES 256

/* the sound chip's source among the external interrupts: its chain event,
 * and its bit in the level 4 mask */
#define SOUND_EVENT (SYD_CHAIN_EVENT_IML4_EXT + 0x20)
#define INT_LEVEL4_EXTERNAL (*(volatile Uint32 *)0xa05f6924)
#define SOUND_SOURCE_BIT 2U

static SYG2DMA sound_dma;
/* a transfer is under way until its end has been handled, which is later
 * than the end the channel's registers show */
static volatile int dma_in_flight;
static afx_host_dma_callback_t dma_callback;
static void *dma_data;

static SYCHAIN irq_chain;
static afx_host_asic_handler_t irq_handler;
static void *irq_data;
static void (*irq_ack)(uint16_t);
static void (*irq_unmask)(uint16_t);
static volatile int irq_pending;
static int polling;

static Uint32 timer_last;
static Uint32 timer_k = 3125U; /* owner_counts_per_4ms at the last read */
static uint64_t timer_blocks; /* whole 4 ms blocks of timer_k */
static Uint32 timer_rest; /* the counts after them, below a block */
static uint64_t timer_floor_ms; /* monotonic floor when a block grows */

int afx_shinobi_init(void)
{
    return syG2DmaOpen(&sound_dma, SYE_G2_DMA_TYPE_AICA) == SYE_G2_ERR_NOTHING
               ? 0
               : -1;
}

void afx_shinobi_poll(void)
{
    afx_host_poll();
}

uint32_t afx_host_g2_read_32(uintptr_t address)
{
    Uint32 value = 0;

    syG2Read((void *)address, &value, SYE_G2_DATA_WIDTH_32BIT, 1,
             SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD);
    return value;
}

void afx_host_g2_write_32(uintptr_t address, uint32_t value)
{
    Uint32 word = value;

    syG2Write(&word, (void *)address, SYE_G2_DATA_WIDTH_32BIT, 1,
              SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD);
}

/* each G2 DMA channel's suspend register, through P2, as Shinobi's
 * struct g2_dma_registers lays them out from 0xa05f7800 (sg_syg2.h): a
 * channel stops while its bit 0 is set */
#define G2_DMA_SUSPEND(channel)                                                \
    (*(volatile Uint32 *)(0xa05f781cU + 0x20U * (Uint32)(channel)))
#define G2_DMA_SUSPENDED 1U
/* the system bus's FIFO status, through P2, and the bits syG2FifoIsEmpty
 * and syG2AicaFifoIsEmpty test: each is set while its FIFO holds a write */
#define FIFO_STATUS (*(volatile Uint32 *)0xa05f688c)
#define FIFO_G2 0x20U
#define FIFO_AICA 0x01U

/* the bus's lock for a run of AICAflow's raw accesses, such as a command's
 * words and its queue head (platform_shim.h): every interrupt masked, every
 * DMA channel suspended and the bus's FIFO empty, as syG2Write and syG2Read
 * make them for each word. it suspends the channels without reading them
 * first and the unlock resumes all four, as syG2Write and syG2Read do: they
 * are all that suspends a channel while the game runs, always with every
 * interrupt masked, and AICAflow never takes the lock inside itself. its
 * state is the interrupt mask */
afx_host_g2_state_t afx_host_g2_lock(void)
{
    afx_host_g2_state_t state = (afx_host_g2_state_t)get_imask();
    int channel;

    set_imask(IMASK_ALL);
    for (channel = 0; channel < G2_DMA_CHANNELS; channel++) {
        G2_DMA_SUSPEND(channel) = G2_DMA_SUSPENDED;
    }
    while (FIFO_STATUS & FIFO_G2) {
    }
    return state;
}

void afx_host_g2_unlock(afx_host_g2_state_t state)
{
    int channel;

    for (channel = 0; channel < G2_DMA_CHANNELS; channel++) {
        G2_DMA_SUSPEND(channel) = 0;
    }
    set_imask((Sint32)state);
}

uint32_t afx_host_g2_read_32_raw(uintptr_t address)
{
    return *(volatile uint32_t *)address;
}

void afx_host_g2_write_32_raw(uintptr_t address, uint32_t value)
{
    *(volatile uint32_t *)address = value;
}

/* as syG2Write waits before every eighth word to sound memory */
void afx_host_g2_fifo_wait(void)
{
    while (FIFO_STATUS & (FIFO_G2 | FIFO_AICA)) {
    }
}

/* address is an offset in sound memory. source is on 4, and size a multiple
 * of 4, as AICAflow gives them */
void afx_host_spu_memload(uintptr_t address, const void *source, size_t size)
{
    const char *from = source;
    size_t piece;

    for (; size != 0; size -= piece) {
        piece = size < PIECE_BYTES ? size : PIECE_BYTES;
        syG2Write((void *)from, (void *)(SOUND_RAM + address),
                  SYE_G2_DATA_WIDTH_32BIT, (Sint32)(piece / 4),
                  SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD);
        from += piece;
        address += piece;
    }
}

void afx_host_spu_memset(uintptr_t address, uint32_t value, size_t size)
{
    Uint32 words[PIECE_BYTES / 4];
    size_t piece;
    size_t i;

    for (i = 0; i < PIECE_BYTES / 4; i++) {
        words[i] = value;
    }
    for (; size != 0; size -= piece) {
        piece = size < PIECE_BYTES ? size : PIECE_BYTES;
        afx_host_spu_memload(address, words, piece);
        address += piece;
    }
}

static void dma_ended(void *arg)
{
    afx_host_dma_callback_t callback = dma_callback;
    void *data = dma_data;

    (void)arg;
    /* before the callback, which may start the next transfer */
    dma_in_flight = 0;
    if (callback != NULL) {
        callback(data);
    }
}

/* a transfer of whole 32-byte blocks to sound memory, which doesn't block.
 * it returns -1 where it can't start */
int afx_host_spu_dma_transfer(const void *source, uintptr_t address,
                              size_t size, int block,
                              afx_host_dma_callback_t callback, void *data)
{
    Sint32 mask;
    int result = -1;

    if (block || size == 0 || (size & 31) != 0) {
        return -1;
    }
    mask = get_imask();
    set_imask(IMASK_ALL);
    if (!dma_in_flight) {
        dma_callback = callback;
        dma_data = data;
        dma_in_flight = 1;
        syG2DmaSetPrm(sound_dma, (void *)(SOUND_RAM + address), (void *)source,
                      (Sint32)size, SYE_G2_DMA_DIR_ROOT_TO_G2, TRUE, TRUE,
                      dma_ended, NULL);
        if (syG2DmaTrigger(sound_dma, SYE_G2_DMA_TRIGGER_CPU) ==
            SYE_G2_ERR_NOTHING) {
            result = 0;
        } else {
            dma_in_flight = 0;
        }
    }
    set_imask(mask);
    return result;
}

/* silence every channel and set the master volume to its highest */
static void stop_channels(void)
{
    uint32_t master = afx_host_g2_read_32(MASTER_REG) & ~0xfU;
    uintptr_t channel;
    uintptr_t level;
    int i;

    afx_host_g2_write_32(MASTER_REG, master);
    for (i = 0; i < CHANNELS; i++) {
        channel = SOUND_REG(i * CHANNEL_BYTES);
        /* key off */
        afx_host_g2_write_32(channel, 0x8000);
        /* the fastest envelope rates */
        afx_host_g2_write_32(channel + 0x10, 0x1f);
        afx_host_g2_write_32(channel + 0x14, 0x1f);
        /* the filter open */
        for (level = 0x2c; level <= 0x3c; level += 4) {
            afx_host_g2_write_32(channel + level, 0x1ff8);
        }
    }
    afx_host_g2_write_32(MASTER_REG, master | 0xf);
}

/* hold the sound processor in reset, or let it run */
static void arm_reset(int hold)
{
    Sint32 mask = get_imask();
    uint32_t control;

    set_imask(IMASK_ALL);
    control = afx_host_g2_read_32(ARM_RESET_REG);
    control = hold ? control | 1 : control & ~1U;
    afx_host_g2_write_32(ARM_RESET_REG, control);
    set_imask(mask);
}

void afx_host_spu_disable(void)
{
    arm_reset(1);
    stop_channels();
}

void afx_host_spu_enable(void)
{
    stop_channels();
    arm_reset(0);
}

static void source_set(int on)
{
    Sint32 mask = get_imask();

    set_imask(IMASK_ALL);
    if (on) {
        INT_LEVEL4_EXTERNAL |= SOUND_SOURCE_BIT;
    } else {
        INT_LEVEL4_EXTERNAL &= ~SOUND_SOURCE_BIT;
    }
    set_imask(mask);
}

/* the sound chip holds its interrupt until the handler clears it, so the
 * source is masked until then: AICAflow gives the calls that mask and
 * unmask it */
static void sound_isr(void *arg)
{
    (void)arg;
    irq_ack(ASIC_EVT_SPU_IRQ);
    irq_pending = 1;
}

int afx_host_asic_request_threaded_handler(uint16_t code,
                                           afx_host_asic_handler_t handler,
                                           void *data,
                                           void (*ack_and_mask)(uint16_t),
                                           void (*unmask)(uint16_t))
{
    if (code != ASIC_EVT_SPU_IRQ || handler == NULL || ack_and_mask == NULL ||
        unmask == NULL || irq_chain != 0) {
        return -1;
    }
    irq_handler = handler;
    irq_data = data;
    irq_ack = ack_and_mask;
    irq_unmask = unmask;
    irq_pending = 0;
    irq_chain = syChainAddHandler(SOUND_EVENT, sound_isr, 0, NULL);
    return irq_chain != 0 ? 0 : -1;
}

void afx_host_asic_remove_handler(uint16_t code)
{
    (void)code;
    if (irq_chain != 0) {
        syChainDeleteHandler(irq_chain);
        irq_chain = 0;
    }
    irq_handler = NULL;
    irq_pending = 0;
}

void afx_host_asic_enable(uint16_t code, uint8_t level)
{
    (void)code;
    (void)level;
    source_set(1);
}

void afx_host_asic_disable(uint16_t code, uint8_t level)
{
    (void)code;
    (void)level;
    source_set(0);
}

/* the library's handler takes its lock, and taking the lock comes here:
 * polling keeps that from running the handler within itself. in an
 * interrupt handler, where the mask is up, it does nothing */
void afx_host_poll(void)
{
    if (polling || !irq_pending || irq_handler == NULL || get_imask() != 0) {
        return;
    }
    polling = 1;
    irq_pending = 0;
    irq_handler(ASIC_EVT_SPU_IRQ, irq_data);
    /* the handler may have removed itself, by a callback's afx_shutdown() */
    if (irq_handler != NULL) {
        irq_unmask(ASIC_EVT_SPU_IRQ);
    }
    polling = 0;
}

/* there is no other thread to give way to, so a wait only handles what has
 * arrived */
void afx_host_thd_pass(void)
{
    afx_host_poll();
}

/* the milliseconds since syTmrInit(). owner_counts_per_4ms gives the
 * timer's counts in 4 ms, 3125 at the stock clock (1.28 microseconds a
 * count, where the 32 bits of them wrap in 91 minutes) and calibrated to
 * the vertical blank once the display runs. a gap between two calls that
 * wraps the 32 bits loses time: AICAflow measures waits of a second or
 * less, and its streams the time since they last read the sound processor's
 * clock, which they do once in 64 ms; a stream's transfer interrupt may
 * call it too, and it masks every interrupt while it reads the count. the
 * time is kept as whole 4 ms blocks and a rest, folded if the calibrated
 * block shrinks, and no 64-bit number is divided: the SH-4 does that in
 * libgcc's __udivdi3, half a kilobyte of the main image */
uint64_t afx_host_timer_ms_gettime64(void)
{
    Sint32 mask = get_imask();
    uint64_t ms;
    Uint32 now, diff, k;

    set_imask(IMASK_ALL);
    now = syTmrGetCount();
    diff = syTmrDiffCount(timer_last, now);
    k = owner_counts_per_4ms;
    if (k != timer_k) {
        timer_rest = (timer_rest * k) / timer_k;
        timer_k = k;
    }
    timer_last = now;
    timer_blocks += diff / k;
    timer_rest += diff % k;
    while (timer_rest >= k) {
        timer_rest -= k;
        timer_blocks++;
    }
    ms = timer_blocks * 4 + timer_rest * 4 / k;
    if (ms < timer_floor_ms) {
        ms = timer_floor_ms;
    } else {
        timer_floor_ms = ms;
    }
    set_imask(mask);
    return ms;
}

void afx_host_thd_sleep(uint32_t milliseconds)
{
    uint64_t start = afx_host_timer_ms_gettime64();

    /* one millisecond more, since the count may be about to change */
    do {
        afx_host_poll();
    } while (afx_host_timer_ms_gettime64() - start <= milliseconds);
}

/* AICAflow's realloc, by dc.mk's define: its tables start null and grow by
 * realloc. the SDK's own is not called. its block must not be null, and when
 * the block it takes lies above the old one, the data lands one 32-byte unit
 * up, under a first unit it never writes (sdk/shinobi/syMalloc.c, @bug
 * memory). so this takes a block, copies what the old one holds, and frees
 * the old one, which stays whole when no block is left.
 *
 * a block's size is in its header, the unit before it: the block's units,
 * the header among them, in the second word */
#define HEAP_UNIT 32

void *afx_shinobi_realloc(void *block, size_t size)
{
    void *grown = malloc(size);

    if (grown != NULL && block != NULL) {
        size_t held = (size_t)(((const Uint32 *)block)[1 - HEAP_UNIT / 4] - 1) *
                      HEAP_UNIT;

        memcpy(grown, block, held < size ? held : size);
        free(block);
    }
    return grown;
}

/* the SDK's C library has no memalign.
 *
 * Shinobi's heap gives blocks on 32 bytes, which is all AICAflow asks. a
 * program that gives the heap's calls functions of its own may not, and then
 * this fails */
void *memalign(size_t alignment, size_t size)
{
    void *block = malloc(size);

    if (block != NULL && ((uintptr_t)block & (alignment - 1)) != 0) {
        free(block);
        block = NULL;
    }
    return block;
}
