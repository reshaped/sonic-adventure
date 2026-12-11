#if REGION <= REGION_JAPAN
/* peripheral server, which updates each port's state from Kaede's Maple
 * bus frames */
#else
/* the peripheral server and the light gun calls. the server updates each
 * port's PDS_PERIPHERAL from what Kaede holds for its device */
#endif
#include <kaede.h>
#include <sg_pdkbd.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

/* 24 ports: six on each of the four connectors */
#define PORTS 24
#define PORTS_PER_CONNECTOR 6
#if REGION > REGION_JAPAN
#define CONNECTORS 4
#endif
/* a condition's offset in a device's response, after its header and function
 * words */
#define CONDITION 8
#if REGION <= REGION_JAPAN
/* the bit of a trigger's value that is set from 128 up, where the trigger also
 * presses the digital L or R */
#define TRIGGER_PRESSED 0x80
/* a stick axis' value at rest */
#define AXIS_CENTER 128
#else
/* the high half of on, the buttons a condition doesn't hold, all up */
#define HIGH_BUTTONS_UP 0xffff0000
/* a stick axis' value at rest */
#define AXIS_CENTER 128
/* PDD_MODE_TYPE_A moves support's bits 18 to 31 down TYPE_A_SHIFT, into
 * TYPE_A_MOVED, and gives each analog trigger four bits */
#define TYPE_A_SHIFT 10
#define TYPE_A_MOVED 0x3fff00
#define TYPE_A_L 0xf0
#define TYPE_A_R 0x0f
/* the trigger values at and above which a trigger holds its digital button
 * down, and at and below which it lets it up, until pdSetThreshold */
#define THRESHOLD_ON 192
#define THRESHOLD_OFF 160
/* the member exports these functions, though no header of the SDK declares
 * them */
/* NOLINTBEGIN(misc-use-internal-linkage) */
void pdInitPeripheralEx(Sint32 logic, Sint32 *permap, void **recvbuf,
                        void *sendbuf, Sint32 num);
void pdExecPeripheralServerUser(void);
void pdSetOptimize(Uint32 count);
Uint32 pdGetOptimize(void);
void pdSetThreshold(Uint8 on, Uint8 off);
void pdGunEnter(Uint32 portbit);
void pdGunLeave(void);
Sint32 pdGunCheck(void);
void pdGunGetPosition(Sint32 *x, Sint32 *y);
void pdGunSetFlashColor(Uint32 color);
Uint32 pdGunGetFlashColor(void);
Sint32 pdGunGetLatchedPort(void);
void pdGunSetTrigger(Uint32 port);
void pdGunSetCallback(Sint32 (*func)(void));
#endif

#if REGION <= REGION_JAPAN
const char pdgBuild[] = "\npd Ver 1.07 Build:Sep 07 1998 11:53:37\n";
static const char no_device[] = "(no device)";
Uint8 pdl_threshold_down = 192;
Uint8 pdl_threshold_up = 64;
Sint8 pdgEnableSupport;
Sint8 pdgKaedeInitFlag;
#else
const char pdgBuild[41] = {
#include "shinobi/pdmain/pdgBuild.inc"
};
/* the Kaede handler slot that pdGunLeave empties */
const Uint32 pdgGunHandlerNo = 10;
/* pdExecPeripheralServer updates the ports only while this is set */
const Bool pdgAutoServer = true;

Bool pdgEnableSupport;
/* true when the last init call started Kaede */
Bool pdgKaedeInitFlag;
/* the gun mode pdGunEnter last set, or 0 after an init call or pdGunLeave */
Uint32 pdgGunMode;
#endif
PDS_PERIPHERAL pdgPeripheral[PORTS];
Sint32 pdgPerError[PORTS];
Sint32 pdgLogic;
#if REGION > REGION_JAPAN
Uint8 pdgThOn;
Uint8 pdgThOff;
/* NOLINTEND(misc-use-internal-linkage) */

static const char no_device[] = "(no device)";
/* each connector's controller port, by the connector kdGetGunLatchedPort
 * returns */
static const Sint32 gun_ports[CONNECTORS] = {PDD_PORT_A0, PDD_PORT_B0,
                                             PDD_PORT_C0, PDD_PORT_D0};
/* whether each port's l trigger holds PDD_DGT_TL down, and its r trigger
 * PDD_DGT_TR */
static Uint8 l_pressed[PORTS];
static Uint8 r_pressed[PORTS];
#endif

static void clear_peripheral(PDS_PERIPHERAL *per);
#if REGION <= REGION_JAPAN
static void read_controller(PDS_PERIPHERAL *per, const KDS_DEVICE *device);
static Uint32 type_a_support(Uint32 support);
void _pd_peripheral_set_id(PDS_PERIPHERAL *per, const PDS_PERIPHERALINFO *info);
Sint32 _pd_peripheral_error(PDS_PERIPHERAL *per, const PDS_PERIPHERALINFO *info,
                            const KDS_DEVICE *device);
#endif

#if REGION <= REGION_JAPAN
void pdInitPeripheral(Sint32 logic, void *recvbuf, void *sendbuf)
{
    int i;

    pdgLogic = logic;
    pdgKaedeInitFlag = false;
    pdgEnableSupport = true;
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    for (i = 0; i < PORTS; i++) {
        clear_peripheral(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
    }
    if (sendbuf != NULL && recvbuf != NULL) {
        pdgKaedeInitFlag = true;
        kdInitSystem(sendbuf, recvbuf);
    }
}
#else
void pdInitPeripheral(Sint32 logic, void *recvbuf, void *sendbuf)
{
    Sint32 i;

    pdgLogic = logic;
    pdgKaedeInitFlag = false;
    pdgEnableSupport = true;
    pdgGunMode = 0;
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    if (sendbuf != NULL && recvbuf != NULL) {
        pdgKaedeInitFlag = true;
        kdInitSystem(recvbuf, sendbuf);
    }
    for (i = 0; i < PORTS; i++) {
        pdgPeripheral[i].info = (PDS_PERIPHERALINFO *)kdGetDeviceInfo(i);
        clear_peripheral(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
        l_pressed[i] = false;
        r_pressed[i] = false;
    }
    pdgThOn = THRESHOLD_ON;
    pdgThOff = THRESHOLD_OFF;
}

void pdInitPeripheralEx(Sint32 logic, Sint32 *permap, void **recvbuf,
                        void *sendbuf, Sint32 num)
{
    Sint32 i;

    pdgLogic = logic;
    pdgKaedeInitFlag = false;
    pdgEnableSupport = true;
    pdgGunMode = 0;
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    /* NOLINTNEXTLINE(bugprone-multi-level-implicit-pointer-conversion) */
    if (sendbuf != NULL && recvbuf != NULL) {
        pdgKaedeInitFlag = true;
        kdInitSystemEx(permap, recvbuf, sendbuf, num);
    }
    for (i = 0; i < PORTS; i++) {
        pdgPeripheral[i].info = (PDS_PERIPHERALINFO *)kdGetDeviceInfo(i);
        clear_peripheral(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
        l_pressed[i] = false;
        r_pressed[i] = false;
    }
    pdgThOn = THRESHOLD_ON;
    pdgThOff = THRESHOLD_OFF;
}
#endif

/* reset per to no device, with no button pressed in the current logic */
static void clear_peripheral(PDS_PERIPHERAL *per)
{
    per->id = 0;
    per->support = 0;
    if (pdgLogic == PDD_PLOGIC_ACTIVE) {
        per->on = 0;
        per->off = 0xffffffff;
        per->press = 0;
        per->release = 0;
    } else {
        per->on = 0xffffffff;
        per->off = 0;
        per->press = 0xffffffff;
        per->release = 0xffffffff;
    }
    per->x1 = per->y1 = per->x2 = per->y2 = per->l = per->r = 0;
    per->extend = NULL;
    per->name = (char *)no_device;
}

#if REGION <= REGION_JAPAN
/* read a controller's condition into per. the response clears a button's bit
 * while the button is pressed. per->on keeps that sense, except under
 * PDD_PLOGIC_ACTIVE, which inverts it */
static void read_controller(PDS_PERIPHERAL *per, const KDS_DEVICE *device)
{
    Uint8 *data = device->recvdata;
    Uint32 on;

    data += CONDITION;
    on = (data[1] << 8) | data[0] | 0xffff0000;
    if (data[3] & TRIGGER_PRESSED) {
        on &= ~PDD_DGT_TL;
    }
    if (data[2] & TRIGGER_PRESSED) {
        on &= ~PDD_DGT_TR;
    }
    if (pdgLogic == PDD_PLOGIC_ACTIVE) {
        on ^= 0xffffffff;
    }
    per->on = on;
    per->r = (per->support & PDD_DEV_SUPPORT_AR) ? data[2] : 0;
    per->l = (per->support & PDD_DEV_SUPPORT_AL) ? data[3] : 0;
    per->x1 = (per->support & PDD_DEV_SUPPORT_AX1) ? data[4] - AXIS_CENTER : 0;
    per->y1 = (per->support & PDD_DEV_SUPPORT_AY1) ? data[5] - AXIS_CENTER : 0;
    per->x2 = (per->support & PDD_DEV_SUPPORT_AX2) ? data[6] - AXIS_CENTER : 0;
    per->y2 = (per->support & PDD_DEV_SUPPORT_AY2) ? data[7] - AXIS_CENTER : 0;
}
#else
/* read a controller's condition into per. the response clears a button's bit
 * while the button is pressed. a trigger holds its digital button down from
 * pdgThOn and lets it up at pdgThOff, and between them keeps it as it was.
 * per->on keeps the response's sense, except under PDD_PLOGIC_ACTIVE, which
 * inverts it */
static void read_controller(PDS_PERIPHERAL *per, const KDS_DEVICE *device,
                            Sint32 port)
{
    Uint32 on;
    Uint8 *data;

    data = device->recvdata;
    data = data + CONDITION;
    on = data[0] | data[1] << 8 | HIGH_BUTTONS_UP;
    if (data[3] >= pdgThOn) {
        on &= ~PDD_DGT_TL;
        l_pressed[port] = true;
    } else if (data[3] <= pdgThOff) {
        on |= PDD_DGT_TL;
        l_pressed[port] = false;
    } else if (l_pressed[port]) {
        on &= ~PDD_DGT_TL;
    }
    if (data[2] >= pdgThOn) {
        on &= ~PDD_DGT_TR;
        r_pressed[port] = true;
    } else if (data[2] <= pdgThOff) {
        on |= PDD_DGT_TR;
        r_pressed[port] = false;
    } else if (r_pressed[port]) {
        on &= ~PDD_DGT_TR;
    }
    if (pdgLogic == PDD_PLOGIC_ACTIVE) {
        on ^= 0xffffffff;
    }
    per->on = on;
    per->r = (per->support & PDD_DEV_SUPPORT_AR) ? data[2] : 0;
    per->l = (per->support & PDD_DEV_SUPPORT_AL) ? data[3] : 0;
    per->x1 = (per->support & PDD_DEV_SUPPORT_AX1) ? data[4] - AXIS_CENTER : 0;
    per->y1 = (per->support & PDD_DEV_SUPPORT_AY1) ? data[5] - AXIS_CENTER : 0;
    per->x2 = (per->support & PDD_DEV_SUPPORT_AX2) ? data[6] - AXIS_CENTER : 0;
    per->y2 = (per->support & PDD_DEV_SUPPORT_AY2) ? data[7] - AXIS_CENTER : 0;
}
#endif

/* return support rearranged into PDD_MODE_TYPE_A's layout */
#if REGION <= REGION_JAPAN
static Uint32 type_a_support(Uint32 support)
{
    /* @hack redundant: register on type_a, which keeps it in R14 (MOV.L
     * @R15,R14 at 0x8c61b68a); without it, type_a takes the frame and 26 of 32
     * words differ */
    register Uint32 type_a;
    /* @hack redundant: two register locals never used, which with type_a have
     * the function save R12 to R14 (0x8c61b680 to 0x8c61b684); without them,
     * 29 of 32 words differ */
    register Uint32 spare1;
    register Uint32 spare2;

    type_a = (support >> 10) & 0x3fff00;
    if (support & PDD_DEV_SUPPORT_AL) {
        type_a |= 0xf0;
    }
    if (support & PDD_DEV_SUPPORT_AR) {
        type_a |= 0x0f;
    }
    return type_a;
}
#else
static Uint32 type_a_support(Uint32 support)
{
    Uint32 type_a = (support >> TYPE_A_SHIFT) & TYPE_A_MOVED;

    if (support & PDD_DEV_SUPPORT_AL) {
        type_a |= TYPE_A_L;
    }
    if (support & PDD_DEV_SUPPORT_AR) {
        type_a |= TYPE_A_R;
    }
    return type_a;
}
#endif

#if REGION <= REGION_JAPAN
void _pd_peripheral_set_id(PDS_PERIPHERAL *per, const PDS_PERIPHERALINFO *info)
{
    Uint32 support;

    if (info->type & PDD_DEVTYPE_CONTROLLER) {
        if (kdDevGetControllerInfo((KDS_CONTROLLERINFO *)&support,
                                   (const KDS_DEVICEINFO *)info) < 0) {
            per->support = 0;
            per->id = 0;
            return;
        }
    } else if (info->type & PDD_DEVTYPE_ARGUN) {
        if (kdDevGetGunInfo((KDS_GUNINFO *)&support,
                            (const KDS_DEVICEINFO *)info) < 0) {
            per->support = 0;
            per->id = 0;
            return;
        }
    }
    if (kdGetDriverMode(KDD_MODE_DEVENDIAN) == PDD_MODE_TYPE_A) {
        per->support = type_a_support(support);
    } else {
        per->support = support;
    }
    per->id = per->support;
    per->name = (char *)info->product_name;
    /* @hack redundant: a return at the end, which gives the function a second
     * epilogue that nothing reaches (0x8c61b782 to 0x8c61b78a in 1ST_READ.BIN).
     * without it, that epilogue's 12 bytes go, so every function after it in
     * the object moves 12 bytes, though none of this one's reached words
     * changes: 0 of 83 words differ in each image */
    return; /* NOLINT(readability-redundant-control-flow) */
}
#else
/* set per's support and id from info's controller function data, and per's
 * name to info's product_name */
static void set_id(PDS_PERIPHERAL *per, const KDS_DEVICEINFO *info)
{
    KDS_CONTROLLERINFO controller;

#ifdef NONMATCHING
    /* repairs the read the tag below names: a device without
     * KDD_FUNC_CONTROLLER takes support and id 0 */
    controller.button = 0;
#endif
    /* @bug uninitialized: a light gun without KDD_FUNC_CONTROLLER skips
     * kdDevGetControllerInfo, and takes support and id from controller,
     * which nothing set */
    if (info->function & KDD_FUNC_CONTROLLER) {
        if (kdDevGetControllerInfo(&controller, info) < 0) {
            per->support = 0;
            per->id = 0;
            return;
        }
    }
    if (kdGetDriverMode(KDD_MODE_DEVENDIAN) == PDD_MODE_TYPE_A) {
        per->support = type_a_support(controller.button);
    } else {
        per->support = controller.button;
    }
    per->id = per->support;
    per->name = (char *)info->product_name;
}
#endif

/* the PDD_ERR_ code for a device's response */
#if REGION <= REGION_JAPAN
Sint32 _pd_peripheral_error(PDS_PERIPHERAL *per, const PDS_PERIPHERALINFO *info,
                            const KDS_DEVICE *device)
{
    switch (device->response) {
    case KDD_RES_TRANSMITAGAIN:
        return (Sint32)PDD_ERR_RETRY;
    case 0:
    case KDD_RES_DEVICESTATUS:
    case KDD_RES_DEVICEALLSTATUS:
    case KDD_RES_DATATRANSFER:
    case KDD_RES_NORESPONSE:
        return PDD_ERR_OK;
    default:
        return (Sint32)PDD_ERR_GENERIC;
    }
}
#else
/* @hack redundant: per and info, parameters it never reads */
static Sint32 response_error(PDS_PERIPHERAL *per, const KDS_DEVICEINFO *info,
                             const KDS_DEVICE *device)
{
    switch (device->response) {
    case KDD_RES_TRANSMITAGAIN:
        return (Sint32)PDD_ERR_RETRY;
    case KDD_RES_NORESPONSE:
    case KDD_RES_DATATRANSFER:
    case KDD_RES_DEVICESTATUS:
    case KDD_RES_DEVICEALLSTATUS:
    case 0:
        return PDD_ERR_OK;
    default:
        return (Sint32)PDD_ERR_GENERIC;
    }
}
#endif

#if REGION <= REGION_JAPAN
void pdExecPeripheralServer(void)
{
    int i;
    int connector;
    Uint32 changed;
    const KDS_DEVICE *device;
    const PDS_PERIPHERALINFO *info;
    PDS_PERIPHERAL *per;

    /* @hack redundant: per stepped in the for, though the body sets it again
     * (ADD #52,R2 at 0x8c61b946 in 1ST_READ.BIN); without the step, the
     * function runs 4 bytes short and 16 of 176 words differ in each image */
    for (i = 0, connector = 0; i < PORTS; i++, per++) {
        device = kdGetDevice(i);
        info = (const PDS_PERIPHERALINFO *)kdGetDeviceInfo(i);
        per = &pdgPeripheral[i];
        per->info = (PDS_PERIPHERALINFO *)info;
        per->old = per->on;
        pdgPerError[i] = _pd_peripheral_error(per, info, device);
        if (i % PORTS_PER_CONNECTOR == 0) {
            connector++;
            if ((info->type & (PDD_DEVTYPE_CONTROLLER | PDD_DEVTYPE_ARGUN)) &&
                device->connect == 0 &&
                device->response == KDD_RES_DATATRANSFER) {
                _pd_peripheral_set_id(per, info);
                read_controller(per, device);
            } else if ((info->type & PDD_DEVTYPE_KEYBOARD) &&
                       device->connect == 0 &&
                       device->response == KDD_RES_DATATRANSFER) {
                pdSetKbdData(connector, per, device, info);
            } else {
                clear_peripheral(per);
            }
            per->off = ~per->on;
            if (pdgLogic == PDD_PLOGIC_ACTIVE) {
                changed = per->on ^ per->old;
                per->press = changed & per->on;
                per->release = changed & per->off;
            } else {
                changed = per->on ^ per->old;
                changed ^= 0xffffffff;
                per->press = changed | per->on;
                per->release = changed | per->off;
            }
        } else {
            per->name = (char *)info->product_name;
        }
    }
}
#else
void pdExecPeripheralServer(void)
{
    if (pdgAutoServer) {
        pdExecPeripheralServerUser();
    }
}

void pdExecPeripheralServerUser(void)
{
    Sint32 i;
    Sint32 connector;
    const KDS_DEVICE *device;
    const KDS_DEVICEINFO *info;
    PDS_PERIPHERAL *per;
    Uint32 changed;

    for (i = 0, connector = 0; i < PORTS; i++) {
        device = kdGetDevice(i);
        info = kdGetDeviceInfo(i);
        per = &pdgPeripheral[i];
        per->info = (PDS_PERIPHERALINFO *)info;
        per->old = per->on;
        pdgPerError[i] = response_error(per, info, device);
        if (i % PORTS_PER_CONNECTOR == 0) {
            if ((info->function & (KDD_FUNC_CONTROLLER | KDD_FUNC_ARGUN)) &&
                device->connect == 0 &&
                device->response == KDD_RES_DATATRANSFER) {
                set_id(per, info);
                read_controller(per, device, i);
            } else if ((info->function & PDD_DEVTYPE_KEYBOARD) &&
                       device->connect == 0 &&
                       device->response == KDD_RES_DATATRANSFER) {
                pdSetKbdData(connector, per, device,
                             (const PDS_PERIPHERALINFO *)info);
            } else {
                clear_peripheral(per);
            }
            per->off = ~per->on;
            if (pdgLogic == PDD_PLOGIC_ACTIVE) {
                changed = per->old ^ per->on;
                per->press = per->on & changed;
                per->release = changed & per->off;
            } else {
                changed = per->old ^ per->on;
                changed ^= 0xffffffff;
                per->press = per->on | changed;
                per->release = changed | per->off;
            }
            connector++;
        } else {
            per->name = (char *)info->product_name;
        }
    }
}
#endif

const PDS_PERIPHERAL *pdGetPeripheral(Uint32 port)
{
    return &pdgPeripheral[port];
}

void pdExitPeripheral(void)
{
#if REGION <= REGION_JAPAN
    int i;
#else
    Sint32 i;
#endif

    if (pdgKaedeInitFlag) {
        kdExitSystem();
    }
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    for (i = 0; i < PORTS; i++) {
        clear_peripheral(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
    }
}

Sint32 pdGetPeripheralError(Uint32 port)
{
    return pdgPerError[port];
}

const PDS_PERIPHERALINFO *pdGetPeripheralInfo(Uint32 port)
{
    return (const PDS_PERIPHERALINFO *)kdGetDeviceInfo(port);
}

void pdSetMode(Sint32 mode)
{
    kdSetDriverMode(KDD_MODE_DEVENDIAN, mode);
}

Sint32 pdGetMode(void)
{
    return kdGetDriverMode(KDD_MODE_DEVENDIAN);
}

#if REGION > REGION_JAPAN
void pdSetOptimize(Uint32 count)
{
    kdSetDriverMode(KDD_MODE_OPTIMIZE, count);
}

Uint32 pdGetOptimize(void)
{
    return kdGetDriverMode(KDD_MODE_OPTIMIZE);
}

void pdSetThreshold(Uint8 on, Uint8 off)
{
    pdgThOn = on;
    pdgThOff = off;
}

void pdGunEnter(Uint32 portbit)
{
    if (portbit) {
        kdSetDriverMode(KDD_MODE_GUNMODE, portbit);
        kdSetDriverMode(KDD_MODE_AUTOFLASH, -1);
        pdgGunMode = portbit;
    }
}

void pdGunLeave(void)
{
    kdSetDriverMode(KDD_MODE_GUNMODE, 0);
    kdSetDriverMode(KDD_MODE_AUTOFLASH, 0);
    kdSetHandler(pdgGunHandlerNo, NULL);
    pdgGunMode = 0;
}

Sint32 pdGunCheck(void)
{
    return kdGetDriverMode(KDD_MODE_GUNMODE);
}

void pdGunGetPosition(Sint32 *x, Sint32 *y)
{
    kdGetGunPosition(x, y);
}

void pdGunSetFlashColor(Uint32 color)
{
    kdSetDriverMode(KDD_MODE_AUTOFLASH, color);
}

Uint32 pdGunGetFlashColor(void)
{
    return kdGetDriverMode(KDD_MODE_AUTOFLASH);
}

Sint32 pdGunGetLatchedPort(void)
{
    Sint32 port = kdGetGunLatchedPort();

    if (port > 0) {
        port = gun_ports[port];
    }
    return port;
}

void pdGunSetTrigger(Uint32 port)
{
    switch (port) {
    case PDD_PORT_A0:
        kdSetGunTrigger(0);
        break;
    case PDD_PORT_B0:
        kdSetGunTrigger(1);
        break;
    case PDD_PORT_C0:
        kdSetGunTrigger(2);
        break;
    case PDD_PORT_D0:
        kdSetGunTrigger(3);
        break;
    }
}

void pdGunSetCallback(Sint32 (*func)(void))
{
    kdSetGunCallback(func);
}

#endif