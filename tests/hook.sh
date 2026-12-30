#!/usr/bin/env bash
# Checks the pacman hook for real: installs it, reinstalls hyprland and expects
# a rebuilt plugin. Changes the system, so it only runs as root in a throwaway
# Arch container (CI, or docker) with base-devel, cmake and hyprland installed.
set -euo pipefail

[[ $EUID == 0 && ( -e /.dockerenv || -n "${CI:-}" ) ]] || { echo "run this as root in a throwaway container"; exit 1; }

# A space in the path, to check the quoting in the hook.
home="/home/hook test"
useradd -m -d "$home" hooktest
echo "hooktest ALL=(ALL) NOPASSWD: ALL" >/etc/sudoers.d/hooktest
cp -r "$(dirname "$0")/.." "$home/repo"
rm -rf "$home/repo/build"
chown -R hooktest: "$home/repo"
as_user() { runuser -u hooktest -- env "HOME=$home" "$@"; }
so="$home/.local/lib/hyprland-plugins/hypr-custom-splash.so"
hook=/etc/pacman.d/hooks/hypr-custom-splash.hook

as_user make -C "$home/repo" install-hook
cat "$hook"

echo stale >"$so"
pacman -S --noconfirm hyprland
nm -D --defined-only "$so" | grep -qw pluginInit || { echo "FAIL  hook did not rebuild the plugin"; exit 1; }
[[ "$(stat -c %U "$so")" == hooktest ]] || { echo "FAIL  plugin is not owned by the user"; exit 1; }
echo "ok    hook rebuilt the plugin as the user"

# A failed build must leave the installed plugin alone.
before="$(sha256sum <"$so")"
echo "#error broken on purpose" >>"$home/repo/src/main.cpp"
if as_user make -C "$home/repo" rebuild >/dev/null 2>&1; then echo "FAIL  broken build reported success"; exit 1; fi
[[ "$(sha256sum <"$so")" == "$before" ]] || { echo "FAIL  failed build changed the installed plugin"; exit 1; }
echo "ok    failed build leaves the installed plugin alone"

as_user make -C "$home/repo" uninstall-hook
[[ ! -e "$hook" ]] || { echo "FAIL  hook still there after uninstall"; exit 1; }
echo "ok    uninstall-hook removes the hook"
