#!/bin/sh
. /usr/helperboard/qt_env.sh

/root/set_lcd_backlight_max.sh loop >/tmp/backlight_qt.log 2>&1 &
/root/set_lcd_backlight_max.sh

if [ -e /dev/tty1 ]; then
    setterm -cursor off -blank 0 -powerdown 0 >/dev/tty1 2>/dev/null || true
    printf '\033[2J\033[H' >/dev/tty1 2>/dev/null || true
fi

BOOTLOGO=/root/Pulmonary/bin/bootlogo_1280x800_bgra.raw
if [ -e /dev/fb0 ] && [ -f "$BOOTLOGO" ]; then
    # This board exposes fb0 as 1280x800x32 with virtual height 1600.
    # Fill both framebuffer pages so the boot logo is complete regardless of yoffset.
    dd if=/dev/zero of=/dev/fb0 bs=4096 count=2000 2>/dev/null || true
    cat "$BOOTLOGO" "$BOOTLOGO" > /dev/fb0 2>/dev/null || cat "$BOOTLOGO" > /dev/fb0 2>/dev/null || true
    /root/set_lcd_backlight_max.sh
fi

cd /root/Pulmonary/bin
exec ./Pulmonary > /tmp/pulmonary.log 2>&1
