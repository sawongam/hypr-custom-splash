#!/usr/bin/env bash
# End-to-end check against the installed Hyprland. Starts a nested Hyprland
# (a window inside your current session) with a throwaway config, so your own
# session and config are never touched. Usage: make && tests/smoke.sh
set -uo pipefail

for tool in Hyprland hyprctl jq; do
    command -v "$tool" >/dev/null || { echo "$tool is needed but not installed"; exit 1; }
done

so="${1:-build/hypr-custom-splash.so}"
dir="$(mktemp -d)" || exit 1
pid=""
sig=""
cleanup() {
    # Never call hyprctl with an empty -i: it falls back to the session you are
    # sitting in, and this would close it.
    if [[ -n "$sig" ]]; then
        timeout 5 hyprctl -i "$sig" dispatch "hl.dsp.exit()" >/dev/null 2>&1
        sleep 1
    fi
    [[ -n "$pid" ]] && kill "$pid" 2>/dev/null
    rm -rf "$dir"
}
trap cleanup EXIT
cp "$so" "$dir/plugin.so" || exit 1 # a copy, so rebuilding while this runs is safe

config() { printf 'hl.plugin.load("%s")\n%s\n' "$dir/plugin.so" "$1" >"$dir/hyprland.lua"; }
# The form the README recommends: skipped while the plugin isn't loaded.
guarded='if hl.plugin.hypr_custom_splash then hl.config({ plugin = { hypr_custom_splash = { text = "from config {user}" } } }) end'
config "$guarded"

Hyprland --config "$dir/hyprland.lua" >"$dir/log" 2>&1 &
pid=$!
ready=0
for _ in $(seq 50); do
    sig="$(hyprctl instances -j 2>/dev/null | jq -r ".[] | select(.pid == $pid) | .instance")"
    [[ -n "$sig" ]] && timeout 5 hyprctl -i "$sig" splash >/dev/null 2>&1 && ready=1 && break
    sleep 0.2
done
((ready)) || { echo "nested Hyprland did not start. End of its log:"; tail -n 20 "$dir/log"; exit 1; }

h() { timeout 5 hyprctl -i "$sig" "$@"; }
fails=0
expect() { # expect <description> <wanted> <actual>
    if [[ "$3" == "$2" ]]; then echo "ok    $1"; else echo "FAIL  $1: wanted '$2', got '$3'"; fails=$((fails + 1)); fi
}
reload() { h reload >/dev/null; sleep 0.5; }
lua() { h repl "return hl.plugin.hypr_custom_splash.$1" | tr '\t' ' '; }

expect "loads from hyprland.lua" "1" "$(h plugin list | grep -c 'Plugin hypr-custom-splash')"
expect "config text with template" "from config $USER" "$(h splash)"
expect "no config errors" "" "$(h configerrors | tr -d '[:space:]')"

expect "set() returns true" "true" "$(lua 'set("runtime")')"
expect "set() shows text" "runtime" "$(h splash)"
expect "get() returns text" "runtime" "$(lua 'get()')"
expect "set(42) is refused" "nil set(text): text must be a string of 1 to 1024 bytes" "$(lua 'set(42)')"
expect "set('') is refused" "nil set(text): text must be a string of 1 to 1024 bytes" "$(lua 'set("")')"
expect "set(1025 bytes) is refused" "nil set(text): text must be a string of 1 to 1024 bytes" "$(lua 'set(string.rep("x", 1025))')"
expect "refused set() changes nothing" "runtime" "$(h splash)"
expect "escapes and unknown names" "{user} {nope}" "$(lua 'set("{{user}} {nope}")' >/dev/null; h splash)"
reload
expect "set() survives reload" "{user} {nope}" "$(h splash)"
expect "reset() returns true" "true" "$(lua 'reset()')"
expect "reset() brings config text back" "from config $USER" "$(h splash)"

config 'hl.config({ ["plugin.hypr_custom_splash.text"] = "dotted" })'
reload
expect "dotted config key" "dotted" "$(h splash)"

config 'hl.config({ plugin = { hypr_custom_splash = { text = string.rep("y", 2000) } } })'
reload
expect "too long config text is a config error" "1" "$(h configerrors | grep -c 'longer than 1024 bytes')"
expect "too long config text is not shown" "0" "$(h splash | grep -c yyyy)"

config '-- no text'
reload
original="$(h splash)"
expect "no text: Hyprland's own splash" "0" "$(grep -c 'from config\|dotted' <<<"$original")"

h output create headless SMOKE-1 >/dev/null
lua 'set("hotplug")' >/dev/null
h eval 'hl.monitor({ output = "SMOKE-1", mode = "1280x720", position = "3000x0", scale = 2 })' >/dev/null
sleep 1
expect "kept after monitor hotplug and scale change" "hotplug" "$(h splash)"

h plugin unload "$dir/plugin.so" >/dev/null
expect "unload restores Hyprland's splash" "$original" "$(h splash)"
expect "unload removes the Lua functions" "nil" "$(h repl 'return type(hl.plugin.hypr_custom_splash) == "table" or nil')"

config "$guarded"
reload
expect "guarded config: no error without the plugin" "0 " "$(h plugin list | grep -c 'Plugin hypr-custom-splash') $(h configerrors | tr -d '[:space:]')"
config '-- no text'
reload

cycles_ok=0
for i in $(seq 10); do
    h plugin load "$dir/plugin.so" >/dev/null
    lua "set('cycle $i {time}')" >/dev/null
    [[ "$(h splash)" == "cycle $i "* ]] && h plugin unload "$dir/plugin.so" >/dev/null && [[ "$(h splash)" == "$original" ]] && cycles_ok=$((cycles_ok + 1))
done
expect "10 load/unload cycles" "10" "$cycles_ok"
expect ".so is unmapped after unload" "0" "$(grep -c "$dir/plugin.so" "/proc/$pid/maps")"

echo
((fails == 0)) && echo "all checks passed (Hyprland $(h version | head -1 | cut -d' ' -f2))" || echo "$fails check(s) failed"
exit $((fails > 0))
