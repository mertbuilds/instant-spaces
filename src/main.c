#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "ISS.h"

static CFMachPortRef hotkeyTap = NULL;

static void log_line(const char *fmt, ...) {
    char stamp[32];
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &tm);
    printf("%s ", stamp);
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

static void on_switch(unsigned int newSpaceIndex) {
    log_line("switched to space %u", newSpaceIndex + 1);
}

static CGEventRef hotkey_callback(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *refcon) {
    (void)proxy;
    (void)refcon;
    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        if (hotkeyTap) {
            CGEventTapEnable(hotkeyTap, true);
            log_line("hotkey tap re-enabled");
        }
        return event;
    }
    if (type != kCGEventKeyDown) {
        return event;
    }

    int64_t keycode = CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
    if (keycode != 123 && keycode != 124) {
        return event;
    }
    CGEventFlags flags = CGEventGetFlags(event);
    if (!(flags & kCGEventFlagMaskControl)) {
        return event;
    }
    if (flags & (kCGEventFlagMaskCommand | kCGEventFlagMaskAlternate | kCGEventFlagMaskShift)) {
        return event;
    }

    ISSDirection dir = keycode == 123 ? ISSDirectionLeft : ISSDirectionRight;
    bool ok = iss_switch(dir);
    log_line("hotkey ctrl-%s: %s", dir == ISSDirectionLeft ? "left" : "right", ok ? "switch posted" : "blocked");
    return NULL;
}

static const char *self_path(const char *argv0, char *buf) {
    return realpath(argv0, buf) ? buf : argv0;
}

static int run_check(void) {
    bool trusted = AXIsProcessTrusted();
    printf("accessibility trusted: %s\n", trusted ? "yes" : "no");
    ISSSpaceInfo info;
    if (iss_get_space_info(&info)) {
        printf("space: %u of %u\n", info.currentIndex + 1, info.spaceCount);
        printf("display: %s\n", info.displayID);
        return 0;
    }
    printf("space info: unavailable\n");
    return 1;
}

static void handle_signal(void) {
    log_line("stopping");
    if (hotkeyTap) {
        CGEventTapEnable(hotkeyTap, false);
    }
    iss_destroy();
    exit(0);
}

static void install_signal(int sig) {
    signal(sig, SIG_IGN);
    dispatch_source_t src = dispatch_source_create(DISPATCH_SOURCE_TYPE_SIGNAL, (uintptr_t)sig, 0, dispatch_get_main_queue());
    dispatch_source_set_event_handler(src, ^{
        handle_signal();
    });
    dispatch_resume(src);
}

static double speed_from_defaults(void) {
    CFStringRef app = CFSTR("studio.vinena.instant-spaces");
    CFPreferencesAppSynchronize(app);
    CFPropertyListRef value = CFPreferencesCopyAppValue(CFSTR("gestureSpeed"), app);
    if (!value) {
        return 0;
    }
    double speed = 0;
    bool parsed = false;
    if (CFGetTypeID(value) == CFNumberGetTypeID()) {
        parsed = CFNumberGetValue((CFNumberRef)value, kCFNumberDoubleType, &speed);
    } else if (CFGetTypeID(value) == CFStringGetTypeID()) {
        char buf[64];
        if (CFStringGetCString((CFStringRef)value, buf, sizeof(buf), kCFStringEncodingUTF8) && buf[0]) {
            char *end = NULL;
            speed = strtod(buf, &end);
            parsed = end != buf && *end == '\0';
        }
    }
    CFRelease(value);
    if (!parsed || !(speed > 0)) {
        log_line("ignoring invalid gestureSpeed default");
        return 0;
    }
    return speed;
}

static double speed_from_env(void) {
    const char *speedEnv = getenv("INSTANT_SPACES_SPEED");
    if (!speedEnv || !*speedEnv) {
        return 0;
    }
    char *end = NULL;
    double speed = strtod(speedEnv, &end);
    if (end != speedEnv && *end == '\0' && speed > 0) {
        return speed;
    }
    log_line("ignoring invalid INSTANT_SPACES_SPEED=%s", speedEnv);
    return 0;
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);

    if (argc > 1 && strcmp(argv[1], "--check") == 0) {
        return run_check();
    }

    char pathbuf[PATH_MAX];
    if (!AXIsProcessTrusted()) {
        log_line("no Accessibility permission; grant it to %s", self_path(argv[0], pathbuf));
        return 1;
    }

    if (!iss_init()) {
        log_line("iss_init failed (event tap could not be created)");
        return 1;
    }
    iss_set_swipe_override(true);
    iss_set_overlay_detection_enabled(true);
    iss_set_switch_callback(on_switch);

    double speed = speed_from_defaults();
    if (speed > 0) {
        iss_set_gesture_speed(speed);
        log_line("gesture speed %g (from defaults)", speed);
    } else {
        speed = speed_from_env();
        if (speed > 0) {
            iss_set_gesture_speed(speed);
            log_line("gesture speed %g (from env)", speed);
        } else {
            log_line("gesture speed default (instant)");
        }
    }

    const char *hotkeysEnv = getenv("INSTANT_SPACES_HOTKEYS");
    bool hotkeys = !(hotkeysEnv && strcmp(hotkeysEnv, "0") == 0);
    if (hotkeys) {
        hotkeyTap = CGEventTapCreate(kCGHIDEventTap, kCGHeadInsertEventTap, kCGEventTapOptionDefault,
                                     CGEventMaskBit(kCGEventKeyDown), hotkey_callback, NULL);
        if (!hotkeyTap) {
            log_line("hotkey tap could not be created");
            iss_destroy();
            return 1;
        }
        CFRunLoopSourceRef src = CFMachPortCreateRunLoopSource(NULL, hotkeyTap, 0);
        CFRunLoopAddSource(CFRunLoopGetMain(), src, kCFRunLoopCommonModes);
        CFRelease(src);
        CGEventTapEnable(hotkeyTap, true);
    }

    install_signal(SIGTERM);
    install_signal(SIGINT);

    log_line("running: swipe override on, hotkeys %s", hotkeys ? "on" : "off");
    CFRunLoopRun();
    return 0;
}
