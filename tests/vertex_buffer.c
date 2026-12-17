#include <assert.h>
#include <setjmp.h>
#include "ninja/njkamui.h"
#include <sg_chain.h>

KMSYSTEMCONFIGSTRUCT _nj_SystemConfigStruct_;
Uint32 _nj_vertex_buffer_op_, _nj_vertex_buffer_om_, _nj_vertex_buffer_tp_;
Uint32 _nj_vertex_buffer_tm_, _nj_vertex_buffer_pt_, _nj_vertex_buffer_size_;
Uint32 *_nj_usr_vertex_buffer_ptr_, _nj_usr_vertex_buffer_size_;
Uint32 _nj_tex_max_free_size;

volatile Int _nj_render_flag_;

void syChainDeleteHandler(SYCHAIN chain)
{
    assert(0);
}

static jmp_buf stopped;
static int frees;
static Uint32 requested;

void *syMalloc(Uint32 size)
{
    requested = size;
    return NULL;
}

void syFree(void *buffer)
{
    assert(buffer == (void *)0x8c100000);
    frees++;
}

void port_stop(const char *what, const char *name, Uint32 number)
{
    assert(number == requested);
    longjmp(stopped, 1);
}

void kmiFatalErrorEntry(KMDWORD code)
{
    /* The registered callback returns. */
}

SYCHAIN syChainAddHandler(SY_CHAIN_EVENT event, void (*handler)(void *),
                          Uint32 priority, void *arg)
{
    assert(0);
}

KMSTATUS kmSetSystemConfiguration(PKMSYSTEMCONFIGSTRUCT config)
{
    assert(0);
}

Uint32 njCalcTexture(Uint32 flag)
{
    assert(0);
}

void njInitPrint(Uint32 *texture, Uint32 size, Uint32 attr)
{
    assert(0);
}

static void setup(int restore)
{
    requested = frees = 0;
    if (restore) {
        _nj_SystemConfigStruct_.pVertexBuffer = (Uint32 *)0xac100000;
        _nj_SystemConfigStruct_.nVertexBufferSize = 20000;
    }
    if (!setjmp(stopped)) {
        njInitVertexBuffer(-1, 0, 0x20000, 0, 0x8000);
        njInitPrint(NULL, 0, 0);
    }
    assert(requested == 656112 && frees == restore);
    assert(!_nj_SystemConfigStruct_.pVertexBuffer);
    assert(!_nj_SystemConfigStruct_.nVertexBufferSize);
}

int main(void)
{
    setup(0);
    setup(1);
    return 0;
}
