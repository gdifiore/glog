#include "glog/ui.hpp"

#include <ncurses.h>
#include <string>

namespace glog
{

void draw_status_bar(WINDOW *win, const AppState &state)
{
    int h, w;
    getmaxyx(win, h, w);
    (void)h;

    werase(win);
    wattron(win, COLOR_PAIR(CP_STATUS));

    // Search mode: show live query.
    if (state.search.active) {
        std::string bar = " /" + state.search.query + "_";
        mvwprintw(win, 0, 0, "%-*s", w, bar.c_str());
        wattroff(win, COLOR_PAIR(CP_STATUS));
        return;
    }

    const auto &commits = visible_commits(state);
    int n   = static_cast<int>(commits.size());
    int sel = n > 0 ? state.log.selected + 1 : 0;

    std::string pos  = std::to_string(sel) + "/" + std::to_string(n);
    std::string mode = (state.focus == Focus::Log)
        ? "  j/k move  Tab focus-diff  / search  y yank-hash  q quit"
        : "  j/k scroll  Tab focus-log  y yank-diff  q quit";

    std::string left = " glog  " + pos;
    int pad = w - static_cast<int>(left.size()) - static_cast<int>(mode.size());
    if (pad < 1) pad = 1;

    std::string bar = left + std::string(pad, ' ') + mode;
    if (static_cast<int>(bar.size()) > w)
        bar = bar.substr(0, w);

    mvwprintw(win, 0, 0, "%-*s", w, bar.c_str());
    wattroff(win, COLOR_PAIR(CP_STATUS));
}

} // namespace glog
