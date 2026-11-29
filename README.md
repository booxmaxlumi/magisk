# Boox Frontbutton Wake

Magisk module: a long press of the front button (below the screen) wakes the Onyx Boox, also from standby. It needs
nothing but Magisk.

Checked on an Onyx Boox Max Lumi (Android 10, kernel 4.4, Magisk 26.4).

## Why

The driver of the button does not keep the device awake: after the key press it suspends again before the long press is
over. The module reads the button with `EPOLLWAKEUP`, holds a kernel wake lock while it is down and wakes the device
after 0.4 seconds with `input keyevent KEYCODE_WAKEUP`. Android still gets the button: a short press stays "back".

## Build

With `python3`, `gcc` and `libc6-dev` on an aarch64 Linux (for example a proot guest on the device), elsewhere with
`CC=aarch64-linux-gnu-gcc`:

    bash build.sh /sdcard/Download/boox-frontbutton-wake.zip

## Install

Magisk app, Modules, "Install from storage", then reboot. If the installer says "Please install Magisk v20.4+!", Magisk
lacks its additional setup (`/data/adb/magisk` is empty).

Remove: at the module in the Magisk app, then reboot.

## Check

As root:

    cat /data/adb/modules/boox-frontbutton-wake/boox-frontbutton-wake.log

For another button, the input device, key code and duration are in `module/service.sh` (`getevent -l` shows the code).

## Tests

    python3 -I -m unittest discover -s tests

## License

Copyright (C) 2026 Stephan Mikwauschk. GPL-3.0-or-later, see [LICENSE](LICENSE).

`module/META-INF/com/google/android/update-binary` is based on the module installer script of
[Magisk](https://github.com/topjohnwu/Magisk) (GPL-3.0-or-later).
