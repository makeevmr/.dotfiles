# Keep Gallois' prompt and timing display, using Zsh's clock instead of spawning
# Perl and tr several times around every command.
zmodload zsh/datetime

preexec() {
    last_run_time=$EPOCHREALTIME
}

duration() {
    local -F elapsed=$1
    local -i total=${elapsed%.*}
    local -i days=$(( total / 86400 )) hours=$(( total / 3600 % 24 ))
    local -i minutes=$(( total / 60 % 60 ))
    (( days > 0 )) && printf '%dd' "$days"
    (( hours > 0 )) && printf '%dh' "$hours"
    (( minutes > 0 )) && printf '%dm' "$minutes"
    if (( elapsed < 1 )); then
        printf '%dms' $(( elapsed * 1000 ))
    else
        printf '%.3fs' $(( elapsed % 60 ))
    fi
}

precmd() {
    local -a command_status=("${pipestatus[@]}")
    local info='' elapsed_color elapsed_text retval=''
    local -i code
    for code in "${command_status[@]}"; do
        if (( code != 0 )); then
            retval="[%{$fg[red]%}${(j: :)command_status}%{$fg[cyan]%}]"
            break
        fi
    done

    if [[ -n "$last_run_time" ]]; then
        local -F elapsed=$(( EPOCHREALTIME - last_run_time ))
        elapsed_text=$(duration "$elapsed")
        if (( elapsed > 120 )); then
            elapsed_color="%{$fg[magenta]%}"
        elif (( elapsed > 60 )); then
            elapsed_color="%{$fg[red]%}"
        elif (( elapsed > 10 )); then
            elapsed_color="%{$fg[yellow]%}"
        else
            elapsed_color="%{$fg[green]%}"
        fi
        info="%{$fg[cyan]%}[${elapsed_color}${elapsed_text}%{$fg[cyan]%}]${retval}"
        unset last_run_time
    fi

    if [[ -z "$info" && -n "$last_vcs_info" ]]; then
        custom_prompt="$last_vcs_info$base_prompt"
        return
    fi
    if (( ${+VCS_PROMPT} )); then
        last_vcs_info=$($VCS_PROMPT)
        info+=$last_vcs_info
    fi
    custom_prompt="$info$base_prompt"
}
