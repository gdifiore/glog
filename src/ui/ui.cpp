#include "glog/ui.hpp"

#include <clocale>
#include <ncurses.h>

namespace glog
{

void init_curses()
{
    std::setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    set_escdelay(25);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(CP_SELECTED, COLOR_BLACK,  COLOR_WHITE);
        init_pair(CP_ADD,      COLOR_GREEN,  -1);
        init_pair(CP_DEL,      COLOR_RED,    -1);
        init_pair(CP_HUNK,     COLOR_CYAN,   -1);
        init_pair(CP_FILE,     COLOR_YELLOW, -1);
        init_pair(CP_STATUS,   COLOR_BLACK,  COLOR_BLUE);
    }
}

void teardown_curses()
{
    endwin();
}

Windows create_windows()
{
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    int log_w  = cols / 3;
    int diff_w = cols - log_w - 1; // 1 col for divider
    int pane_h = rows - 1;         // 1 row for status bar

    Windows w;
    w.log    = newwin(pane_h, log_w,   0,         0);
    w.diff   = newwin(pane_h, diff_w,  0, log_w + 1);
    w.status = newwin(1,      cols,    rows - 1,  0);
    return w;
}

void resize_windows(Windows &wins)
{
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    int log_w  = cols / 3;
    int diff_w = cols - log_w - 1;
    int pane_h = rows - 1;

    wresize(wins.log,    pane_h, log_w);
    wresize(wins.diff,   pane_h, diff_w);
    wresize(wins.status, 1,      cols);

    mvwin(wins.diff,   0,         log_w + 1);
    mvwin(wins.status, rows - 1,  0);
}

void draw_all(const Windows &wins, const AppState &state)
{
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    // Vertical divider between panes.
    int log_w = cols / 3;
    for (int r = 0; r < rows - 1; ++r)
        mvaddch(r, log_w, ACS_VLINE);

    draw_log_pane  (wins.log,    state);
    draw_diff_pane (wins.diff,   state);
    draw_status_bar(wins.status, state);

    wnoutrefresh(stdscr);
    wnoutrefresh(wins.log);
    wnoutrefresh(wins.diff);
    wnoutrefresh(wins.status);
    doupdate();
}

} // namespace glog
