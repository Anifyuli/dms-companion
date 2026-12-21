# Fish completions for dms-companion.

complete -c dms-companion -f

complete -c dms-companion -n __fish_use_subcommand -a workspace -d 'Cycle Niri workspaces with wrap-around'
complete -c dms-companion -n __fish_use_subcommand -a flatpak-icons -d 'Apply or watch Flatpak icon themes'
complete -c dms-companion -n __fish_use_subcommand -a papirus-icons -d 'Apply or watch Papirus folder icon themes'
complete -c dms-companion -n __fish_use_subcommand -a libreoffice-icons -d 'Apply, list, or watch LibreOffice icons and theme'
complete -c dms-companion -n __fish_use_subcommand -a bluetooth -d 'Apply, toggle, watch, or fix Bluetooth power'
complete -c dms-companion -n __fish_use_subcommand -a kitty -d 'Apply or watch Kitty config reloads'
complete -c dms-companion -n __fish_use_subcommand -a kvantum -d 'Apply or watch Kvantum theme selection'
complete -c dms-companion -n __fish_use_subcommand -a greeter -d 'Sync dms-greeter theme slot'
complete -c dms-companion -n __fish_use_subcommand -a panel -d 'Inspect and apply panel autohide config'
complete -c dms-companion -n __fish_use_subcommand -a shell -d 'Manage the patched DMS shell overlay'
complete -c dms-companion -n __fish_use_subcommand -a '--help' -d 'Show command help'

complete -c dms-companion -n '__fish_seen_subcommand_from workspace' -a next -d 'Focus next workspace'
complete -c dms-companion -n '__fish_seen_subcommand_from workspace' -a prev -d 'Focus previous workspace'

complete -c dms-companion -n '__fish_seen_subcommand_from flatpak-icons' -a apply -d 'Apply icon theme now'
complete -c dms-companion -n '__fish_seen_subcommand_from flatpak-icons' -a daemon -d 'Watch DMS mode'

complete -c dms-companion -n '__fish_seen_subcommand_from papirus-icons' -a apply -d 'Rebuild Papirus folder themes now'
complete -c dms-companion -n '__fish_seen_subcommand_from papirus-icons' -a daemon -d 'Watch DMS palette and rebuild Papirus themes'

complete -c dms-companion -n '__fish_seen_subcommand_from libreoffice-icons' -a apply -d 'Apply configured icons and theme'
complete -c dms-companion -n '__fish_seen_subcommand_from libreoffice-icons' -a list -d 'List installed icon styles'
complete -c dms-companion -n '__fish_seen_subcommand_from libreoffice-icons' -a daemon -d 'Watch DMS mode'

complete -c dms-companion -n '__fish_seen_subcommand_from bluetooth' -a apply-saved -d 'Restore newest saved power'
complete -c dms-companion -n '__fish_seen_subcommand_from bluetooth' -a toggle -d 'Toggle and save power'
complete -c dms-companion -n '__fish_seen_subcommand_from bluetooth' -a daemon -d 'Watch adapter power'
complete -c dms-companion -n '__fish_seen_subcommand_from bluetooth' -a root-fix -d 'Apply one-time root fix'

complete -c dms-companion -n '__fish_seen_subcommand_from kitty' -a apply -d 'Refresh kitty.conf now'
complete -c dms-companion -n '__fish_seen_subcommand_from kitty' -a daemon -d 'Watch DMS colors and refresh kitty.conf'

complete -c dms-companion -n '__fish_seen_subcommand_from kvantum' -a apply -d 'Select Kvantum theme for current DMS mode'
complete -c dms-companion -n '__fish_seen_subcommand_from kvantum' -a daemon -d 'Watch DMS colors and switch Kvantum theme'
complete -c dms-companion -n '__fish_seen_subcommand_from greeter' -a sync -d 'Refresh greeter theme slot once'
complete -c dms-companion -n '__fish_seen_subcommand_from greeter' -a daemon -d 'Watch DMS theme files and resync'

complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a status -d 'Print panel config and DMS bar status'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a reload -d 'Re-apply saved panel config'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a enable -d 'Autohide in every condition'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a disable -d 'Disable autohide'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a fullscreen -d 'Autohide only on fullscreen'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a delay -d 'Set reveal delay'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a target -d 'Choose DMS bar'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a reveal-corners -d 'Restrict hover reveal to bar corners'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a reveal-corner-size -d 'Set corner reveal zone size'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a reveal-ignore -d 'App ids where the bar stays hidden'
complete -c dms-companion -n '__fish_seen_subcommand_from panel' -a suppress -d 'Manually hide the bar'
complete -c dms-companion -n '__fish_seen_subcommand_from shell' -a status -d 'Show patched-shell overlay state'
complete -c dms-companion -n '__fish_seen_subcommand_from shell' -a apply -d 'Rebuild the patched DMS shell overlay'
complete -c dms-companion -n '__fish_seen_subcommand_from shell' -a restore -d 'Revert patched files to upstream symlinks'
