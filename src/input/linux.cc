#include <input/common.h>
#include <input/linux.h>
#include <interface/sdl.h>

#include <spdlog/spdlog.h>
#include <config/config.h>
#include <libinput.h>
#include <libudev.h>
#include <linux/input-event-codes.h>
#include <linux/uinput.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <cstring>
#include <poll.h>

// https://wayland.freedesktop.org/libinput/doc/latest/api/
static int open_restricted(const char *path, int flags, void *) {
    int fd = open(path, flags);
    if (fd < 0) {
        spdlog::error("Failed to open {}: {}", path, strerror(errno));
        return -errno;
    }
    return fd;
}
 
static void close_restricted(int fd, void *user_data) {
    close(fd);
}
 
static const libinput_interface kInterface = {
    .open_restricted = open_restricted,
    .close_restricted = close_restricted,
};

static udev *udevCtx = nullptr;
static libinput *li = nullptr;
static pollfd pfd = {0};

static uinput_setup usetup = {0};
static int uinput_fd = 0;

int InputCommon::Initialize() {
    udevCtx = udev_new();
    if (!udevCtx) return -1;

    li = libinput_udev_create_context(&kInterface, nullptr, udevCtx);
    if (!li) return -2;

    if (libinput_udev_assign_seat(li, "seat0") != 0) {
        spdlog::error("Linux input backend: Failed to assign seat0");
        return -3;
    }

    pfd = { libinput_get_fd(li), POLLIN, 0 };

    uinput_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (uinput_fd < 0) {
        spdlog::error("Failed to open /dev/uinput: {}", strerror(errno));
        return -4;
    }

    /*
    * The ioctls below will enable the device that is about to be
    * created, to pass key events, in this case the space key.
    */

    ioctl(uinput_fd, UI_SET_EVBIT, EV_KEY);
    ioctl(uinput_fd, UI_SET_EVBIT, EV_SYN);
    ioctl(uinput_fd, UI_SET_EVBIT, EV_REP);
    for (int i = 0; i < 256; ++i) {
        ioctl(uinput_fd, UI_SET_KEYBIT, i);
    }

    ioctl(uinput_fd, UI_SET_KEYBIT, BTN_LEFT);
    ioctl(uinput_fd, UI_SET_KEYBIT, BTN_RIGHT);
    ioctl(uinput_fd, UI_SET_KEYBIT, BTN_MIDDLE);
    ioctl(uinput_fd, UI_SET_KEYBIT, BTN_SIDE);
    ioctl(uinput_fd, UI_SET_KEYBIT, BTN_EXTRA);

    ioctl(uinput_fd, UI_SET_EVBIT, EV_REL);
    ioctl(uinput_fd, UI_SET_RELBIT, REL_X);
    ioctl(uinput_fd, UI_SET_RELBIT, REL_Y);
    
    ioctl(uinput_fd, UI_SET_EVBIT, EV_ABS);
    ioctl(uinput_fd, UI_SET_ABSBIT, ABS_X);
    ioctl(uinput_fd, UI_SET_ABSBIT, ABS_Y);

    uinput_abs_setup absX{};
    absX.code = ABS_X;
    absX.absinfo.minimum = 0;
    absX.absinfo.maximum = SDLBackend::CurrentW - 1;
    ioctl(uinput_fd, UI_ABS_SETUP, &absX);

    uinput_abs_setup absY{};
    absY.code = ABS_Y;
    absY.absinfo.minimum = 0;
    absY.absinfo.maximum = SDLBackend::CurrentH - 1;
    ioctl(uinput_fd, UI_ABS_SETUP, &absY);

    memset(&usetup, 0, sizeof(usetup));
    usetup.id.bustype = BUS_USB;
    usetup.id.vendor = 0x1234; /* sample vendor */
    usetup.id.product = 0x6776; /* sample product */
    strcpy(usetup.name, "OP device");

    ioctl(uinput_fd, UI_DEV_SETUP, &usetup);
    ioctl(uinput_fd, UI_DEV_CREATE);
    
    // set up libxkbcommon
    int _xkbires = InputCommon::InitializeXKB();
    if (_xkbires < 0) return _xkbires;
    
    return 0;
}

int InputCommon::PollKeyEvents() {
    int r = poll(&pfd, 1, 100);
    if (r < 0 && errno != EINTR) InputCommon::Looping = false;

    if (libinput_dispatch(li) < 0) {
        spdlog::error("Linux input backend: libinput_dispatch failed!");
        return -1;
    }

    while (libinput_event *ev = libinput_get_event(li)) {
        auto *dev = libinput_event_get_device(ev);
        switch (libinput_event_get_type(ev)) {
            case LIBINPUT_EVENT_DEVICE_ADDED: {
                if (libinput_device_get_id_product(dev) == 0x6776 && OPConfig::PreventRecursion) {
                    spdlog::info("Linux input backend: Ignoring added device: {}", libinput_device_get_name(dev));
                } else {
                    spdlog::info("Linux input backend: New device added: {}", libinput_device_get_name(dev));
                }
                break;
            }
            case LIBINPUT_EVENT_DEVICE_REMOVED: {
                spdlog::info("Linux input backend: Device removed: {}", libinput_device_get_name(dev));
                break;
            }
            case LIBINPUT_EVENT_KEYBOARD_KEY: {
                if (OPConfig::PreventRecursion && libinput_device_get_id_product(dev) == 0x6776) break;
                libinput_event_keyboard* kb = libinput_event_get_keyboard_event(ev);
                bool pressed = libinput_event_keyboard_get_key_state(kb) == LIBINPUT_KEY_STATE_PRESSED;
                PendingEvents.push_back({
                    libinput_event_keyboard_get_key(kb),
                    pressed ? KeyEventType::KEY_EVENT_PRESSED : KeyEventType::KEY_EVENT_RELEASED,
                    (uint64_t)libinput_event_keyboard_get_time_usec(kb)
                });
#ifdef COILPACK_DEBUG
                spdlog::info("Linux input backend: {}: Key {} {}", (uint64_t)libinput_event_keyboard_get_time_usec(kb), libinput_event_keyboard_get_key(kb), pressed ? "down" : "up");
#endif
                break;
            }
            case LIBINPUT_EVENT_POINTER_BUTTON: {
                if (OPConfig::PreventRecursion && libinput_device_get_id_product(dev) == 0x6776) break;
                libinput_event_pointer* p = libinput_event_get_pointer_event(ev);
                bool pressed = libinput_event_pointer_get_button_state(p) == LIBINPUT_BUTTON_STATE_PRESSED;
                PendingEvents.push_back({
                    libinput_event_pointer_get_button(p),
                    pressed ? KeyEventType::KEY_EVENT_PRESSED : KeyEventType::KEY_EVENT_RELEASED,
                    (uint64_t) libinput_event_pointer_get_time_usec(p)
                });
                break;
            }
            default:
                break;
            }
        libinput_event_destroy(ev);
    }
    return 0;
}

// https://www.kernel.org/doc/html/v4.12/input/uinput.html
static void uinputEmit(int fd, int type, int code, int val) {
   struct input_event ie;

   ie.type = type;
   ie.code = code;
   ie.value = val;
   /* timestamp values below are ignored */
   ie.time.tv_sec = 0;
   ie.time.tv_usec = 0;

    if (write(fd, &ie, sizeof(ie)) != sizeof(ie))
        spdlog::error("uinput write failed: {}", strerror(errno));
}

void InputCommon::HoldKey(const std::string &k) {
    uinputEmit(uinput_fd, EV_KEY, InputCommon::KeyList[k].kLinux, 1);
    uinputEmit(uinput_fd, EV_SYN, SYN_REPORT, 0);
}

void InputCommon::ReleaseKey(const std::string &k) {
    uinputEmit(uinput_fd, EV_KEY, InputCommon::KeyList[k].kLinux, 0);
    uinputEmit(uinput_fd, EV_SYN, SYN_REPORT, 0);
}

void InputCommon::MoveMouse(int rx, int ry) {
    uinputEmit(uinput_fd, EV_REL, REL_X, rx);
    uinputEmit(uinput_fd, EV_REL, REL_Y, ry);
    uinputEmit(uinput_fd, EV_SYN, SYN_REPORT, 0);
}

void InputCommon::MoveMouseAbs(int x, int y) {
    uinputEmit(uinput_fd, EV_ABS, ABS_X, x);
    uinputEmit(uinput_fd, EV_ABS, ABS_Y, y);
    uinputEmit(uinput_fd, EV_SYN, SYN_REPORT, 0);
}