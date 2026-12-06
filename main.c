#include <ApplicationServices/ApplicationServices.h>
#include <dispatch/dispatch.h>

static const int kLeftKey = 123;
static const int kRightKey = 124;
static const int kUpKey = 126;

static CFMachPortRef g_tap = 0;

static void
resizeFrontWindow(CGKeyCode keycode)
{
    CFArrayRef windows = 0;
    AXUIElementRef app = 0;
    AXUIElementRef focused = 0;
    AXValueRef new_origin = 0;
    AXValueRef new_size = 0;

    // Calculate the new window size

    CGRect bounds = CGDisplayBounds(CGMainDisplayID());

    if (keycode == kLeftKey)
    {
        bounds.size.width /= 2;
    }
    else if (keycode == kRightKey)
    {
        bounds.origin.x = bounds.size.width / 2;
        bounds.size.width /= 2;
    }

    // Find the process that owns the frontmost window

    windows = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly,
        kCGNullWindowID);

    if (!windows)
    {
        fprintf(stderr, "Null window info\n");
        goto cleanup;
    }

    CFIndex windows_len = CFArrayGetCount(windows);
    if (!windows_len)
    {
        fprintf(stderr, "Window info array empty\n");
        goto cleanup;
    }

    pid_t pid = 0;

    for (CFIndex i = 0; !pid && i < windows_len; i++)
    {
        CFDictionaryRef window = (CFDictionaryRef)CFArrayGetValueAtIndex(
            windows, i);

        // Regular windows are at layer 0

        CFNumberRef layer_cf = (CFNumberRef)CFDictionaryGetValue(window,
            kCGWindowLayer);
        if (!layer_cf)
            continue;
        int layer = 0;
        if (!CFNumberGetValue(layer_cf, kCFNumberIntType, &layer))
            continue;
        if (layer)
            continue;

        CFNumberRef pid_cf = (CFNumberRef)CFDictionaryGetValue(window,
            kCGWindowOwnerPID);
        if (!CFNumberGetValue(pid_cf, kCFNumberIntType, &pid))
            continue;
    }

    CFRelease(windows);
    windows = 0;

    if (!pid)
    {
        fprintf(stderr, "Failed to find the owner of the frontmost window\n");
        goto cleanup;
    }

    // Adjust the window's position and size

    app = AXUIElementCreateApplication(pid);

    // Don't hang if the target app is unresponsive

    AXUIElementSetMessagingTimeout(app, 1.0);

    if (AXUIElementCopyAttributeValue(app, kAXFocusedWindowAttribute,
        (CFTypeRef *)&focused))
    {
        fprintf(stderr, "Failed to get focused window\n");
        goto cleanup;
    }

    new_origin = AXValueCreate(kAXValueCGPointType, &bounds.origin);
    if (!new_origin)
    {
        fprintf(stderr, "Failed to create new origin value\n");
        goto cleanup;
    }

    if (AXUIElementSetAttributeValue(focused, kAXPositionAttribute, new_origin))
    {
        fprintf(stderr, "Failed to set focused window's position\n");
        goto cleanup;
    }

    new_size = AXValueCreate(kAXValueCGSizeType, &bounds.size);
    if (!new_size)
    {
        fprintf(stderr, "Failed to create new size value\n");
        goto cleanup;
    }

    if (AXUIElementSetAttributeValue(focused, kAXSizeAttribute, new_size))
    {
        fprintf(stderr, "Failed to set focused window's size\n");
        goto cleanup;
    }

cleanup:

    if (new_origin)
        CFRelease(new_origin);

    if (new_size)
        CFRelease(new_size);

    if (windows)
        CFRelease(windows);

    if (focused)
        CFRelease(focused);

    if (app)
        CFRelease(app);
}

static CGEventRef
onKeypress(CGEventTapProxy proxy, CGEventType type, CGEventRef event,
    void *refcon)
{
    // macOS disables the tap on secure input or if a callback is slow

    if (type == kCGEventTapDisabledByTimeout ||
        type == kCGEventTapDisabledByUserInput)
    {
        fprintf(stderr, "Event tap disabled (%d), re-enabling\n", (int)type);
        if (g_tap)
            CGEventTapEnable(g_tap, true);
        return event;
    }

    // Are command and alt pressed? Skip if no

    CGEventFlags flags = CGEventGetFlags(event);
    if (!(flags & kCGEventFlagMaskCommand))
        return event;
    if (!(flags & kCGEventFlagMaskAlternate))
        return event;

    // Is this an arrow key? Skip if no

    CGKeyCode keycode = (CGKeyCode)CGEventGetIntegerValueField(event,
        kCGKeyboardEventKeycode);

    if (keycode != kLeftKey && keycode != kRightKey && keycode != kUpKey)
        return event;

    // Do nothing on keydown event, wait for keyup

    if (type == kCGEventKeyDown)
        return 0;

    // Window resizing can be slow and could cause the tap to time out, so run
    // it asynchronously

    dispatch_async(dispatch_get_main_queue(), ^{
        resizeFrontWindow(keycode);
    });

    return 0;
}

int
main(int argc, const char **argv)
{
    CFMachPortRef tap = 0;
    CFRunLoopSourceRef run_loop_source = 0;

    // Does this process have the Accessibility permission?

    if (!AXIsProcessTrusted())
    {
        fprintf(stderr, "Process is not authorized to use the accessibility "
            "API\n");
        goto cleanup;
    }

    // Does this process have the Input Monitoring permission?

    if (!CGPreflightListenEventAccess())
    {
        fprintf(stderr, "Process is not authorized to monitor input\n");
        goto cleanup;
    }

    // Watch for keypresses

    tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap,
        kCGEventTapOptionDefault, CGEventMaskBit(kCGEventKeyUp) |
        CGEventMaskBit(kCGEventKeyDown), onKeypress, 0);
    if (!tap)
    {
        fprintf(stderr, "Failed to create event tap\n");
        goto cleanup;
    }
    g_tap = tap;
    run_loop_source = CFMachPortCreateRunLoopSource(0, tap, 0);
    if (!run_loop_source)
    {
        fprintf(stderr, "Failed to create run loop source\n");
        goto cleanup;
    }
    CFRunLoopAddSource(CFRunLoopGetCurrent(), run_loop_source,
        kCFRunLoopCommonModes);
    CGEventTapEnable(tap, true);
    CFRunLoopRun();

cleanup:

    if (run_loop_source)
        CFRelease(run_loop_source);

    if (tap)
        CFRelease(tap);

    return 0;
}
