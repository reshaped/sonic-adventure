#include <assert.h>
#include <stdlib.h>
#define __asm__(...)
#include "engine/dc/aicaflow/aicaflow_sound.c"
#undef __asm__

static int no_stack, refused, inits, allocated, released, attachment;
struct afx_mw_counts afx_mw_counts;
void *syMalloc(Uint32 size)
{
    if (no_stack) {
        return NULL;
    }
    allocated++;
    return malloc(size);
}
void syFree(void *ptr)
{
    free(ptr);
    allocated--;
}
uint32_t afx_sfx_work_size(void)
{
    return 4096;
}
void afx_sfx_init(void *work)
{
}
int afx_fx_places_attach(const void *data)
{
    return 0;
}
int afx_init(const void *data, uint32_t bytes)
{
    inits++;
    return refused;
}
void afx_shinobi_poll(void)
{
}
uint64_t afx_host_timer_ms_gettime64(void)
{
    return 0;
}
int afx_asset_free(afx_asset_t asset)
{
    assert(asset == 42);
    released++;
    return 0;
}
int afx_asset_release(afx_asset_t asset)
{
    assert(0);
    return 0;
}
void afx_sfx_programs_detach(int number)
{
}
int afx_sample_bank_upload(const void *data, uint32_t size, afx_asset_t *asset)
{
    *asset = 42;
    return 0;
}
int afx_sfx_programs_attach(int number, const void *data, uint32_t size,
                            afx_asset_t asset)
{
    return attachment;
}
void afx_sfx_mono(int on)
{
    assert(started);
}
void afx_fx_level(int output, int level)
{
    assert(started);
}
int afx_fx_program_attach(const void *data, uint32_t size)
{
    return 0;
}
int afx_fx_output_attach(const void *data, uint32_t size)
{
    return 0;
}
int afx_sfx_sequences_attach(int number, const void *data, uint32_t size)
{
    return 0;
}
int main(void)
{
    uint8_t data[AFX_FIRMWARE_INFO_OFFSET + sizeof(afx_firmware_info_t)] = {0};
    struct memory_block block = {TRUE, data, sizeof(data)};
    SDMEMBLK handle = (SDMEMBLK)&block;
    SDMIDI port;
    no_stack = 1;
    assert(afx_sdDrvInit(handle) == SDE_ERR_NO_INIT && !inits && !allocated);
    assert(!aicaflow_sound_ready());
    assert(afx_sdMidiOpenPort(&port) == SDE_ERR_NO_INIT && !port);
    assert(afx_sdSndSetSpace(SDE_SPACE_MONO) == SDE_ERR_NO_INIT);
    assert(afx_sdSndSetFxPrg(0, 0) == SDE_ERR_NO_INIT);
    assert(afx_sdSndSetFxOutPrm(0, 0, 0) == SDE_ERR_NO_INIT);
    no_stack = 0;
    refused = 1;
    assert(afx_sdDrvInit(handle) == SDE_ERR_NO_INIT && inits == 1 &&
           !allocated);
    refused = 0;
    assert(!afx_sdDrvInit(handle) && !afx_sdDrvInit(handle));
    assert(aicaflow_sound_ready() && inits == 2 && allocated == 1);
    assert(!afx_sdMidiOpenPort(&port) && port);
    assert(!afx_sdSndSetSpace(SDE_SPACE_MONO));
    attachment = -1;
    assert(bank_upload(SDE_DATA_TYPE_MIDI_PRG_BANK, 0, data, sizeof(data)));
    assert(released == 1 && banks[0] == AFX_ASSET_INVALID);
    attachment = 0;
    assert(!bank_upload(SDE_DATA_TYPE_MIDI_PRG_BANK, 0, data, sizeof(data)));
    assert(released == 1 && banks[0] == 42);
    assert(afx_mw_counts.uploads == 2 && afx_mw_counts.attached == 1 &&
           afx_mw_counts.attachment_failures == 1 &&
           afx_mw_counts.retries == 1);
    syFree(download_stack);
}
