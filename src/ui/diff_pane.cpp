#include "glog/ui.hpp"
#include "glog/util.hpp"

#include <ncurses.h>
#include <string>

namespace glog
{

namespace
{

int diff_line_attr(const std::string &line)
{
    if (line.size() >= 3 && line.substr(0, 3) == "---") return COLOR_PAIR(CP_FILE);
    if (line.size() >= 3 && line.substr(0, 3) == "+++") return COLOR_PAIR(CP_FILE);
    if (!line.empty() && line[0] == '+')                 return COLOR_PAIR(CP_ADD);
    if (!line.empty() && line[0] == '-')                 return COLOR_PAIR(CP_DEL);
    if (line.size() >= 2 && line.substr(0, 2) == "@@")  return COLOR_PAIR(CP_HUNK);
    if (line.size() >= 4 && line.substr(0, 4) == "diff") return COLOR_PAIR(CP_FILE);
    if (line.size() >= 5 && line.substr(0, 5) == "index") return COLOR_PAIR(CP_FILE);
    return 0;
}

} // namespace

void draw_diff_pane(WINDOW *win, const AppState &state)
{
    int h, w;
    getmaxyx(win, h, w);
    werase(win);

    const bool focused = (state.focus == Focus::Diff);

    // Title row: short hash + subject of selected commit
    std::string title;
    const auto &commits = visible_commits(state);
    if (!commits.empty() && state.log.selected < static_cast<int>(commits.size())) {
        const auto &c = commits[state.log.selected];
        std::string hash8 = c.hash.size() >= 8 ? c.hash.substr(0, 8) : c.hash;
        title = (focused ? " [*] " : " ") + hash8 + "  " + c.subject;
    } else {
        title = focused ? " diff [*]" : " diff";
    }
    if (static_cast<int>(title.size()) > w)
        title = title.substr(0, w - 1) + "~";

    wattron(win, A_BOLD | A_REVERSE);
    mvwprintw(win, 0, 0, "%-*s", w, title.c_str());
    wattroff(win, A_BOLD | A_REVERSE);

    const auto &lines   = state.diff_lines;
    const int   visible = h - 1;
    const int   scroll  = state.diff.scroll;
    const int   cursor  = state.diff.cursor;

    int sel_lo = -1, sel_hi = -1;
    if (focused && state.diff.visual_start.has_value()) {
        auto [lo, hi] = state.diff.visual_range();
        sel_lo = lo;
        sel_hi = hi;
    }

    for (int i = 0; i < visible; ++i) {
        int idx = scroll + i;
        if (idx >= static_cast<int>(lines.size()))
            break;

        const auto &line = lines[idx];

        // Truncate to window width (column-aware) to avoid ncurses wrapping artifacts.
        std::string display = line;
        size_t byte_limit = utf8_cols_to_bytes(display, w - 1);
        if (display.size() > byte_limit)
            display = display.substr(0, byte_limit);

        bool is_cursor   = focused && (idx == cursor);
        bool is_selected = (sel_lo >= 0 && idx >= sel_lo && idx <= sel_hi);

        if (is_selected || is_cursor) {
            wattron(win, A_REVERSE);
            mvwprintw(win, i + 1, 0, "%-*s", w, display.c_str());
            wattroff(win, A_REVERSE);
        } else {
            int attr = diff_line_attr(line);
            if (attr) wattron(win, attr);
            mvwprintw(win, i + 1, 0, "%s", display.c_str());
            if (attr) wattroff(win, attr);
        }
    }
}

} // namespace glog
