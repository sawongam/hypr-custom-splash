#!/usr/bin/env bash
# Pacman hook that rebuilds the plugin after every Hyprland update.
# Usage: scripts/pacman-hook.sh print|install|uninstall [prefix]
# "print" only shows the hook. Run it through `make install-hook`.
set -euo pipefail

hook=/etc/pacman.d/hooks/hypr-custom-splash.hook
repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
prefix="${2:-$HOME/.local}"
user="$(id -un)"

die() { echo "$*" >&2; exit 1; }

render() {
    [[ "$prefix" == /* ]] || die "PREFIX must be an absolute path, not '$prefix'"
    # These would need escaping in the hook's Exec line.
    [[ "$repo$prefix$HOME" != *[\"\'\\\$]* ]] || die "can't write a hook for a path with quotes, \\ or \$ in it"
    cat <<HOOK
# Written by \`make install-hook\` in $repo
# Remove it with \`make uninstall-hook\`.
[Trigger]
Operation = Install
Operation = Upgrade
Type = Package
Target = hyprland
Target = hyprland-git

[Action]
Description = Rebuilding hypr-custom-splash for the new Hyprland...
When = PostTransaction
Exec = /usr/bin/runuser -u $user -- /usr/bin/env "HOME=$HOME" /usr/bin/make --no-print-directory -C "$repo" rebuild "PREFIX=$prefix"
HOOK
}

case "${1:-}" in
print) render ;;
install)
    command -v pacman >/dev/null || die "this needs pacman. On other distros, run 'make rebuild' after each Hyprland update."
    ((EUID != 0)) || die "run this as your normal user, not with sudo: the hook builds the plugin as you"
    tmp="$(mktemp)"
    trap 'rm -f "$tmp"' EXIT
    render >"$tmp"
    echo "Installing $hook (needs sudo)"
    sudo install -Dm644 "$tmp" "$hook"
    echo "Done. The plugin is now rebuilt whenever pacman updates Hyprland."
    echo "Keep $repo where it is. If you move it, run 'make install-hook' again."
    ;;
uninstall)
    [[ -e "$hook" ]] || { echo "$hook is not installed"; exit 0; }
    echo "Removing $hook (needs sudo)"
    sudo rm -f "$hook"
    ;;
*) die "usage: $0 print|install|uninstall [prefix]" ;;
esac
