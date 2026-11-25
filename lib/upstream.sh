# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Is this checkout behind its upstream, and fast-forward it: for `hotrofi install [--ff]`.
# The same functions are in gmail-sync and gcalendar-sync (and, in Python, upstream.py in the owner's Python
# programs): change all copies together. Only the names differ (hotrofi runs from its checkout: "in use").
# Needs from the program: PROG, info, warn, die.

# check_upstream SRC — fetch and compare: UP is the upstream branch ('' when there is none to
# compare with, then UP_WHY), BEHIND and AHEAD count commits. It changes no files.
UP= UP_WHY= BEHIND=0 AHEAD=0
sgit() { env -u GIT_DIR -u GIT_WORK_TREE -u GIT_INDEX_FILE git -C "$1" "${@:2}"; }
check_upstream() {
    local src=$1 remote out
    if [[ $(sgit "$src" rev-parse --show-toplevel 2>/dev/null) != "$(readlink -f -- "$src")" ]]; then
        UP_WHY="$src is not a git repository"; return 0
    fi
    if ! UP=$(sgit "$src" rev-parse --abbrev-ref --symbolic-full-name '@{upstream}' 2>/dev/null); then
        UP= UP_WHY="the branch checked out in $src has no upstream"; return 0
    fi
    remote=$(sgit "$src" config "branch.$(sgit "$src" symbolic-ref --short HEAD).remote" || true)
    if [[ -n $remote && $remote != . ]] &&
       ! out=$(GIT_TERMINAL_PROMPT=0 timeout --foreground 30 env -u GIT_DIR -u GIT_WORK_TREE -u GIT_INDEX_FILE git -C "$src" fetch --quiet "$remote" 2>&1); then
        UP= UP_WHY="could not ask upstream: $(head -n 1 <<<"${out:-no answer in 30 s}")"; return 0
    fi
    read -r AHEAD BEHIND < <(sgit "$src" rev-list --left-right --count "HEAD...$UP")
}

# pull_ff SRC — fast-forward to UP. 1 = nothing to pull; dies when it is not possible.
pull_ff() {
    local src=$1 out
    [[ -n $UP ]] || die "install --ff: $UP_WHY; nothing was installed (without --ff the checkout is installed as it is)"
    (( BEHIND )) || { info "already up to date with $UP"; return 1; }
    if (( AHEAD )); then
        die "install --ff: $src has $AHEAD commit(s) of its own and lacks $BEHIND of $UP, so it cannot fast-forward. Solve it there (git rebase or git merge), then run install again; nothing was installed"
    fi
    if ! out=$(sgit "$src" merge --ff-only --quiet "$UP" 2>&1); then
        printf '%s\n' "$out" >&2
        die "install --ff: local changes in $src are in the way (see above). Commit, stash or undo them there, then run it again; nothing was installed"
    fi
    info "pulled $BEHIND commit(s) from $UP"
}

# upstream_hint SRC — after an install without --ff.
upstream_hint() {
    local src=$1 n
    n=$(sgit "$src" status --porcelain --untracked-files=no 2>/dev/null | wc -l) || n=0
    (( n == 0 )) || info "note: $src has $n file(s) with uncommitted changes; they are in use too"
    if [[ $UP_WHY == 'could not ask'* ]]; then warn "$UP_WHY"; fi
    [[ -n $UP ]] && (( BEHIND )) || return 0
    if (( AHEAD )); then
        warn "$UP has $BEHIND newer commit(s), but $src has $AHEAD of its own: solve it there (git rebase or git merge), then install again"
    else
        warn "$UP has $BEHIND newer commit(s), not in use yet:"
        sgit "$src" log --no-merges --format='  %s' -n 5 "HEAD..$UP" >&2
        warn "to pull and install them: $PROG install --ff"
    fi
}
