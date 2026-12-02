#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
bash_file="$root/completions/dms-companion.bash"
zsh_file="$root/completions/_dms-companion"
fish_file="$root/completions/dms-companion.fish"

for file in "$bash_file" "$zsh_file" "$fish_file"; do
    if [ ! -s "$file" ]; then
        printf 'missing completion file: %s\n' "$file" >&2
        exit 1
    fi
done

check_contains() {
    file=$1
    text=$2
    if ! grep -q -F -- "$text" "$file"; then
        printf 'missing %s in %s\n' "$text" "$file" >&2
        exit 1
    fi
}

for command in workspace flatpak-icons papirus-icons libreoffice-icons bluetooth kitty kvantum panel; do
    check_contains "$bash_file" "$command"
    check_contains "$zsh_file" "$command"
    check_contains "$fish_file" "$command"
done

for action in next prev apply daemon list apply-saved toggle root-fix status reload enable disable fullscreen delay target; do
    check_contains "$bash_file" "$action"
    check_contains "$zsh_file" "$action"
    check_contains "$fish_file" "$action"
done

if command -v bash >/dev/null 2>&1; then
    bash -c '
        set -eu
        source "$1"

        complete -p dms-companion >/dev/null

        check_reply() {
            local expected=$1
            local found=no
            local item
            for item in "${COMPREPLY[@]}"; do
                if [ "$item" = "$expected" ]; then
                    found=yes
                    break
                fi
            done
            if [ "$found" != yes ]; then
                printf "bash completion missing %s\n" "$expected" >&2
                exit 1
            fi
        }

        COMP_WORDS=(dms-companion "")
        COMP_CWORD=1
        _dms_companion
        check_reply libreoffice-icons
        check_reply --help

        COMP_WORDS=(dms-companion libreoffice-icons "")
        COMP_CWORD=2
        _dms_companion
        check_reply list
        check_reply apply

        COMP_WORDS=(dms-companion bluetooth "")
        COMP_CWORD=2
        _dms_companion
        check_reply apply-saved
        check_reply root-fix

        COMP_WORDS=(dms-companion kitty "")
        COMP_CWORD=2
        _dms_companion
        check_reply apply
        check_reply daemon

        COMP_WORDS=(dms-companion kvantum "")
        COMP_CWORD=2
        _dms_companion
        check_reply apply
        check_reply daemon

        COMP_WORDS=(dms-companion papirus-icons "")
        COMP_CWORD=2
        _dms_companion
        check_reply apply
        check_reply daemon

        COMP_WORDS=(dms-companion panel "")
        COMP_CWORD=2
        _dms_companion
        check_reply status
        check_reply reload
        check_reply fullscreen
    ' sh "$bash_file"
fi

if command -v fish >/dev/null 2>&1; then
    fish -n "$fish_file"
fi

if command -v zsh >/dev/null 2>&1; then
    zsh -n "$zsh_file"
fi

printf 'completions test: OK\n'
