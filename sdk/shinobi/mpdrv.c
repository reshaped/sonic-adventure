#if REGION <= REGION_JAPAN
/* Maple bus driver: the command list in the frame being built, and each
 * port's and device's state from the responses */
#include <kaede.h>
#include <machine.h>
#include <mpdrv.h>
#else
/* Maple bus driver: a frame's commands, and each port's and device's state
 * from the responses */
#include <kaede.h>
#include <machine.h>
#include <maple_driver.h>
#endif
#include <sg_xpt.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <string.h>
#endif
#endif

#if REGION <= REGION_JAPAN
/* the tags that start the parts of _mp_Context, 'PORT' to 'END ', as
 * little-endian words */
#else
/* the tags that start the parts of struct mp_context, 'PORT' to 'END ', as
 * little-endian words */
#endif
#define TAG_PORT 0x54524f50
#define TAG_DEV 0x20564544
#define TAG_INFO 0x4f464e49
#define TAG_ENBL 0x4c424e45
#define TAG_STAT 0x54415453
#define TAG_RADR 0x52444152
#define TAG_TOUT 0x54554f54
#define TAG_DRQC 0x43515244
#define TAG_FUNC 0x434e5546
#define TAG_END 0x20444e45

#if REGION <= REGION_JAPAN
/* a header word. the port is in bits 16 and 17, and the pattern in bits 8 to
 * 10. bit 31 marks the frame's last header word. a command's header has pattern
 * 0, and bits 0 to 7 count its data words. its response address and its command
 * word follow it. a header with pattern 2, 3, 4 or 7 stands alone, with no word
 * after it */
#define PATTERN_GUN_ON (2 << 8)
#define PATTERN_RESET (3 << 8)
#define PATTERN_GUN_OFF (4 << 8)
#define PATTERN_NOP (7 << 8)
#define LAST_COMMAND 0x80000000
/* a command's words ahead of its data: the header, the response address and
 * the command word */
/* @hack type: unsigned long, with which SHC masks both ports in mpdrv_setcmd
 * with a 3 it loads into R5 (MOV #3,R5 at 0x8c124d0a; AND R5,R4 at
 * 0x8c124d28 and 0x8c124d4a); as an int 3, it masks the first with AND #3 in
 * R0 and the second with a 3 of its own in R4, and 56 of mpdrv_setcmd's 291
 * words differ */
#define COMMAND_HEAD 3UL
#else
/* a command's words ahead of its data: the header, the response address and
 * the command word */
#define COMMAND_HEAD 3
/* the bytes in a word */
#define WORD_SIZE 4
#endif

#if REGION <= REGION_JAPAN
/* the size of each device's response area in recvbuf, and of each frame
 * buffer in sendbuf */
#define RESPONSE_SIZE 0x400
#else
/* the bytes mpdrv_init_globals gives each frame buffer in sendbuf */
#endif
#define FRAME_SIZE 0x3000
/* the bits of the first n ports, from port A, as port_bits holds them */
#define FIRST_PORTS(n) ((1 << (n)) - 1)

/* the system bus's revision, in its low byte */
#if REGION <= REGION_JAPAN
/* @hack type: Sint32, whose low byte SHC compares with CMP/GT (0x8c124adc in
 * 1ST_READ.BIN); as Uint32, it compares with CMP/HI, and 1 of 265 words differ
 * in each image */
#define BUS_REVISION (*(volatile Sint32 *)0xa05f689c)
#define MAPLE_REGISTERS ((volatile Sint32 *)0xa05f6c00)
#else
/* @hack type: the register read as a Sint32, where a Uint32 would do */
#define BUS_REVISION (*(volatile Sint32 *)0xa05f689c)
/* the last system bus revision on which the driver enables only ports A to
 * C */
#define LAST_THREE_PORT_REVISION 1
#define MAPLE_REGISTERS ((volatile Sint32 *)0xa05f6c00)
/* what mpdrv_init_globals writes to _mp->enable for a root device and for
 * an expansion device */
#define ENABLE_ROOT 'R'
#define ENABLE_EXPANSION 'E'
/* the settings mpdrv_init_globals starts the driver with */
#define START_NOPCOUNT 5
#define START_DREQCOUNT 10
#define START_ROOTPLAY 5
/* the lowest response code the driver reads as an error */
#define ERROR_RESPONSE 0xe0
/* the two response headers the driver reads as a frame left unanswered */
#define UNANSWERED 0xffffffff
#define UNANSWERED_ZERO 0xffffff00
/* the byte of a response header that holds the source address, with
 * swapmode MPDRV_SWAP_DATA and with MPDRV_SWAP_COMMAND */
#define HEAD_SOURCE 2
#define HEAD_SOURCE_SWAPPED 1
#endif

#if REGION <= REGION_JAPAN
/* a word of the bytes a, b, c and d, a the most significant */
#else
/* a word of the bytes a, b, c and d, from the most significant byte down */
#endif
#define PACK_WORD(a, b, c, d)                                                  \
    ((((a) << 24) & 0xff000000) | (((b) << 16) & 0xff0000) |                   \
     (((c) << 8) & 0xff00) | ((d) & 0xff))
/* x with its four bytes in reverse order */
#define SWAP_WORD(x)                                                           \
    ((((x) << 24) & 0xff000000) | (((x) << 8) & 0xff0000) |                    \
     (((x) >> 8) & 0xff00) | (((x) >> 24) & 0xff))
#if REGION <= REGION_JAPAN
/* the 4-byte words in record, as fill_words counts them */
#define WORDS(record) (sizeof(record) / 4)
#else
/* the words in record, as fill_words counts them */
#define WORDS(record) (sizeof(record) / WORD_SIZE)
#endif

#if REGION <= REGION_JAPAN
static Sint32 decide_presence(struct maple_device *dev, Uint32 *response);
static Sint32 clear_response(struct maple_device *dev, Uint32 *response);
static Sint32 read_response(struct maple_device *dev, Uint32 *response);
static Sint32 update_gun_root(Sint32 port, KDS_DEVICEINFO *info,
                              struct maple_device *dev, Uint32 *response);
static Sint32 update_root(Sint32 port, KDS_DEVICEINFO *info,
                          struct maple_device *dev, Uint32 *response);
static Sint32 update_gun_expansion(Uint8 socket_bit, KDS_PORT *state,
                                   KDS_DEVICEINFO *info,
                                   struct maple_device *dev, Uint32 *response);
static Sint32 update_expansion(Uint8 socket_bit, KDS_PORT *state,
                               KDS_DEVICEINFO *info, struct maple_device *dev,
                               Uint32 *response);
static Sint32 read_info(KDS_DEVICEINFO *info, struct maple_device *dev,
                        Uint32 *response);
static Sint32 clear_info(KDS_DEVICEINFO *info);
static Sint32 fill_words(void *record, Sint32 value, Sint32 count);
static void set_registers(void);
#else
/* a Maple address holds its port number in ADDRESS_PORT, from bit
 * ADDRESS_PORT_SHIFT. an expansion device's address sets its socket's bit of
 * ADDRESS_SOCKETS, and a root device's sets bit 5. a command's origin, the
 * host's address, is its port's bits alone */
#define ADDRESS_PORT 0xc0
#define ADDRESS_PORT_SHIFT 6
#define ADDRESS_SOCKETS 0x1f
/* the two bits of a port number, in an address and in a header */
#define PORT_MASK 3
/* an address's low 28 bits, which hold its physical address in main memory */
#define DMA_ADDRESS_MASK 0x0fffffff

/* a description's connector byte, after its area code, holds the device's
 * connector directions. a root device's holds connector_dir[0] in its low
 * two bits, and connector_dir[1] in the two above. an expansion device's
 * marks its connector_dir[0] with one of its low four bits */
#define ROOT_DIRECTION_MASK 3
#define ROOT_DIRECTION_SHIFT 2
#define EXPANSION_DIRECTION_MASK 0x0f
/* the bytes of the product name and of the license in a device's
 * description. product_name keeps its last NUL at NAME_LAST */
#define NAME_BYTES 30
#define LICENSE_BYTES 60
#define NAME_LAST 31
/* the characters of maple_clear_info's "(none)" */
#define NONE_LENGTH 6

/* the member exports these functions, though no header of the SDK declares
 * them */
/* NOLINTBEGIN(misc-use-internal-linkage) */
Sint32 mpdrv_hreset(Sint32 port);
Sint32 mpdrv_sdckbenable(Sint32 port);
Sint32 mpdrv_sdckbdisable(Sint32 port);
Sint32 mpdrv_set_transagain_ns(Sint32 device);
Sint32 mpdrv_set_hreset_ns(Sint32 port);
Sint32 mpdrv_set_end(void);
void *mpdrv_p2v(void *addr);
/* NOLINTEND(misc-use-internal-linkage) */

static Sint32 maple_update_root(Sint32 port, KDS_DEVICEINFO *info,
                                struct maple_device *dev, Uint32 *response);
static Sint32 maple_update_expansion(Uint8 socket_bit, KDS_PORT *state,
                                     KDS_DEVICEINFO *info,
                                     struct maple_device *dev,
                                     Uint32 *response);
static Sint32 maple_read_info(KDS_DEVICEINFO *info, struct maple_device *dev,
                              Uint32 *response);
static Sint32 maple_clear_info(KDS_DEVICEINFO *info);
static Sint32 fill_words(void *record, Sint32 value, Sint32 count);
static void maple_point_at_registers(void);
#endif

#if REGION <= REGION_JAPAN
/* an expansion device's connector_dir, by the low four bits of the direction
 * byte in its information. 1 << n gives n, for n from 1 to 3, and any other
 * value gives 0. it isn't const: the image holds it in section D, not with
 * the constants in C */
static char expansion_direction[16] = {0, 0, 1, 0, 2, 0, 0, 0,
                                       3, 0, 0, 0, 0, 0, 0, 0};
#else
/* the table maps an expansion device's EXPANSION_DIRECTION_MASK bits to its
 * connector_dir[0]. a single bit set maps to that bit's number, and no bit or
 * several to 0 */
/* @hack type: the table without const, where const would do: nothing writes
 * it */
static Uint8 maple_expansion_direction[EXPANSION_DIRECTION_MASK + 1] = {
    0, 0, 1, 0, 2, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0};
#endif

#if REGION <= REGION_JAPAN
void mpdrv_init_globals(void)
{
    Sint32 i;

    _mp->recv_side = 0;
    _mp->send_side = 0;
    for (i = 0; i < KDD_DEV_MAX; i++) {
        _mp->recv_data[0][i] = (Uint32 *)(_mp->recvbuf + (i * RESPONSE_SIZE));
        _mp->recv_data[1][i] =
            (Uint32 *)(_mp->recvbuf + ((i + KDD_DEV_MAX) * RESPONSE_SIZE));
    }
    _mp->send_frame[0] = (Uint8 *)_mp->sendbuf;
    _mp->send_frame[1] = (Uint8 *)(_mp->sendbuf + FRAME_SIZE);
    _mp->send_end = (Uint8 *)(_mp->sendbuf + (2 * FRAME_SIZE));
    _mp->last_cmd = (Uint32 *)_mp->send_frame[0];
    fill_words(_mp->port, 0, WORDS(_mp->port));
    fill_words(_mp->device, 0, WORDS(_mp->device));
    for (i = 0; i < KDD_DEV_MAX; i++) {
        clear_info(&_mp->info[i]);
    }
    for (i = 0; i < KDD_DEV_MAX; i++) {
        _mp->enable[i] = 0;
    }
    /* @hack spelling: a bare scope, in which SHC copies port_bits' initializer
     * after the loops above (JSR @R3 at 0x8c124ad0 in 1ST_READ.BIN); declared
     * at the function's top, the function runs 4 bytes longer and 235 of 265
     * words differ in each image */
    {
        char port_bits[MPDRV_PORTS] = {1, 2, 4, 8};
        char ports;
        Sint32 port;
        Sint32 socket;

        if ((BUS_REVISION & 0xff) <= 1) {
            ports = FIRST_PORTS(3);
        } else {
            ports = FIRST_PORTS(MPDRV_PORTS);
        }
        for (port = 0; port < MPDRV_PORTS; port++) {
            if (port_bits[port] & ports) {
                _mp->enable[port * PORT_DEVICES] = 'R';
                for (socket = 0; socket < 2; socket++) {
                    _mp->enable[(port * PORT_DEVICES) + 1 + socket] = 'E';
                }
            }
        }
    }
    _mp->timeout = (Sint32)MAPLE_TIMEOUT(START_TIMEOUT);
    _mp->send_size = 0;
    _mp->last_cmd_words = 0;
    _mp->next_seq = 1;
    _mp->debugmode = 0;
    _mp->unk_10e4 = 0;
    _mp->recv_pending = 0;
    _mp->nopcount = 5;
    _mp->speed = 0;
    _mp->dreqcount = 10;
    _mp->rootplay = 5;
    _mp->optimize = 0;
    _mp->nops = 0;
    _mp->gunmode = 0;
    _mp->gun_ports = 0;
    _mp->gun_port = 0;
    _mp->tag_port = TAG_PORT;
    _mp->tag_dev = TAG_DEV;
    _mp->tag_info = TAG_INFO;
    _mp->tag_enbl = TAG_ENBL;
    _mp->tag_stat = TAG_STAT;
    _mp->tag_radr = TAG_RADR;
    _mp->tag_tout = TAG_TOUT;
    _mp->tag_drqc = TAG_DRQC;
    _mp->tag_func = TAG_FUNC;
    _mp->tag_end = TAG_END;
    mpdrv_swapmode(0);
    set_registers();
}
#else
void mpdrv_init_globals(void)
{
    Sint32 i;

    _mp->recv_side = 0;
    _mp->send_side = 0;
    for (i = 0; i < KDD_DEV_MAX; i++) {
        _mp->recv_data[0][i] =
            (Uint32 *)(_mp->recvbuf + (i * MPDRV_RESPONSE_SIZE));
        _mp->recv_data[1][i] = (Uint32 *)(_mp->recvbuf + ((i + KDD_DEV_MAX) *
                                                          MPDRV_RESPONSE_SIZE));
    }
    _mp->send_frame[0] = (Uint8 *)_mp->sendbuf;
    _mp->send_frame[1] = (Uint8 *)(_mp->sendbuf + FRAME_SIZE);
    _mp->last_cmd = (Uint32 *)_mp->send_frame[0];
    fill_words(_mp->port, 0, WORDS(_mp->port));
    fill_words(_mp->device, 0, WORDS(_mp->device));
    for (i = 0; i < KDD_DEV_MAX; i++) {
        maple_clear_info(&_mp->info[i]);
    }
    for (i = 0; i < KDD_DEV_MAX; i++) {
        _mp->enable[i] = 0;
    }
    /* @hack spelling: a bare scope for the port loop's locals, not declared
     * at the function's top */
    {
        /* @hack type: port_bits and ports as char, where Uint8 would do */
        char port_bits[MPDRV_PORTS] = {1, 2, 4, 8};
        char ports;
        Sint32 port;
        Sint32 socket;

        if ((BUS_REVISION & 0xff) <= LAST_THREE_PORT_REVISION) {
            ports = FIRST_PORTS(3);
        } else {
            ports = FIRST_PORTS(MPDRV_PORTS);
        }
        for (port = 0; port < MPDRV_PORTS; port++) {
            if (port_bits[port] & ports) {
                _mp->enable[port * MPDRV_PORT_DEVICES] = ENABLE_ROOT;
                for (socket = 0; socket < MPDRV_PORT_DEVICES - 1; socket++) {
                    _mp->enable[(port * MPDRV_PORT_DEVICES) + 1 + socket] =
                        ENABLE_EXPANSION;
                }
            }
        }
    }
    _mp->timeout = (Sint32)MPDRV_TIMEOUT(MPDRV_START_TIMEOUT);
    _mp->send_size = 0;
    _mp->last_cmd_words = 0;
    _mp->next_seq = 1;
    _mp->debugmode = 0;
    _mp->unk_10ec = 0;
    _mp->recv_pending = 0;
    _mp->nopcount = START_NOPCOUNT;
    _mp->speed = 0;
    _mp->dreqcount = START_DREQCOUNT;
    _mp->rootplay = START_ROOTPLAY;
    _mp->optimize = 0;
    _mp->nops = 0;
    _mp->gunmode = 0;
    _mp->active_gunmode = 0;
    _mp->autoflash = 0;
    _mp->tag_port = TAG_PORT;
    _mp->tag_dev = TAG_DEV;
    _mp->tag_info = TAG_INFO;
    _mp->tag_enbl = TAG_ENBL;
    _mp->tag_stat = TAG_STAT;
    _mp->tag_radr = TAG_RADR;
    _mp->tag_tout = TAG_TOUT;
    _mp->tag_drqc = TAG_DRQC;
    _mp->tag_func = TAG_FUNC;
    _mp->tag_end = TAG_END;
    mpdrv_swapmode(MPDRV_SWAP_DATA);
    maple_point_at_registers();
}
#endif

#if REGION > REGION_JAPAN
/* what a set call passes mpdrv_dpf when it finds the semaphore held. SHC
 * places constants in the order they are defined. the image holds this one
 * after the initializer of mpdrv_init_globals's port_bits */
static const char maple_no_semaphore[] =
    "***FATAL ERROR:Cannot get semaphore!\n";

#endif
Sint32 mpdrv_insertnop(Sint32 count)
{
    Sint32 i;
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
#if REGION <= REGION_JAPAN
    for (i = 0; i < count; i++) {
        *word++ = PATTERN_NOP;
    }
    _mp->last_cmd_words = count;
    _mp->send_size += count * 4;
#else
    for (i = 0; i < count; i++) {
        *word++ = MPDRV_PATTERN_NOP;
    }
    _mp->last_cmd_words = count;
    _mp->send_size += count * WORD_SIZE;
#endif
    return 0;
}

#if REGION <= REGION_JAPAN
Sint32 mpdrv_setcmd(Sint32 device, Uint8 command, const void *data,
                    Sint32 count, const void *extra, Sint32 extra_count)
{
    Sint32 i;
    Sint32 total;
    Sint32 length;
    Sint32 device_port;
    Sint32 last_port;
    Uint32 words;
    Uint8 address;
    Uint8 origin;
    Uint32 *word;
    const Sint32 *from;
    const char *bytes;
    struct mp_context *context;

    if (_mp->device[device].queued) {
        return -1;
    }
    _mp->device[device].queued = command;
    total = count + extra_count;
    words = total + COMMAND_HEAD;
    /* @hack spelling: length, a copy of words, which keeps device in R9 and
     * the 44-byte device stride in R10 (0x8c124cc6, 0x8c124cd2); without it,
     * the two swap and 62 of 291 words differ */
    length = words;
    address = _mp_Per2APTable[device];
    origin = address & ADDRESS_PORT;
    device_port = origin >> 6 & 3;
    /* @hack spelling: _mp through context, which keeps the pointer for
     * last_cmd_words and nopcount; through _mp itself, SHC reads it again,
     * and 243 of 291 words differ */
    context = _mp;
    if (_mp->nopcount > 0 && context->last_cmd_words > 0) {
        /* @hack type: the header's high half as Sint16, which SHC
         * sign-extends before the mask (EXTS.W R4,R4 at 0x8c124d48 in
         * 1ST_READ.BIN); without the cast, 81 of 291 words differ in each
         * image */
        /* @hack spelling: last_port through a local, which holds it in R4;
         * compared in place, it loads into R3, and 37 of 291 words differ */
        last_port = (Sint16)(*context->last_cmd >> 16) & 3;
        if (device_port == last_port) {
            mpdrv_insertnop(context->nopcount);
        }
    }
    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word++ = device_port << 16 | (Uint8)total;
    *word++ = (Uint32)mpdrv_v2p(_mp->recv_data[_mp->recv_side][device]);
    from = data;
    if (_mp->swapmode == 1) {
        *word++ = PACK_WORD(command, address, origin, total);
        for (i = 0; i < count; i++) {
            *word++ = *from++;
        }
    } else {
        *word++ = PACK_WORD(total, origin, address, command);
        for (i = 0; i < count; i++) {
            /* @hack spelling: word stepped in a statement of its own; as
             * *word++ = SWAP_WORD(*from), the function is 4 bytes longer and
             * 144 of 291 words differ */
            *word = SWAP_WORD(*from);
            word++;
            from++;
        }
    }
    if (_mp->swapmode == 1) {
        bytes = extra;
        for (i = 0; i < extra_count; i++) {
            *word++ = PACK_WORD(bytes[0], bytes[1], bytes[2], bytes[3]);
            bytes += 4;
        }
    } else {
        from = extra;
        for (i = 0; i < extra_count; i++) {
            *word++ = *from++;
        }
    }
    _mp->last_cmd_words = length;
    _mp->send_size += length * 4;
    _mp->device[device].queued_seq = _mp->next_seq++;
    _mp->next_seq &= 0x7fffffff;
    if (_mp->next_seq == 0) {
        _mp->next_seq = 1;
    }
    return _mp->device[device].queued_seq;
}
#else
/* queue command for device as mpdrv_setcmd_force does, and make it device's
 * queued command. it returns the command's sequence number, or -1 when device
 * has a command queued already */
Sint32 mpdrv_setcmd(Sint32 device, Uint8 command, const void *data,
                    Sint32 count, const void *extra, Sint32 extra_count)
{
    Sint32 i;
    Sint32 total;
    Sint32 length;
    Sint32 device_port;
    Sint32 last_port;
    Uint32 words;
    Uint8 address;
    Uint8 origin;
    Uint32 *word;
    const Sint32 *from;
    /* @hack type: the extra words' bytes as char, where Uint8 would do */
    const char *bytes;
    struct mp_context *context;

    if (_mp->device[device].queued) {
        return -1;
    }
    _mp->device[device].queued = command;
    total = count + extra_count;
    /* @hack type: COMMAND_HEAD added as a Uint32, where an int would do */
    /* @hack spelling: words, which holds the sum until length takes it,
     * where length = total + (Uint32)COMMAND_HEAD would do */
    words = total + (Uint32)COMMAND_HEAD;
    length = words;
    address = _mp_Per2APTable[device];
    origin = address & ADDRESS_PORT;
    /* @hack redundant: the & PORT_MASK, though the shift leaves only the
     * port's bits */
    device_port = origin >> ADDRESS_PORT_SHIFT & PORT_MASK;
    /* @hack spelling: _mp through context for last_cmd_words, last_cmd and
     * the nopcount passed to mpdrv_insertnop, not through _mp at each */
    context = _mp;
    if (_mp->nopcount > 0 && context->last_cmd_words > 0) {
        /* @hack type: the header's high half cast to Sint16 ahead of the
         * mask, where (*context->last_cmd >> MPDRV_PORT_SHIFT) & PORT_MASK
         * would do */
        /* @hack spelling: last_port through a local, not compared in
         * place */
        last_port =
            (Sint16)(*context->last_cmd >> MPDRV_PORT_SHIFT) & PORT_MASK;
        if (device_port == last_port) {
            mpdrv_insertnop(context->nopcount);
        }
    }
    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word++ = MPDRV_HEADER_PORT(device_port) | (Uint8)total;
    *word++ = (Uint32)mpdrv_v2p(_mp->recv_data[_mp->recv_side][device]);
    from = data;
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        *word++ = PACK_WORD(command, address, origin, total);
        for (i = 0; i < count; i++) {
            *word++ = *from++;
        }
    } else {
        *word++ = PACK_WORD(total, origin, address, command);
        for (i = 0; i < count; i++) {
            /* @hack spelling: word stepped in a statement of its own, where
             * *word++ = SWAP_WORD(*from) would do */
            *word = SWAP_WORD(*from);
            word++;
            from++;
        }
    }
    /* @hack redundant: a second test of swapmode, which nothing since the
     * first changes, not merged into the first */
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        bytes = extra;
        for (i = 0; i < extra_count; i++) {
            *word++ = PACK_WORD(bytes[0], bytes[1], bytes[2], bytes[3]);
            bytes += WORD_SIZE;
        }
    } else {
        from = extra;
        for (i = 0; i < extra_count; i++) {
            *word++ = *from++;
        }
    }
    _mp->last_cmd_words = length;
    _mp->send_size += length * WORD_SIZE;
    _mp->device[device].queued_seq = _mp->next_seq++;
    _mp->next_seq &= 0x7fffffff;
    if (_mp->next_seq == 0) {
        _mp->next_seq = 1;
    }
    return _mp->device[device].queued_seq;
}
#endif

#if REGION <= REGION_JAPAN
Sint32 mpdrv_hreset(Sint32 port)
{
    /* @hack spelling: the command's address through word, which holds it in
     * R6 (0x8c124f46); through _mp->last_cmd itself it takes R2, and 6 of 29
     * words differ */
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word = port << 16 | PATTERN_RESET;
    _mp->last_cmd_words = 1;
    _mp->send_size += 4;
    return 0;
}
#else
Sint32 mpdrv_setcmd_force(Sint32 device, Uint8 command, const void *data,
                          Sint32 count, const void *extra, Sint32 extra_count)
{
    Sint32 i;
    Sint32 total;
    Sint32 length;
    Sint32 device_port;
    Sint32 last_port;
    Uint32 words;
    Uint8 address;
    Uint8 origin;
    Uint32 *word;
    const Sint32 *from;
    /* @hack type: the extra words' bytes as char, where Uint8 would do */
    const char *bytes;

    total = count + extra_count;
    /* @hack type: COMMAND_HEAD added as a Uint32, where an int would do */
    /* @hack spelling: words, which holds the sum until length takes it,
     * where length = total + (Uint32)COMMAND_HEAD would do */
    words = total + (Uint32)COMMAND_HEAD;
    length = words;
    address = _mp_Per2APTable[device];
    origin = address & ADDRESS_PORT;
    /* @hack redundant: the & PORT_MASK, though the shift leaves only the
     * port's bits */
    device_port = origin >> ADDRESS_PORT_SHIFT & PORT_MASK;
    if (_mp->nopcount > 0 && _mp->last_cmd_words > 0) {
        /* @hack type: the header's high half cast to Sint16 ahead of the
         * mask, where (*_mp->last_cmd >> MPDRV_PORT_SHIFT) & PORT_MASK would
         * do */
        /* @hack spelling: last_port through a local, not compared in
         * place */
        last_port = (Sint16)(*_mp->last_cmd >> MPDRV_PORT_SHIFT) & PORT_MASK;
        if (device_port == last_port) {
            mpdrv_insertnop(_mp->nopcount);
        }
    }
    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word++ = MPDRV_HEADER_PORT(device_port) | (Uint8)total;
    *word++ = (Uint32)mpdrv_v2p(_mp->recv_data[_mp->recv_side][device]);
    from = data;
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        *word++ = PACK_WORD(command, address, origin, total);
        for (i = 0; i < count; i++) {
            *word++ = *from++;
        }
    } else {
        *word++ = PACK_WORD(total, origin, address, command);
        for (i = 0; i < count; i++) {
            /* @hack spelling: word stepped in a statement of its own, where
             * *word++ = SWAP_WORD(*from) would do */
            *word = SWAP_WORD(*from);
            word++;
            from++;
        }
    }
    /* @hack redundant: a second test of swapmode, which nothing since the
     * first changes, not merged into the first */
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        bytes = extra;
        for (i = 0; i < extra_count; i++) {
            *word++ = PACK_WORD(bytes[0], bytes[1], bytes[2], bytes[3]);
            bytes += WORD_SIZE;
        }
    } else {
        from = extra;
        for (i = 0; i < extra_count; i++) {
            *word++ = *from++;
        }
    }
    _mp->last_cmd_words = length;
    _mp->send_size += length * WORD_SIZE;
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
Sint32 mpdrv_sdckbenable(Sint32 port)
{
    /* @hack spelling: the command's address through word, which holds it in
     * R6 (0x8c124f92); through _mp->last_cmd itself it takes R2, and 3 of 29
     * words differ */
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word = port << 16 | PATTERN_GUN_ON;
    _mp->last_cmd_words = 1;
    _mp->send_size += 4;
    return 0;
}
#else
/* add port's reset pattern to the frame being built, and return 0 */
Sint32 mpdrv_hreset(Sint32 port)
{
    /* @hack spelling: the pattern stored through word, not through
     * _mp->last_cmd */
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word = MPDRV_HEADER_PORT(port) | MPDRV_PATTERN_RESET;
    _mp->last_cmd_words = 1;
    _mp->send_size += WORD_SIZE;
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
Sint32 mpdrv_sdckbdisable(Sint32 port)
{
    /* @hack spelling: the command's address through word, which holds it in
     * R6 (0x8c124fce); through _mp->last_cmd itself it takes R2, and 6 of 29
     * words differ */
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word = port << 16 | PATTERN_GUN_OFF;
    _mp->last_cmd_words = 1;
    _mp->send_size += 4;
    return 0;
}
#else
/* add the pattern that puts port in light gun mode, and return 0 */
Sint32 mpdrv_sdckbenable(Sint32 port)
{
    /* @hack spelling: the pattern stored through word, not through
     * _mp->last_cmd */
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word = MPDRV_HEADER_PORT(port) | MPDRV_PATTERN_GUN_ON;
    _mp->last_cmd_words = 1;
    _mp->send_size += WORD_SIZE;
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
Sint32 mpdrv_check_port_dmy(Sint32 port)
{
    KDS_PORT *state = &_mp->port[port];

    state->lmold = state->lmon;
    state->lmon = 0;
    state->lmcon = (state->lmold ^ state->lmon) & state->lmon;
    state->lmremv = ~state->lmon & (state->lmold ^ state->lmon);
    return 0;
}
#else
/* add the pattern that takes port out of light gun mode, and return 0 */
Sint32 mpdrv_sdckbdisable(Sint32 port)
{
    /* @hack spelling: the pattern stored through word, not through
     * _mp->last_cmd */
    Uint32 *word;

    _mp->last_cmd += _mp->last_cmd_words;
    word = _mp->last_cmd;
    *word = MPDRV_HEADER_PORT(port) | MPDRV_PATTERN_GUN_OFF;
    _mp->last_cmd_words = 1;
    _mp->send_size += WORD_SIZE;
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
Sint32 mpdrv_check_port_gun(Sint32 port)
{
    KDS_PORT *state = &_mp->port[port];
    Uint32 *head;
    Uint32 response;
    Sint32 result;
    /* the source address in the root device's response header, in which the
     * root device sets the bit of each expansion socket in use */
    Sint32 presence;
    char *bytes;

    head = _mp->recv_data[1 - _mp->recv_side][_mp_RootDeviceNo[port]];
    response = *head;
    switch (response) {
    case 0xffffffff:
    case 0xffffff00:
        state->playcount++;
        if (state->playcount > _mp->rootplay) {
            presence = 0;
            result = -1;
        } else {
            return 0;
        }
        break;
    default:
        /* @hack spelling: a byte cursor, which each branch of the if steps to
         * its byte. as ((char *)&response)[1] and [2], the else branch loads
         * through MOV.B @(2,R6),R0, presence and result trade R4 and R6, and
         * 42 of 92 words differ */
        /* @hack spelling: result cleared in each branch; cleared after the if,
         * its zero is copied to R3, not R2, and 1 of 92 words differ */
        if (_mp->swapmode == 1) {
            bytes = (char *)&response;
            bytes++;
            presence = *bytes; /* NOLINT(bugprone-signed-char-misuse) */
            /* @hack redundant: a step past the byte, which keeps each
             * branch's load of it; without it, the branches share one load
             * after the if, the function loses that load and its pool's .RES.W
             * pad, 4 bytes, and 41 of 92 words differ */
            bytes++;
            state->playcount = result = 0;
        } else {
            bytes = (char *)&response;
            bytes += 2;
            presence = *bytes; /* NOLINT(bugprone-signed-char-misuse) */
            state->playcount = result = 0;
        }
        break;
    }
    state->lmold = state->lmon;
    state->lmon = presence & (ADDRESS_PORT | ADDRESS_ROOT);
    state->lmcon = (state->lmold ^ state->lmon) & state->lmon;
    state->lmremv = ~state->lmon & (state->lmold ^ state->lmon);
    return result;
}

Sint32 mpdrv_check_port(Sint32 port)
{
    KDS_PORT *state = &_mp->port[port];
    Uint32 *head;
    Uint32 response;
    Sint32 result;
    /* the source address in the root device's response header, in which the
     * root device sets the bit of each expansion socket in use */
    Sint32 presence;
    char *bytes;

    head = _mp->recv_data[1 - _mp->recv_side][_mp_RootDeviceNo[port]];
    response = *head;
    switch (response) {
    case 0xffffffff:
    case 0xffffff00:
        state->playcount++;
        if (state->playcount > _mp->rootplay) {
            presence = 0;
            result = -1;
        } else {
            return 0;
        }
        break;
    default:
        /* @hack spelling: a byte cursor, which each branch of the if steps to
         * its byte. as ((char *)&response)[1] and [2], the else branch loads
         * through MOV.B @(2,R6),R0, presence and result trade R4 and R6, and
         * 40 of 90 words differ */
        /* @hack spelling: result cleared in each branch; cleared after the if,
         * its zero is copied to R3, not R2, and 1 of 90 words differ */
        if (_mp->swapmode == 1) {
            bytes = (char *)&response;
            bytes++;
            presence = *bytes; /* NOLINT(bugprone-signed-char-misuse) */
            /* @hack redundant: a step past the byte, which keeps each
             * branch's load of it; without it, the branches share one load
             * after the if, the function loses that load and its pool's .RES.W
             * pad, 4 bytes, and 39 of 90 words differ */
            bytes++;
            state->playcount = result = 0;
        } else {
            bytes = (char *)&response;
            bytes += 2;
            presence = *bytes; /* NOLINT(bugprone-signed-char-misuse) */
            state->playcount = result = 0;
        }
        break;
    }
    state->lmold = state->lmon;
    state->lmon = presence;
    state->lmcon = (state->lmold ^ state->lmon) & state->lmon;
    state->lmremv = ~state->lmon & (state->lmold ^ state->lmon);
    return result;
}
#else
Sint32 mpdrv_check_port(Sint32 port)
{
    KDS_PORT *state = &_mp->port[port];
    /* @hack spelling: the root device's response area held in response,
     * where the header read in place would do */
    Uint32 *response;
    Uint32 head;
    Sint32 result;
    Uint8 lmon;
    Uint8 *bytes;

    response = _mp->recv_data[1 - _mp->recv_side][_mp_RootDeviceNo[port]];
    head = *response;
    switch (head) {
    case UNANSWERED:
    case UNANSWERED_ZERO:
        state->playcount++;
        /* @hack spelling: the return in an else, where an early return while
         * playcount is within rootplay would do */
        if (state->playcount > _mp->rootplay) {
            lmon = 0;
            result = -1;
        } else {
            return 0;
        }
        break;
    default:
        /* @hack spelling: a byte cursor that each branch sets, where ((Uint8
         * *)&head)[HEAD_SOURCE_SWAPPED] and [HEAD_SOURCE] would do */
        if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
            bytes = (Uint8 *)&head + HEAD_SOURCE_SWAPPED;
        } else {
            bytes = (Uint8 *)&head + HEAD_SOURCE;
        }
        lmon = *bytes;
        state->playcount = 0;
        result = 0;
        break;
    }
    state->lmold = state->lmon;
    state->lmon = lmon;
    state->lmcon = (state->lmold ^ state->lmon) & state->lmon;
    state->lmremv = ~state->lmon & (state->lmold ^ state->lmon);
    return result;
}
#endif

Sint32 mpdrv_make_devicedata(Sint32 device, Sint32 port)
{
    KDS_PORT *state = &_mp->port[port];
    struct maple_device *dev = &_mp->device[device];
    KDS_DEVICEINFO *info = &_mp->info[device];
    Uint32 *response = _mp->recv_data[1 - _mp->recv_side][device];
    Uint8 socket_bit;
    Sint32 result;

    dev->old = dev->on;
    dev->old_command = dev->command;
    if (dev->sent_seq) {
        dev->done_seq = dev->sent_seq;
        dev->sent_seq = 0;
    }
    socket_bit = _mp_Per2APTable[device] & ADDRESS_SOCKETS;
#if REGION <= REGION_JAPAN
    if (_mp->gun_ports == 0) {
        if (socket_bit) {
            result = update_expansion(socket_bit, state, info, dev, response);
        } else {
            result = update_root(port, info, dev, response);
        }
    } else {
        if (socket_bit) {
            result =
                update_gun_expansion(socket_bit, state, info, dev, response);
        } else {
            result = update_gun_root(port, info, dev, response);
        }
    }
    if (dev->sent != 0) {
        dev->recvdata = _mp->recv_data[1 - _mp->recv_side][device];
    }
#else
    if (socket_bit) {
        result = maple_update_expansion(socket_bit, state, info, dev, response);
    } else {
        result = maple_update_root(port, info, dev, response);
    }
    /* @hack spelling: sent compared with 0, where if (dev->sent) would do */
    if (dev->sent != 0) {
        /* @hack spelling: the response area looked up again, where response,
         * which holds it, would do */
        dev->recvdata = _mp->recv_data[1 - _mp->recv_side][device];
    }
#endif
    if (dev->recognized) {
        dev->changed = 0;
        dev->recognized = 0;
    }
    dev->changed |= dev->connect;
    dev->changed |= dev->remove;
    return result;
}

#if REGION <= REGION_JAPAN
static Sint32 decide_presence(struct maple_device *dev, Uint32 *response)
{
    if (dev->sent == MPDRV_CMD_DREQ) {
        if (dev->response == KDD_RES_DEVICESTATUS) {
            dev->on = 1;
        } else {
            dev->on = 0;
        }
    } else {
        switch (dev->response) {
        /* @hack spelling: a body and break of its own for 0x00; sharing the
         * next case's, SHC tests 0xff with BT and adds a BRA to the default,
         * the function is 4 bytes longer and 10 of 26 words differ */
        case 0x00:
            dev->on = 0;
            break;
        case KDD_RES_NORESPONSE:
            dev->on = 0;
            break;
        default:
            dev->on = 1;
            break;
        }
    }
    return 0;
}
#else
/* set dev->on from its response to the frame last received, and return 0.
 * where the frame sent dev MPDRV_CMD_DREQ, on means the response is
 * KDD_RES_DEVICESTATUS. otherwise on means any response code but
 * KDD_RES_NORESPONSE and 0 */
/* @hack redundant: response, which the function never reads */
static Sint32 maple_decide_presence(struct maple_device *dev, Uint32 *response)
{
    if (dev->sent == MPDRV_CMD_DREQ) {
        if (dev->response == KDD_RES_DEVICESTATUS) {
            dev->on = 1;
        } else {
            dev->on = 0;
        }
    } else {
        switch (dev->response) {
        case KDD_RES_NORESPONSE:
        case 0:
            dev->on = 0;
            break;
        default:
            dev->on = 1;
            break;
        }
    }
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
static Sint32 clear_response(struct maple_device *dev, Uint32 *response)
{
    dev->response = dev->dst_ap = dev->src_ap = dev->datasize = 0xff;
    dev->errcode = -1;
    return 0;
}

static Sint32 read_response(struct maple_device *dev, Uint32 *response)
{
    Uint32 head = *response++;
    Uint8 *bytes;

    if (_mp->swapmode == 1) {
        bytes = (Uint8 *)&head;
        dev->datasize = *bytes++;
        dev->src_ap = *bytes++;
        dev->dst_ap = *bytes++;
        dev->response = *bytes;
    } else {
        bytes = (Uint8 *)&head;
        dev->response = *bytes++;
        dev->dst_ap = *bytes++;
        dev->src_ap = *bytes++;
        dev->datasize = *bytes;
    }
    if (dev->response == KDD_RES_NORESPONSE) {
        dev->errcode = -1;
    } else if (dev->response < 0xe0) {
        dev->errcode = 0;
    } else {
        dev->errcode = *response;
    }
    return 0;
}
#else
/* copy the header of dev's response into dev, and return 0. dev->errcode
 * becomes -1 for KDD_RES_NORESPONSE, and 0 for a response code below
 * ERROR_RESPONSE. for any other code, it becomes the word after the header */
static Sint32 maple_read_response(struct maple_device *dev, Uint32 *response)
{
    Uint32 head = *response++;
    /* @hack spelling: head's bytes read through a cursor, where ((Uint8
     * *)&head)[0] to [3] would do */
    Uint8 *bytes;

    /* @hack spelling: the cursor set in each branch, not once above the
     * if */
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        bytes = (Uint8 *)&head;
        dev->datasize = *bytes++;
        dev->src_ap = *bytes++;
        dev->dst_ap = *bytes++;
        dev->response = *bytes;
    } else {
        bytes = (Uint8 *)&head;
        dev->response = *bytes++;
        dev->dst_ap = *bytes++;
        dev->src_ap = *bytes++;
        dev->datasize = *bytes;
    }
    if (dev->response == KDD_RES_NORESPONSE) {
        dev->errcode = -1;
    } else if (dev->response < ERROR_RESPONSE) {
        dev->errcode = 0;
    } else {
        dev->errcode = *response;
    }
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
static Sint32 update_gun_root(Sint32 port, KDS_DEVICEINFO *info,
                              struct maple_device *dev, Uint32 *response)
{
    if (_mp->gun_port != port) {
        return 0;
    }
    if (_mp->gun_ports & 1 << port) {
        read_response(dev, response);
    } else {
        clear_response(dev, response);
    }
    decide_presence(dev, response);
    dev->connect = (dev->old ^ dev->on) & dev->on;
    dev->remove = ~dev->on & (dev->old ^ dev->on);
    if (_mp->swapmode == 1) {
        if (dev->response != KDD_RES_NORESPONSE && dev->response != 0) {
            mpdrv_swaplong(response, (Uint8)*response + 1);
        }
    }
    if (dev->on) {
        dev->command = MPDRV_CMD_GETCOND;
    } else {
        dev->command = MPDRV_CMD_DREQ;
    }
    /* @hack redundant: a test of remove with no effect, which keeps the image's
     * read and test of it (MOV.B @(3,R14),R0 at 0x8c125442 in 1ST_READ.BIN);
     * without it, 27 of 94 words differ */
    if (dev->remove) {
    }
    if (dev->connect) {
        info->is_root = 1;
        read_info(info, dev, response);
    }
    if (dev->remove) {
        clear_info(info);
    }
    return 0;
}

static Sint32 update_root(Sint32 port, KDS_DEVICEINFO *info,
                          struct maple_device *dev, Uint32 *response)
{
    read_response(dev, response);
    decide_presence(dev, response);
    dev->connect = (dev->old ^ dev->on) & dev->on;
    dev->remove = ~dev->on & (dev->old ^ dev->on);
    if (_mp->swapmode == 1) {
        if (dev->response != KDD_RES_NORESPONSE && dev->response != 0) {
            mpdrv_swaplong(response, (Uint8)*response + 1);
        }
    }
    if (dev->on) {
        dev->command = MPDRV_CMD_GETCOND;
    } else {
        dev->command = MPDRV_CMD_DREQ;
    }
    /* @hack redundant: a test of remove with no effect, which keeps the image's
     * read and test of it (MOV.B @(3,R14),R0 at 0x8c1254e6 in 1ST_READ.BIN);
     * without it, 21 of 75 words differ */
    if (dev->remove) {
    }
    if (dev->connect) {
        info->is_root = 1;
        read_info(info, dev, response);
    }
    if (dev->remove) {
        clear_info(info);
    }
    return 0;
}

static Sint32 update_gun_expansion(Uint8 socket_bit, KDS_PORT *state,
                                   KDS_DEVICEINFO *info,
                                   struct maple_device *dev, Uint32 *response)
{
    clear_response(dev, response);
    dev->remove = dev->connect = 0;
    if (state->lmremv & socket_bit) {
        /* @hack redundant: MPDRV_CMD_DKILL, which the store of
         * MPDRV_CMD_ABSENT below replaces (0x8c125546, 0x8c125552 in
         * 1ST_READ.BIN); without it, the function runs 4 bytes short and 23 of
         * 47 words differ in each image */
        dev->command = MPDRV_CMD_DKILL;
        dev->on = 0;
        dev->remove = 1;
        dev->retries = 0;
    }
    dev->command = MPDRV_CMD_ABSENT;
    dev->on = 0;
    if (dev->remove) {
        info->is_root = 0;
        clear_info(info);
    }
    return 0;
}
#else
/* update a port's root device from its response, and return 0. its standing
 * command becomes MPDRV_CMD_GETCOND while it is present, and MPDRV_CMD_DREQ
 * while it is not. info is read when it connects, and cleared when it is
 * removed */
/* @hack redundant: port, which the function never reads */
static Sint32 maple_update_root(Sint32 port, KDS_DEVICEINFO *info,
                                struct maple_device *dev, Uint32 *response)
{
    maple_read_response(dev, response);
    maple_decide_presence(dev, response);
    dev->connect = (dev->old ^ dev->on) & dev->on;
    dev->remove = ~dev->on & (dev->old ^ dev->on);
    /* @hack spelling: the tests nested, where one test of all three
     * conditions would do */
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        if (dev->response != KDD_RES_NORESPONSE && dev->response != 0) {
            mpdrv_swaplong(response, (Uint8)*response + 1);
        }
    }
    if (dev->on) {
        dev->command = MPDRV_CMD_GETCOND;
    } else {
        dev->command = MPDRV_CMD_DREQ;
    }
    /* @hack redundant: an empty test of remove */
    if (dev->remove) {
    }
    if (dev->connect) {
        info->is_root = 1;
        maple_read_info(info, dev, response);
    }
    if (dev->remove) {
        maple_clear_info(info);
    }
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
static Sint32 update_expansion(Uint8 socket_bit, KDS_PORT *state,
                               KDS_DEVICEINFO *info, struct maple_device *dev,
                               Uint32 *response)
{
    Uint32 head;

    read_response(dev, response);
    dev->remove = dev->connect = 0;
    if (state->lmcon & socket_bit) {
        dev->command = MPDRV_CMD_DREQ;
        dev->on = 0;
        dev->retries++;
    }
    if (state->lmremv & socket_bit) {
        dev->command = MPDRV_CMD_DKILL;
        dev->on = 0;
        dev->remove = 1;
        dev->retries = 0;
    } else {
        /* @hack redundant: an empty else, which has SHC load state->lmon below
         * into R2 (MOV.B @R10,R2 at 0x8c1255cc); without it, SHC loads
         * state->lmon into R3, and 3 of 158 words differ */
    }
    if (state->lmon & socket_bit) {
        if (dev->sent == MPDRV_CMD_NONE) {
            if (dev->on) {
                dev->command = MPDRV_CMD_NONE;
            }
        } else if (dev->sent == MPDRV_CMD_DREQ) {
            if (dev->response == KDD_RES_DEVICESTATUS) {
                dev->connect = 1;
                dev->on = 1;
                dev->command = MPDRV_CMD_NONE;
            } else {
                dev->retries++;
                if (dev->retries > _mp->dreqcount) {
                    dev->on = 0;
                    dev->command = MPDRV_CMD_ABSENT;
                    dev->retries = 0;
                } else {
                    dev->command = MPDRV_CMD_DREQ;
                }
            }
        } else if (dev->sent == MPDRV_CMD_DKILL) {
            dev->remove = 1;
            dev->on = 0;
            dev->command = MPDRV_CMD_ABSENT;
            dev->retries = 0;
        } else if (dev->sent) {
            dev->command = MPDRV_CMD_NONE;
        }
    } else {
        dev->command = MPDRV_CMD_ABSENT;
        dev->on = 0;
    }
    if (dev->on && dev->sent) {
        /* @hack spelling: the byte order's test on its own; in the &&, SHC
         * moves head's copy to R4 into the BT's delay slot, and 2 of 158
         * words differ */
        if (_mp->swapmode == 1) {
            head = *response;
            if (head != 0xffffffff && head != 0xffffff00) {
                mpdrv_swaplong(response, (Uint8)*response + 1);
            }
        }
    }
    if (dev->connect) {
        info->is_root = 0;
        read_info(info, dev, response);
    }
    if (dev->remove) {
        info->is_root = 0;
        clear_info(info);
    }
    return 0;
}
#else
/* update the device in a port's expansion socket from its response and the
 * port's state, and return 0. socket_bit is the socket's bit in
 * state->lmon */
static Sint32 maple_update_expansion(Uint8 socket_bit, KDS_PORT *state,
                                     KDS_DEVICEINFO *info,
                                     struct maple_device *dev, Uint32 *response)
{
    maple_read_response(dev, response);
    dev->connect = 0;
    dev->remove = 0;
    if (state->lmcon & socket_bit) {
        dev->command = MPDRV_CMD_DREQ;
        dev->on = 0;
        dev->retries++;
    }
    if (state->lmremv & socket_bit) {
        dev->command = MPDRV_CMD_DKILL;
        dev->on = 0;
        dev->remove = 1;
        dev->retries = 0;
    } else {
        /* @hack redundant: an empty else */
    }
    if (state->lmon & socket_bit) {
        if (dev->sent == MPDRV_CMD_NONE) {
            if (dev->on) {
                dev->command = MPDRV_CMD_NONE;
            }
        } else if (dev->sent == MPDRV_CMD_DREQ) {
            if (dev->response == KDD_RES_DEVICESTATUS) {
                dev->connect = 1;
                dev->on = 1;
                dev->command = MPDRV_CMD_NONE;
            } else {
                dev->retries++;
                if (dev->retries > _mp->dreqcount) {
                    dev->on = 0;
                    dev->command = MPDRV_CMD_ABSENT;
                    dev->retries = 0;
                } else {
                    dev->command = MPDRV_CMD_DREQ;
                }
            }
        } else if (dev->sent == MPDRV_CMD_DKILL) {
            dev->remove = 1;
            dev->on = 0;
            dev->command = MPDRV_CMD_ABSENT;
            dev->retries = 0;
        } else if (dev->sent) {
            dev->command = MPDRV_CMD_NONE;
        }
    } else {
        dev->command = MPDRV_CMD_ABSENT;
        dev->on = 0;
    }
    /* @hack spelling: the tests nested three deep, where one test of all
     * five conditions would do */
    if (dev->on && dev->sent) {
        if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
            if (*response != UNANSWERED && *response != UNANSWERED_ZERO) {
                mpdrv_swaplong(response, (Uint8)*response + 1);
            }
        }
    }
    if (dev->connect) {
        info->is_root = 0;
        maple_read_info(info, dev, response);
    }
    if (dev->remove) {
        info->is_root = 0;
        maple_clear_info(info);
    }
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
static Sint32 read_info(KDS_DEVICEINFO *info, struct maple_device *dev,
                        Uint32 *response)
{
    Sint32 i;
    Uint8 *from;
    /* @hack spelling: one zero, in R7, for every terminator; with a 0 at
     * each store, the frame loses R13's save, the loops take other
     * registers, the function is 4 bytes shorter and 145 of 160 words
     * differ */
    char zero = 0;
    Uint8 *to;

    response++;
    from = (Uint8 *)response;
    info->function = PACK_WORD(from[0], from[1], from[2], from[3]);
    from += 4;
    /* NOLINTBEGIN(readability-redundant-control-flow) */
    /* @hack spelling: the counter set ahead of the for; set in it, the counter
     * moves into the entry branch's delay slot, and 3 of 160 words differ */
    i = 0;
    to = info->fd[0];
    for (; i < 4; i++) {
        /* @hack spelling: to and from stepped on their own; as
         * *to++ = *from++, the loop's counter and pointer trade R13 and R14,
         * its byte and the later fd loops' take R2, not R3, and 12 of 160
         * words differ */
        *to = *from;
        to++;
        from++;
        /* @hack redundant: a continue at the loop's end; without it, the next
         * two loops' byte takes R2, not R3, and 4 of 160 words differ */
        continue;
    }
    /* @hack spelling: the counter set ahead of the for; set in it, the counter
     * moves into the entry branch's delay slot, and 3 of 160 words differ */
    i = 0;
    to = info->fd[1];
    for (; i < 4; i++) {
        /* @hack spelling: to and from stepped on their own; as
         * *to++ = *from++, 10 of 160 words differ */
        *to = *from;
        to++;
        from++;
        /* @hack redundant: a continue at the loop's end; without it, the next
         * loop's byte takes R2, not R3, and 2 of 160 words differ */
        continue;
    }
    /* NOLINTEND(readability-redundant-control-flow) */
    /* @hack spelling: the counter set ahead of the for; set in it, the loop
     * counts down, and 7 of 160 words differ */
    i = 0;
    to = info->fd[2];
    for (; i < 4; i++) {
        /* @hack spelling: to and from stepped on their own; as
         * *to++ = *from++, 8 of 160 words differ */
        *to = *from;
        to++;
        from++;
    }
    info->area_code = *from++;
    if (info->is_root) {
        info->connector_dir[0] = *from & 3;
        info->connector_dir[1] = *from >> 2 & 3;
    } else {
        info->connector_dir[0] = expansion_direction[*from & 15];
        /* @hack type: a char store; to the Uint8 field, SHC loads a zero of
         * its own into R2 rather than storing R7, and 65 of 160 words differ */
        ((char *)info->connector_dir)[1] = zero;
    }
    if (_mp->swapmode == 1) {
        /* @hack spelling: the counter set ahead of the for; set in it, the loop
         * counts down, the function is 2 bytes shorter and 82 of 160 words
         * differ */
        i = 0;
        to = (Uint8 *)info->product_name;
        for (; i < 31; i++) {
            *to = *from;
            /* @hack spelling: the step spelled to = to + 1; as to++, fd[2]'s
             * counter and pointer trade R13 and R14, and 7 of 160 words
             * differ */
            to = to + 1;
            from++;
        }
    } else {
        from++;
        /* @hack spelling: the counter set ahead of the for; set in it, the loop
         * counts down, the function is 2 bytes shorter and 62 of 160 words
         * differ */
        i = 0;
        to = (Uint8 *)info->product_name;
        for (; i < 30; i++) {
            *to = *from;
            /* @hack spelling: the step spelled to = to + 1; as to++, fd[1]'s
             * and fd[2]'s counters and pointers trade R13 and R14, this loop's
             * R14 and R6, and 21 of 160 words differ */
            to = to + 1;
            from++;
        }
        info->product_name[30] = zero;
    }
    info->product_name[31] = zero;
    /* @hack redundant: a goto to the next label; without it, SHC tests the
     * fd[2] loop and the loops after it at their ends, keeps in R0 what R13
     * holds and saves no R13, the function is 10 bytes shorter, and 130 of 160
     * words differ */
    goto license;
license:
    /* @hack spelling: the counter set ahead of the for; set in it, the loop
     * counts down, the function is 2 bytes shorter and 47 of 160 words
     * differ */
    i = 0;
    to = (Uint8 *)info->license;
    for (; i < 60; i++) {
        *to = *from;
        /* @hack spelling: the step spelled to = to + 1; as to++, fd[1]'s and
         * fd[2]'s counters and pointers trade R13 and R14, and 14 of 160 words
         * differ */
        to = to + 1;
        from++;
    }
    info->license[60] = zero;
    info->stdby_pow = from[0] | from[1] << 8;
    info->max_pow = from[2] | from[3] << 8;
    return 0;
}
#else
/* copy a device's description from the words after its response header into
 * info, and return 0. product_name and license end in a NUL */
/* @hack redundant: dev, which the function never reads */
static Sint32 maple_read_info(KDS_DEVICEINFO *info, struct maple_device *dev,
                              Uint32 *response)
{
    Uint8 *from;
    /* @hack spelling: zero, a local for each 0 the function stores, where a 0
     * at each store would do */
    char zero = 0;
    Uint8 *to;

    /* @hack spelling: response stepped past the header, where from = (Uint8
     * *)(response + 1) would do */
    response++;
    from = (Uint8 *)response;
    info->function = PACK_WORD(from[0], from[1], from[2], from[3]);
    from += WORD_SIZE;
    for (to = info->fd[0]; to < &info->fd[0][4]; to++) {
        *to = *from++;
    }
    for (to = info->fd[1]; to < &info->fd[1][4]; to++) {
        *to = *from++;
    }
    for (to = info->fd[2]; to < &info->fd[2][4]; to++) {
        *to = *from++;
    }
    info->area_code = *from++;
    if (info->is_root) {
        info->connector_dir[0] = *from & ROOT_DIRECTION_MASK;
        info->connector_dir[1] =
            *from >> ROOT_DIRECTION_SHIFT & ROOT_DIRECTION_MASK;
    } else {
        info->connector_dir[0] =
            maple_expansion_direction[*from & EXPANSION_DIRECTION_MASK];
        /* @hack type: the zero stored as a char, not to the Uint8 field
         * itself */
        ((char *)info->connector_dir)[1] = zero;
    }
    /* @bug logic: under MPDRV_SWAP_COMMAND, copies the connector byte into
     * product_name[0], with the name after it. the connector's reads leave
     * from on that byte (0x8c15c8d6, 0x8c15c904). this path copies from there
     * (MOV.B @R5+,R3 at 0x8c15c92a), and the other steps past it (ADD #1,R5
     * at 0x8c15c93e). no shipped code sets swapmode to MPDRV_SWAP_COMMAND:
     * only pdSetMode can, through kdSetDriverMode, and no word in any image
     * holds its address, 0x8c10f180 */
    if (_mp->swapmode == MPDRV_SWAP_COMMAND) {
        for (to = (Uint8 *)info->product_name;
             to < (Uint8 *)&info->product_name[NAME_BYTES + 1]; to++) {
            *to = *from++;
        }
    } else {
        from++;
        for (to = (Uint8 *)info->product_name;
             to < (Uint8 *)&info->product_name[NAME_BYTES]; to++) {
            *to = *from++;
        }
        info->product_name[NAME_BYTES] = zero;
    }
    info->product_name[NAME_LAST] = zero;
    for (to = (Uint8 *)info->license;
         to < (Uint8 *)&info->license[LICENSE_BYTES]; to++) {
        *to = *from++;
    }
    info->license[LICENSE_BYTES] = zero;
    info->stdby_pow = from[0] | from[1] << 8;
    info->max_pow = from[2] | from[3] << 8;
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
static Sint32 clear_info(KDS_DEVICEINFO *info)
{
    Sint32 i;

    fill_words(info, 0, WORDS(*info));
    info->product_name[0] = '(';
    info->product_name[1] = 'n';
    info->product_name[2] = 'o';
    info->product_name[3] = 'n';
    info->product_name[4] = 'e';
    info->product_name[5] = ')';
    for (i = 6; i < 31; i++) {
        info->product_name[i] = ' ';
    }
    info->product_name[31] = 0;
    return 0;
}
#else
/* describe no device in info, and return 0. info is zeros, but for a
 * product_name of "(none)" padded with spaces */
static Sint32 maple_clear_info(KDS_DEVICEINFO *info)
{
    Sint32 i;

    fill_words(info, 0, WORDS(*info));
    info->product_name[0] = '(';
    info->product_name[1] = 'n';
    info->product_name[2] = 'o';
    info->product_name[3] = 'n';
    info->product_name[4] = 'e';
    info->product_name[5] = ')';
    for (i = NONE_LENGTH; i < NAME_LAST; i++) {
        info->product_name[i] = ' ';
    }
    info->product_name[NAME_LAST] = 0;
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
/* defined below mpdrv_init_globals: SHC writes constants to section C in
 * source order, and the image holds port_bits' initializer, which
 * mpdrv_init_globals copies, ahead of this string */
static const char semaphore_error[] = "***FATAL ERROR:Cannot get semaphore!\n";

#endif
Sint32 mpdrv_set_getcond(Sint32 device, Sint32 func)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_getcond_ns(device, func);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_getcond_ns(Sint32 device, Sint32 func)
{
#if REGION <= REGION_JAPAN
    /* @hack spelling: func through a copy; with &func, the zero arguments
     * take R2, not R3, and 3 of 15 words differ */
    Sint32 word = func;
#else
    /* @hack spelling: func through a copy, where &func would do */
    Sint32 function_word = func;
#endif

#if REGION <= REGION_JAPAN
    return mpdrv_setcmd(device, MPDRV_CMD_GETCOND, &word, 1, NULL, 0);
#else
    return mpdrv_setcmd(device, MPDRV_CMD_GETCOND, &function_word, 1, NULL, 0);
#endif
}

Sint32 mpdrv_set_dreq(Sint32 device)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_dreq_ns(device);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_dreq_ns(Sint32 device)
{
    return mpdrv_setcmd(device, MPDRV_CMD_DREQ, NULL, 0, NULL, 0);
}

Sint32 mpdrv_set_dkill(Sint32 device)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_dkill_ns(device);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_dkill_ns(Sint32 device)
{
    return mpdrv_setcmd(device, MPDRV_CMD_DKILL, NULL, 0, NULL, 0);
}

Sint32 mpdrv_set_dreset(Sint32 device)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_dreset_ns(device);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_dreset_ns(Sint32 device)
{
    return mpdrv_setcmd(device, MPDRV_CMD_DRESET, NULL, 0, NULL, 0);
}

Sint32 mpdrv_set_allstatreq(Sint32 device)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_allstatreq_ns(device);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_allstatreq_ns(Sint32 device)
{
    return mpdrv_setcmd(device, MPDRV_CMD_ALLSTATREQ, NULL, 0, NULL, 0);
}

Sint32 mpdrv_set_getminfo(Sint32 device, Sint32 func, Sint32 pt)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_getminfo_ns(device, func, pt);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_getminfo_ns(Sint32 device, Sint32 func, Sint32 pt)
{
    Sint32 words[2];

    words[0] = func;
    words[1] = pt << 24;
    return mpdrv_setcmd(device, MPDRV_CMD_GETMINFO, words, 2, NULL, 0);
}

Sint32 mpdrv_set_bread(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                       Sint32 block)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_bread_ns(device, func, pt, phase, block);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_bread_ns(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                          Sint32 block)
{
    Sint32 words[2];

    words[0] = func;
    words[1] = pt << 24 | phase << 16 | block;
    return mpdrv_setcmd(device, MPDRV_CMD_BREAD, words, 2, NULL, 0);
}

Sint32 mpdrv_set_bwrite(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                        Sint32 block, const void *src, Sint32 size)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_bwrite_ns(device, func, pt, phase, block, src, size);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_bwrite_ns(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                           Sint32 block, const void *src, Sint32 size)
{
    Sint32 words[2];

    words[0] = func;
    words[1] = pt << 24 | phase << 16 | block;
    return mpdrv_setcmd(device, MPDRV_CMD_BWRITE, words, 2, src, size);
}

Sint32 mpdrv_set_getlerr(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_getlerr_ns(device, func, pt, phase, block);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_getlerr_ns(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                            Sint32 block)
{
    Sint32 words[2];

    words[0] = func;
    words[1] = pt << 24 | phase << 16 | block;
    return mpdrv_setcmd(device, MPDRV_CMD_GETLERR, words, 2, NULL, 0);
}

Sint32 mpdrv_set_transagain(Sint32 device)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_transagain_ns(device);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_transagain_ns(Sint32 device)
{
    return mpdrv_setcmd(device, MPDRV_CMD_TRANSAGAIN, NULL, 0, NULL, 0);
}

Sint32 mpdrv_set_arctrl(Sint32 device, const void *buf)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_arctrl_ns(device, buf);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_arctrl_ns(Sint32 device, const void *buf)
{
    Sint32 func = KDD_FUNC_ARGUN;

    return mpdrv_setcmd(device, MPDRV_CMD_ARCTRL, &func, 1, buf, 1);
}

Sint32 mpdrv_set_ft4ctrl(Sint32 device, const void *buf)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_ft4ctrl_ns(device, buf);
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_ft4ctrl_ns(Sint32 device, const void *buf)
{
    Sint32 func = KDD_FUNC_SOUNDINPUT;

    return mpdrv_setcmd(device, MPDRV_CMD_FT4CTRL, &func, 1, buf, 1);
}

Sint32 mpdrv_set_setcond(Sint32 device, Sint32 func, const void *buf,
                         Sint32 size)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_setcond_ns(device, func, buf, size);
    *_mp_SemaphoreAddress = 0;
    return result;
}

#if REGION <= REGION_JAPAN
Sint32 mpdrv_set_setcond_ns(Sint32 device, Sint32 func, const void *buf,
                            Sint32 size)
{
    /* @hack spelling: func through a copy; &func spills func to the top of
     * the frame, and 9 of 18 words differ */
    Sint32 word = func;

    return mpdrv_setcmd(device, MPDRV_CMD_SETCOND, &word, 1, buf, size);
}
#else
Sint32 mpdrv_set_setcond_ns(Sint32 device, Sint32 func, const void *buf,
                            Sint32 size)
{
    /* @hack spelling: func through a copy, where &func would do */
    Sint32 function_word = func;

    return mpdrv_setcmd(device, MPDRV_CMD_SETCOND, &function_word, 1, buf,
                        size);
}
#endif

Sint32 mpdrv_set_hreset(Sint32 port)
{
    return mpdrv_set_hreset_ns(port);
}

Sint32 mpdrv_set_hreset_ns(Sint32 port)
{
    return mpdrv_hreset(port);
}

Sint32 mpdrv_set_end(void)
{
    Sint32 result;

    if (!tas(_mp_SemaphoreAddress)) {
#if REGION <= REGION_JAPAN
        mpdrv_dpf(semaphore_error);
        return -2;
#else
        mpdrv_dpf(maple_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
#endif
    }
    result = mpdrv_set_end_ns();
    *_mp_SemaphoreAddress = 0;
    return result;
}

Sint32 mpdrv_set_end_ns(void)
{
#if REGION <= REGION_JAPAN
    /* @hack spelling: the command's address through word, which holds it in
     * R4; through _mp->last_cmd itself it takes R3, and 7 of 10 words differ */
#else
    /* @hack spelling: the command's address through word, not through
     * _mp->last_cmd */
#endif
    Uint32 *word = _mp->last_cmd;

#if REGION <= REGION_JAPAN
    *word |= LAST_COMMAND;
#else
    *word |= MPDRV_LAST_HEADER;
#endif
    return 0;
}

/* store count words of value at record, and return count */
static Sint32 fill_words(void *record, Sint32 value, Sint32 count)
{
    Sint32 i;
    Sint32 *p;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side clears by memset, which sets a block in system RAM by
     * SH4ZAM's pair stores. each caller fills a record of _mp_Context's with
     * 0 */
    if (value == 0 && count > 0) {
        memset(record, 0, (size_t)count * 4);
        return count;
    }
#endif
#endif
#if REGION <= REGION_JAPAN
    /* @hack spelling: p, a cursor SHC keeps in R0 and steps in the loop's delay
     * slot (ADD #4,R0 at 0x8c125ce6 in 1ST_READ.BIN); as p[i], the function
     * runs 4 bytes longer and 9 of 12 words differ in each image */
#else
    /* @hack spelling: p, a cursor set in the for's first clause, where
     * ((Sint32 *)record)[i] would do */
#endif
    for (i = 0, p = record; i < count; i++) {
        *p++ = value;
    }
    return count;
}

void *mpdrv_v2p(void *addr)
{
#if REGION <= REGION_JAPAN
    return (void *)((Uint32)addr & 0x0fffffff);
#else
    return (void *)((Uint32)addr & DMA_ADDRESS_MASK);
#endif
}

void *mpdrv_p2v(void *addr)
{
    return addr;
}

#if REGION <= REGION_JAPAN
static void set_registers(void)
{
    _mp->reg = MAPLE_REGISTERS;
}
#else
static void maple_point_at_registers(void)
{
    _mp->reg = MAPLE_REGISTERS;
}
#endif
