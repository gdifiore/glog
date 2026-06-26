# glog

A terminal UI for browsing git history. Two-pane layout: commit log on the left, diff on the right.

![alt text](screenshot.png)

## Features

- Browse commits with `j`/`k`, search live with `/`
- Tab between log and diff panes
- Yank commit hash (`y` in log) or diff lines (`y` in diff)
- Visual line selection in diff pane (`V` to start, `y` to yank range)
- Clipboard via OSC 52 (SSH-safe) with `xclip`/`xsel`/`wl-copy` fallback

## Build

Requires a C++20 compiler, CMake ≥ 3.20, and ncurses.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Usage

```sh
glog              # current directory
glog /path/to/repo
```

## Keybindings

| Key | Action |
|-----|--------|
| `j` / `k` | move down / up |
| `G` / `gg` | jump to bottom / top |
| `Ctrl-D` / `Ctrl-U` | half-page down / up |
| `Tab` | toggle focus between panes |
| `/` | search commits (live filter) |
| `ESC` | clear search |
| `y` | yank commit hash (log) or current line (diff) |
| `V` | start / cancel visual line selection (diff) |
| `q` | quit |
