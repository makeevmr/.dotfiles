# Configuration files
Manage dotfiles with [stow](https://dev.to/crafts69guy/how-to-manage-your-dotfiles-like-a-pro-with-git-and-stow-3pg1)  

Clone project to home directory:
```bash
cd ~
git clone git@github.com:makeevmr/.dotfiles.git
```

## Program installation
Install programs with `./install.sh <program_name_1> <program_name_2> ...`

Available programs:
- alacritty
- nvim
- sway
- tmux
- zsh

Example: `./install.sh alacritty zsh`

## Colors

The configurations use Tokyo Night (Night variant). Alacritty and Neovim
intentionally keep their black backgrounds (`#000000`). Thunar uses VS Code's
Tokyo Night editor background (`#1a1b26`) and sidebar background (`#16161e`).

`./install.sh sway` also installs the
[Tokyo Night GTK theme](https://github.com/Fausto-Korpsvart/Tokyonight-GTK-Theme)
from a pinned revision and connects its GTK 4 styles for libadwaita applications.
To install only the theme, run `./sway/setup-tokyonight.sh` with `git`, `sassc`,
`gnome-themes-extra`, and `gtk2-engines-murrine` installed. Existing GTK 4 styles
are backed up beside their replacements with a `before-tokyonight-…` suffix.
