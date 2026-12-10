#include <input/common.h>

#include <spdlog/spdlog.h>
#include <libinput.h>
#include <libudev.h>
#include <linux/input-event-codes.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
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
        switch (libinput_event_get_type(ev)) {
            case LIBINPUT_EVENT_DEVICE_ADDED: {
                auto *dev = libinput_event_get_device(ev);
                spdlog::info("Linux input backend: Device added: {}", libinput_device_get_name(dev));
                break;
            }
            case LIBINPUT_EVENT_DEVICE_REMOVED: {
                auto *dev = libinput_event_get_device(ev);
                spdlog::info("Linux input backend: Device removed: {}", libinput_device_get_name(dev));
                break;
            }
            case LIBINPUT_EVENT_KEYBOARD_KEY: {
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
            default:
                break;
            }
        libinput_event_destroy(ev);
    }
    return 0;
}