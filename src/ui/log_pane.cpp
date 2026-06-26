#include "glog/ui.hpp"
#include "glog/util.hpp"

#include <ncurses.h>
#include <string>

namespace glog
{

void draw_log_pane(WINDOW *win, const AppState &state)
{
    int h, w;
    getmaxyx(win, h, w);
    werase(win);

    const bool focused = (state.focus == Focus::Log);

    // Title row
    wattron(win, A_BOLD | A_REVERSE);
    std::string title = focused ? " commits [*]" : " commits";
    mvwprintw(win, 0, 0, "%-*s", w, title.c_str());
    wattroff(win, A_BOLD | A_REVERSE);

    const auto &commits = visible_commits(state);
    int visible = h - 1; // rows below title

    for (int i = 0; i < visible; ++i) {
        int idx = state.log.scroll + i;
        if (idx >= static_cast<int>(commits.size()))
            break;

        const auto &c = commits[idx];
        bool selected = (idx == state.log.selected);

        if (selected)
            wattron(win, COLOR_PAIR(CP_SELECTED));

        // Layout: 8-char short hash, space, 10-char date, space, subject
        std::string hash8 = c.hash.size() >= 8 ? c.hash.substr(0, 8) : c.hash;

        int subject_w = w - 8 - 1 - 10 - 1;
        if (subject_w < 2) subject_w = 2;

        std::string subject = c.subject;
        size_t byte_limit = utf8_cols_to_bytes(subject, subject_w - 1);
        if (subject.size() > byte_limit)
            subject = subject.substr(0, byte_limit) + "~";

        // No trailing space padding — avoids polluting terminal rows with
        // spaces that bleed into mouse selections of the diff pane.
        mvwprintw(win, i + 1, 0, "%-8s %-10s %s",
                  hash8.c_str(), c.date.c_str(), subject.c_str());

        // Extend the selection highlight to end-of-line without writing spaces.
        if (selected) {
            wclrtoeol(win);
            wattroff(win, COLOR_PAIR(CP_SELECTED));
        }
    }
}

} // namespace glog
