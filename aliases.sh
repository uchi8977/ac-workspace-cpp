procon_open() {
    cd ~/projects/procon || return
    nvim -p src/{a,b,c,d,e,f,g}.cpp \
        -c '0tabnew' \
        -c 'terminal' \
        -c 'tabnext 2'
}

procon_run() (
    if [[ $# != 1 || ${1-} != [a-g] ]]; then
        printf 'Usage: g <a-g>\n' >&2
        return 2
    fi

    local problem=$1
    local executable="./build/${problem}-debug"
    make -s "build/${problem}-debug" || return

    export ASAN_OPTIONS="color=always${ASAN_OPTIONS:+:$ASAN_OPTIONS}"
    export UBSAN_OPTIONS="color=always${UBSAN_OPTIONS:+:$UBSAN_OPTIONS}"

    if [[ -t 2 ]]; then
        {
            "$executable" 2>&1 >&3 | sed -u -E $'/^Error: /,/^$/ s/.+/\033[1;31m&\033[0m/' >&2
            return "${PIPESTATUS[0]}"
        } 3>&1
    fi

    "$executable"
)

sub() {
    if [[ $# != 1 || ${1-} != [a-g] ]]; then
        printf 'Usage: sub <a-g>\n' >&2
        return 2
    fi

    local -a include_flags=()
    local flag
    while IFS= read -r flag || [[ -n $flag ]]; do
        [[ $flag == -I* ]] || continue
        include_flags+=("$flag")
    done < compile_flags.txt || return

    local encoded
    encoded=$(
        set -o pipefail
        oj-bundle "${include_flags[@]}" "src/$1.cpp" \
            2> >(sed -E '/^(INFO|DEBUG):onlinejudge_verify\./d' >&2) |
            base64 -w 0
    ) || return

    printf '\033]52;c;%s\aClipboard copy requested\n' "$encoded"
}

alias init='(
    for target in src/{a..g}.cpp; do
        cp -- template.cpp "$target" || exit 1
    done
)'

alias procon=procon_open
alias g=procon_run
