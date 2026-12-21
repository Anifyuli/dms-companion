# Bash completion for dms-companion.

_dms_companion() {
    local cur cmd

    COMPREPLY=()
    cur="${COMP_WORDS[COMP_CWORD]}"

    if [ "$COMP_CWORD" -eq 1 ]; then
        COMPREPLY=( $(compgen -W \
            'workspace flatpak-icons papirus-icons libreoffice-icons bluetooth kitty kvantum greeter panel shell --help' -- "$cur") )
        return 0
    fi

    cmd="${COMP_WORDS[1]}"
    case "$cmd" in
        workspace)
            COMPREPLY=( $(compgen -W 'next prev' -- "$cur") )
            ;;
        flatpak-icons)
            COMPREPLY=( $(compgen -W 'apply daemon' -- "$cur") )
            ;;
        papirus-icons)
            COMPREPLY=( $(compgen -W 'apply daemon' -- "$cur") )
            ;;
        libreoffice-icons)
            COMPREPLY=( $(compgen -W 'apply list daemon' -- "$cur") )
            ;;
        bluetooth)
            COMPREPLY=( $(compgen -W 'apply-saved toggle daemon root-fix' -- "$cur") )
            ;;
        kitty)
            COMPREPLY=( $(compgen -W 'apply daemon' -- "$cur") )
            ;;
        kvantum)
            COMPREPLY=( $(compgen -W 'apply daemon' -- "$cur") )
            ;;
        greeter)
            COMPREPLY=( $(compgen -W 'sync daemon' -- "$cur") )
            ;;
        panel)
            COMPREPLY=( $(compgen -W 'status reload enable disable fullscreen delay target reveal-corners reveal-corner-size reveal-ignore suppress' -- "$cur") )
            ;;
        shell)
            COMPREPLY=( $(compgen -W 'status apply restore' -- "$cur") )
            ;;
    esac
    return 0
}

complete -F _dms_companion dms-companion
