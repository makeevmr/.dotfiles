#!/usr/bin/env bash
set -euo pipefail

# Build a fixed upstream revision so fresh installations use the same palette.
repository=https://github.com/Fausto-Korpsvart/Tokyonight-GTK-Theme.git
revision=6c340e058e84c1975a038a8e5d1e384477225dc0
theme_dir="${XDG_DATA_HOME:-$HOME/.local/share}/themes/Tokyonight-Dark"
gtk4_dir="${XDG_CONFIG_HOME:-$HOME/.config}/gtk-4.0"

for dependency in git sassc; do
    if ! command -v "$dependency" >/dev/null; then
        printf 'Missing dependency: %s\n' "$dependency" >&2
        exit 1
    fi
done

build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
git init -q "$build_dir/source"
git -C "$build_dir/source" remote add origin "$repository"
git -C "$build_dir/source" sparse-checkout set themes
git -C "$build_dir/source" fetch -q --depth 1 --filter=blob:none origin "$revision"
git -C "$build_dir/source" checkout -q --detach FETCH_HEAD

# Build in a temporary directory; install only the GTK parts needed by Sway.
bash "$build_dir/source/themes/install.sh" \
    --dest "$build_dir/themes" --color dark --theme default --size standard
mkdir -p "$theme_dir" "$gtk4_dir"
for component in gtk-2.0 gtk-3.0 gtk-4.0 index.theme; do
    cp -a "$build_dir/themes/Tokyonight-Dark/$component" "$theme_dir/"
done
cp "$build_dir/source/LICENSE" "$theme_dir/LICENSE"

# Upstream includes one GTK 4-only declaration in its GTK 3 stylesheet.
sed -i '/^[[:space:]]*border-spacing:/d' "$theme_dir/gtk-3.0/gtk.css" \
    "$theme_dir/gtk-3.0/gtk-dark.css"

# Keep the accent chooser compatible with GTK 4.14 (before CSS variables).
sed -i '
    s/background: var(--accent-bg-color);/background: @accent_bg_color;/
    /--accent-color: oklab(/,/);/d
    s/--accent-bg-color: var(--accent-blue);/background-color: #7aa2f7;/
    s/--accent-bg-color: var(--accent-teal);/background-color: #1abc9c;/
    s/--accent-bg-color: var(--accent-green);/background-color: #9ece6a;/
    s/--accent-bg-color: var(--accent-yellow);/background-color: #e0af68;/
    s/--accent-bg-color: var(--accent-orange);/background-color: #ff9e64;/
    s/--accent-bg-color: var(--accent-red);/background-color: #f7768e;/
    s/--accent-bg-color: var(--accent-pink);/background-color: #ff007c;/
    s/--accent-bg-color: var(--accent-purple);/background-color: #bb9af7;/
    s/--accent-bg-color: var(--accent-slate);/background-color: #737aa2;/
' "$theme_dir/gtk-4.0/gtk.css" "$theme_dir/gtk-4.0/gtk-dark.css"

# Libadwaita reads the user CSS directly. Preserve any previous custom styles.
backup_suffix="before-tokyonight-$(date +%Y%m%d-%H%M%S)"
for component in assets gtk.css gtk-dark.css; do
    target="$theme_dir/gtk-4.0/$component"
    link="$gtk4_dir/$component"
    if [[ -L "$link" && "$(readlink "$link")" == "$target" ]]; then
        continue
    fi
    if [[ -e "$link" || -L "$link" ]]; then
        mv "$link" "$link.$backup_suffix"
    fi
    ln -s "$target" "$link"
done
