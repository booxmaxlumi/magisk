# Magisk modules for the Onyx Boox Max Lumi

| Module | What it does |
|---|---|
| [boox-frontbutton-wake](boox-frontbutton-wake/) | A long press of the front button wakes the device, also from standby |

Each module lives in a directory of its own, added with `git subtree`, with its own README, build script and tests.
Build one, for example:

    bash boox-frontbutton-wake/build.sh /sdcard/Download/boox-frontbutton-wake.zip

Add a module from a repository of its own, and bring its later changes in:

    git subtree add --prefix=<name> <repository> <branch>
    git subtree pull --prefix=<name> <repository> <branch>

## License

Copyright (C) 2026 Stephan Mikwauschk. GPL-3.0-or-later, see [LICENSE](LICENSE); each module directory carries its own
copy and names the parts that come from elsewhere.
