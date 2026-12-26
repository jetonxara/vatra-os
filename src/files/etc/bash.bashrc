[ -z "$PS1" ] && return
HISTCONTROL=ignoreboth:erasedups HISTSIZE=20000 HISTFILESIZE=40000; shopt -s histappend checkwinsize autocd globstar
eval "$(dircolors -b 2>/dev/null)"
alias ls='ls --color=auto -h' ll='ls -l --color=auto -h' grep='grep --color=auto' ..='cd ..'
# The number is the generation of the system you are in
__g() { local e=$?; [ $e -ne 0 ] && printf '\[\e[31m\]%s ' $e; }
# In a project of git: the branch, and a star when something is not committed. Found without starting git, which can be slow
__b() { local d=$PWD h; while [ -n "$d" ] && [ ! -e "$d/.git" ]; do d=${d%/*}; done; [ -f "$d/.git/HEAD" ] || return; read -r h < "$d/.git/HEAD"; h=${h#ref: refs/heads/}; printf '\[\e[0;36m\]%s ' "${h:0:30}"; }
PROMPT_COMMAND='PS1="$(__g)\[\e[0;2m\]$(cat /run/orbit/generation 2>/dev/null) \[\e[0;1m\]\w $(__b)\[\e[33m\]›\[\e[0m\] "; history -a'
# A command that is not here: say where it could come from, and never run anything by itself
command_not_found_handle() { printf '%s is not here.\n  orb find %s   looks for a program\n  ask what is %s   asks the assistant\n' "$1" "$1" "$1" >&2; return 127; }
_orb() { local w=${COMP_WORDS[COMP_CWORD]}; if [ $COMP_CWORD -eq 1 ]; then COMPREPLY=($(compgen -W "list info find add remove update updates upgrade available history diff back use check clean disks install system renew set put unput services start stop restart enable disable log off restart-machine help" -- "$w")); elif [ "${COMP_WORDS[1]}" = remove ]; then COMPREPLY=($(compgen -W "$(ls /run/orbit/live 2>/dev/null)" -- "$w")); elif [[ "${COMP_WORDS[1]}" =~ ^(start|stop|restart|enable|disable|log)$ ]]; then COMPREPLY=($(compgen -W "$(orb services 2>/dev/null | cut -d' ' -f1)" -- "$w")); elif [[ "${COMP_WORDS[1]}" =~ ^(add|info)$ ]] && [ ${#w} -gt 1 ]; then COMPREPLY=($(cut -f1 /run/orbit/data/orbit/archive/names 2>/dev/null | grep "^$w" | head -60)); fi; }
complete -F _orb orb; complete -cf sudo
# Ctrl R and Ctrl T with a list that narrows while you type. The arrows look for lines that begin the same
if command -v fzf >/dev/null; then export FZF_DEFAULT_OPTS="--height=45% --reverse --info=hidden --color=16,pointer:3,prompt:3,hl:3,hl+:3"; command -v rg >/dev/null && export FZF_DEFAULT_COMMAND='rg --files --hidden -g "!.git" 2>/dev/null'
	__h() { local l; l=$(HISTTIMEFORMAT= history | sed 's/^ *[0-9]* *//' | tac | awk '!s[$0]++' | fzf --scheme=history --query="$READLINE_LINE" --prompt="earlier › ") && { READLINE_LINE=$l; READLINE_POINT=${#l}; }; }
	__f() { local l; l=$(fzf --prompt="file › ") && { l=$(printf '%q ' "$l"); READLINE_LINE=${READLINE_LINE:0:READLINE_POINT}$l${READLINE_LINE:READLINE_POINT}; READLINE_POINT=$((READLINE_POINT + ${#l})); }; }
	bind -x '"\C-r": __h' 2>/dev/null; bind -x '"\C-t": __f' 2>/dev/null; fi
bind '"\e[A": history-search-backward' '"\e[B": history-search-forward' 2>/dev/null; bind 'set completion-ignore-case on' 2>/dev/null; bind 'set show-all-if-ambiguous on' 2>/dev/null; bind 'set colored-stats on' 2>/dev/null
mkcd() { mkdir -p -- "$1" && cd -- "$1"; }
