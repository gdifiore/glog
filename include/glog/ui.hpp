#pragma once

#include "glog/state.hpp"

#include <ncurses.h>

namespace glog
{

// Color pair IDs — registered in init_curses().
enum ColorPair : int {
    CP_SELECTED = 1,
    CP_ADD      = 2,  // diff +
    CP_DEL      = 3,  // diff -
    CP_HUNK     = 4,  // @@ hunk header
    CP_FILE     = 5,  // diff/index/---/+++ header lines
    CP_STATUS   = 6,  // status bar
};

struct Windows {
    WINDOW *log    = nullptr;
    WINDOW *diff   = nullptr;
    WINDOW *status = nullptr;
};

void    init_curses();
void    teardown_curses();
Windows create_windows();
void    resize_windows(Windows &wins);

void draw_log_pane  (WINDOW *win, const AppState &state);
void draw_diff_pane (WINDOW *win, const AppState &state);
void draw_status_bar(WINDOW *win, const AppState &state);

void draw_all(const Windows &wins, const AppState &state);

} // namespace glog
