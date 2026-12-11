# Path to your Oh My Zsh installation.
export ZSH="$HOME/.oh-my-zsh"

ZSH_THEME="gallois"

# Add wisely, as too many plugins slow down shell startup.
plugins=(
    git
    zsh-syntax-highlighting
    zsh-autosuggestions
)

# Keep automatic updates off the prompt's critical path.
zstyle ':omz:update' mode background-alpha
source "$ZSH/oh-my-zsh.sh"
source "${${(%):-%N}:A:h}/gallois-fast.zsh"

# Tokyo Night accents for shell plugins; the Gallois prompt uses Alacritty ANSI colors.
ZSH_AUTOSUGGEST_HIGHLIGHT_STYLE="fg=#565f89"
ZSH_HIGHLIGHT_STYLES[comment]="fg=#565f89"
ZSH_HIGHLIGHT_STYLES[unknown-token]="fg=#f7768e"
ZSH_HIGHLIGHT_STYLES[reserved-word]="fg=#bb9af7"
ZSH_HIGHLIGHT_STYLES[command]="fg=#7dcfff"
ZSH_HIGHLIGHT_STYLES[builtin]="fg=#7aa2f7"
ZSH_HIGHLIGHT_STYLES[alias]="fg=#7dcfff"
ZSH_HIGHLIGHT_STYLES[path]="fg=#9ece6a,underline"
ZSH_HIGHLIGHT_STYLES[single-quoted-argument]="fg=#9ece6a"
ZSH_HIGHLIGHT_STYLES[double-quoted-argument]="fg=#9ece6a"

# Aliases
alias set_keybright='sudo brightnessctl -d tpacpi::kbd_backlight set'

# Keep Codex output in tmux scrollback for prefix + [ and copy-mode search.
codex() {
    if [[ -n "$TMUX" ]]; then
        command codex --no-alt-screen "$@"
    else
        command codex "$@"
    fi
}

export NVM_DIR="$HOME/.nvm"
if [[ -s "$NVM_DIR/nvm.sh" ]]; then
    # Nested terminals already inherit the selected Node version. Re-running
    # `nvm use` checks npm configuration and rewrites an unchanged PATH.
    if [[ -n "$NVM_BIN" && -x "$NVM_BIN/node" && "${commands[node]-}" == "$NVM_BIN/node" ]]; then
        source "$NVM_DIR/nvm.sh" --no-use
    else
        source "$NVM_DIR/nvm.sh"
    fi
fi
[ -s "$NVM_DIR/bash_completion" ] && \. "$NVM_DIR/bash_completion"  # This loads nvm bash_completion

export EDITOR="/snap/bin/nvim"

eval $(skotty ssh env)

if command -v arc >/dev/null 2>&1 &&
   command -v mountpoint >/dev/null 2>&1 &&
   ! mountpoint -q "$HOME/arcadia"; then
    (cd "$HOME" && arc mount arcadia)
fi
