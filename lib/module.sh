# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Helpers for modules:  . "$HOTROFI_LIB"
# Settings from config.toml as variables (TERMINAL, ROFI, ...: hotrofi_conf.py shell), made again when it changes.
_c=${XDG_CONFIG_HOME:-$HOME/.config}/hotrofi _s=${XDG_RUNTIME_DIR:-/run/user/$UID}/hotrofi
HOTROFI_CONF=$_c
if [[ ! -s $_s/settings.sh || $_c/config.toml -nt $_s/settings.sh || $HOTROFI_REPO/defaults/config.toml -nt $_s/settings.sh ||
      $HOTROFI_REPO/bin/hotrofi_conf.py -nt $_s/settings.sh || ! -e $_c/config.toml ]]; then
    mkdir -p "$_s"; "$HOTROFI_REPO/bin/hotrofi_conf.py" shell >"$_s/settings.$$" && mv "$_s/settings.$$" "$_s/settings.sh"
fi
. "$_s/settings.sh"
RETV=${ROFI_RETV:-0}     # 0 list, 1 row chosen, 2 typed text, 3 row deleted, 10.. Alt+1..
INFO=${ROFI_INFO-}       # the chosen row's hidden "info"

opt() { printf '\0%s\x1f%s\n' "$1" "$2"; }                  # opt prompt Windows
# row TEXT [ICON] [INFO] [META]: one row; META is searched but not shown
row() {
    local t=${1//$'\n'/ } i=${2-} info=${3-} meta=${4-}
    printf '%s\0icon\x1f%s' "$t" "${i:-application-x-executable}"
    [[ -n $info ]] && printf '\x1finfo\x1f%s' "$info"
    [[ -n $meta ]] && printf '\x1fmeta\x1f%s' "$meta"
    printf '\n'
}
say() { printf '%s\0nonselectable\x1ftrue\x1ficon\x1fdialog-information\n' "$1"; }
# Start something and let rofi close; in a scope of its own, not in hotrofid's service
bg() {
    if [[ -d /run/systemd/system ]]; then setsid -f systemd-run --user --scope --quiet --collect --slice=app.slice -- "$@"
    else setsid -f "$@"; fi >/dev/null 2>&1 </dev/null
}
need() { command -v "$1" >/dev/null || { say "$1 is not installed"; exit 0; }; }

# each_module FUNCTION: calls it for every module that is not hidden or disabled, with
# $name, $file, $desc, $icon and $keyword set. Yours (~/.config/hotrofi/modules) before hotrofi's own.
each_module() {
    local file name desc icon keyword hidden line n d; local -A seen=()
    for d in "${DISABLED[@]}"; do seen[$d]=1; done
    for file in "$_c"/modules/* "$HOTROFI_REPO"/modules/*; do
        name=${file##*/}
        [[ -x $file && -f $file && -z ${seen[$name]-} ]] || continue
        seen[$name]=1 desc='' icon='' keyword='' hidden='' n=0
        while (( n++ < 20 )) && IFS= read -r line; do
            case $line in '# DESC: '*) desc=${line#*: } ;; '# ICON: '*) icon=${line#*: } ;; '# KEY: '*) keyword=${line#*: } ;; '# HIDDEN'*) hidden=1 ;; esac
        done <"$file"
        keyword=${KEYWORDS[$name]-$keyword}
        [[ -n $hidden ]] || "$1"
    done
}
