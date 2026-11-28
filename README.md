# patched-borg-c

Play Angband with the original C Borg, verified bug fixes, and a small set of
local Borg improvements. The Borg is built into Angband.

## Patch your Angband checkout

Download the **patch archive** and **SHA256SUMS** from the release you want.
Each release targets a specific official Angband commit. Use the commit listed
in its release notes or in `RELEASE.txt` inside the archive. The following
commands use [release 4.2.6-impact-v15](https://github.com/diegoami/patched-borg-c/releases/tag/4.2.6-impact-v15)
and assume both downloads are in `~/Downloads`. Use the published filename
shown on the release page.

```sh
# Run this line if you need an Angband clone.
git clone https://github.com/angband/angband.git
# Otherwise, set this to your existing Angband clone.
angband="$PWD/angband"

downloads="$HOME/Downloads"
archive=better-borg-c-4.2.6-impact-v15-patch.tar.gz
base=574b618c3bfec595f3503a58f8e488b1c4ae3a46
work=$(mktemp -d)

(cd "$downloads" && sha256sum --check --ignore-missing SHA256SUMS)
git -C "$angband" fetch https://github.com/angband/angband.git master
git -C "$angband" worktree add --detach "$work/angband" "$base"
tar -xzf "$downloads/$archive" -C "$work"
sh "$work/${archive%.tar.gz}/apply.sh" "$work/angband"
cd "$work/angband"
```

Proceed after the checksum and patch application succeed. The linked worktree
keeps the patched files separate from your current Angband branch and edits.
Use the exact base even if the release's installer accepts other revisions.

### Build and start on Linux

On Debian or Ubuntu, install the build and X11 packages, then run the following
from the patched worktree.

```sh
sudo apt install build-essential cmake libx11-dev xfonts-base
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSUPPORT_BORG=ON \
  -DSUPPORT_X11_FRONTEND=ON -DSC_INSTALL=ON \
  -DCMAKE_INSTALL_PREFIX="$HOME/games/patched-borg-c"
cmake --build build --parallel
cmake --install build
mkdir -p "$HOME/games/patched-borg-c/user"
"$HOME/games/patched-borg-c/angband" -duser="$HOME/games/patched-borg-c/user" -mx11
```

The final command keeps Borg settings and saves in a dedicated user directory.
For other front ends or platforms, see [Angband's compiling guide](docs/hacking/compiling.rst)
and keep `SUPPORT_BORG=ON` when building with CMake.

## Download a ready-to-run or source build

The [latest release](https://github.com/diegoami/patched-borg-c/releases/latest)
also includes an x86-64 Linux archive and a prepatched source archive. For the
Linux binary, extract the archive and run `./play.sh` inside it. For the source
archive, extract it and use the build commands above. See the
[release installation guide](docs/RELEASE-INSTALL.md) for platform requirements.

## Let the Borg play

1. Start a disposable character.
2. Press **Ctrl-Z**, dismiss the warnings with **Space**, and answer **y**.
3. Press **z** to activate the Borg. Press any key to stop it.
4. Press **Ctrl-X** to save and exit.

Edit `borg.txt` in the game's user directory to adjust Borg settings. See the
[Borg command reference](docs/hacking/borg.rst) for more controls.

Report problems with your release, platform and steps to reproduce in
[GitHub issues](https://github.com/diegoami/patched-borg-c/issues). For patch
development and native verification, see [DEVELOPER.md](DEVELOPER.md).
