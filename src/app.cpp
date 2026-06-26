#include "glog/app.hpp"
#include "glog/git.hpp"
#include "glog/state.hpp"
#include "glog/ui.hpp"
#include "glog/util.hpp"

#include <ncurses.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <string>

namespace glog
{

namespace
{

double now_sec()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

void clamp_log_scroll(AppState &s, int pane_h)
{
    const auto &commits = visible_commits(s);
    int n       = static_cast<int>(commits.size());
    int visible = pane_h - 1; // minus title row

    s.log.selected = std::clamp(s.log.selected, 0, std::max(0, n - 1));

    if (s.log.selected < s.log.scroll)
        s.log.scroll = s.log.selected;
    if (s.log.selected >= s.log.scroll + visible)
        s.log.scroll = s.log.selected - visible + 1;

    s.log.scroll = std::clamp(s.log.scroll, 0, std::max(0, n - visible));
}

void clamp_diff_scroll(AppState &s, int pane_h)
{
    int n        = static_cast<int>(s.diff_lines.size());
    int visible  = pane_h - 1;
    int max_scrl = std::max(0, n - visible);

    s.diff.cursor = std::clamp(s.diff.cursor, 0, std::max(0, n - 1));

    // Keep cursor visible — scroll to follow it.
    if (s.diff.cursor < s.diff.scroll)
        s.diff.scroll = s.diff.cursor;
    if (s.diff.cursor >= s.diff.scroll + visible)
        s.diff.scroll = s.diff.cursor - visible + 1;

    s.diff.scroll = std::clamp(s.diff.scroll, 0, max_scrl);
}

void handle_log_keys(AppState &s, int ch, int pane_h)
{
    const auto &commits = visible_commits(s);
    int n       = static_cast<int>(commits.size());
    if (n == 0) return;

    int visible = pane_h - 1;
    int half    = std::max(1, visible / 2);
    double t    = now_sec();

    auto move = [&](int delta) {
        s.log.selected = std::clamp(s.log.selected + delta, 0, n - 1);
        s.needs_diff_reload = true;
    };

    switch (ch) {
    case 'j': case KEY_DOWN:                move(+1);       break;
    case 'k': case KEY_UP:                  move(-1);       break;
    case 'G':                               move(n);        break;
    case 4  /* Ctrl-D */:                   move(+half);    break;
    case 21 /* Ctrl-U */:                   move(-half);    break;
    case KEY_NPAGE:                         move(+visible); break;
    case KEY_PPAGE:                         move(-visible); break;
    case 'g':
        if (s.vim.pending_g && (t - s.vim.pending_g_time) < 1.0) {
            s.log.selected  = 0;
            s.vim.pending_g = false;
            s.needs_diff_reload = true;
        } else {
            s.vim.pending_g      = true;
            s.vim.pending_g_time = t;
        }
        return;
    default: break;
    }
    if (ch != 'g') s.vim.pending_g = false;
}

void handle_diff_keys(AppState &s, int ch, int pane_h)
{
    int n       = static_cast<int>(s.diff_lines.size());
    int visible = pane_h - 1;
    int half    = std::max(1, visible / 2);
    double t    = now_sec();

    auto move_cursor = [&](int delta) {
        s.diff.cursor = std::clamp(s.diff.cursor + delta, 0, std::max(0, n - 1));
    };

    switch (ch) {
    case 'j': case KEY_DOWN:   move_cursor(+1);       break;
    case 'k': case KEY_UP:     move_cursor(-1);        break;
    case 'G':                  s.diff.cursor = std::max(0, n - 1); break;
    case 4  /* Ctrl-D */:      move_cursor(+half);     break;
    case 21 /* Ctrl-U */:      move_cursor(-half);     break;
    case KEY_NPAGE:            move_cursor(+visible);  break;
    case KEY_PPAGE:            move_cursor(-visible);  break;
    case 'V':
        if (s.diff.visual_start.has_value())
            s.diff.visual_start.reset();   // toggle off
        else
            s.diff.visual_start = s.diff.cursor;
        break;
    case 'g':
        if (s.vim.pending_g && (t - s.vim.pending_g_time) < 1.0) {
            s.diff.cursor   = 0;
            s.vim.pending_g = false;
        } else {
            s.vim.pending_g      = true;
            s.vim.pending_g_time = t;
        }
        return;
    default: break;
    }
    if (ch != 'g') s.vim.pending_g = false;
}

// Handle a keypress during interactive search.
// Results update live on every edit; Enter/ESC exit search mode.
void handle_search_input(AppState &s, int ch)
{
    switch (ch) {
    case 27 /* ESC */:
        s.search.active = false;
        if (!s.search.query.empty()) {
            s.log.selected = 0;
            s.log.scroll   = 0;
        }
        s.search.query.clear();
        s.search.results.clear();
        s.needs_diff_reload = true;
        return;
    case '\n': case KEY_ENTER:
        s.search.active = false;
        return;
    case KEY_BACKSPACE: case 127:
        if (!s.search.query.empty())
            s.search.query.pop_back();
        break;
    default:
        if (ch >= 32 && ch < 127)
            s.search.query += static_cast<char>(ch);
        break;
    }

    // Live filter: update results after every edit.
    // Don't reset selected — clamp_log_scroll bounds it to the new result count,
    // preserving position when the user widens a query or hits backspace.
    s.search.results    = search_commits(s.commits, s.search.query);
    s.needs_diff_reload = true;
}

} // namespace

int run_app(const std::string &repo_path)
{
    spdlog::debug("glog start repo={}", repo_path);

    AppState state;
    state.commits = load_commits(repo_path);
    if (!state.commits.empty())
        state.diff_lines = load_diff(repo_path, state.commits[0].hash);
    state.needs_diff_reload = false;

    init_curses();
    auto wins = create_windows();

    while (!state.quit) {
        int rows, cols;
        getmaxyx(stdscr, rows, cols);
        int pane_h = rows - 1;

        clamp_log_scroll(state, pane_h);

        if (state.needs_diff_reload) {
            const auto &commits = visible_commits(state);
            if (!commits.empty() && state.log.selected < static_cast<int>(commits.size())) {
                state.diff_lines    = load_diff(repo_path, commits[state.log.selected].hash);
                state.diff.scroll   = 0;
                state.diff.cursor   = 0;
                state.diff.visual_start.reset();
            }
            state.needs_diff_reload = false;
        }

        clamp_diff_scroll(state, pane_h);
        draw_all(wins, state);

        int ch = wgetch(stdscr);

        if (state.search.active) {
            handle_search_input(state, ch);
            continue;
        }

        switch (ch) {
        case 'q': case 'Q':
            state.quit = true;
            break;
        case '\t':
            state.focus = (state.focus == Focus::Log) ? Focus::Diff : Focus::Log;
            state.vim.pending_g = false;
            break;
        case '/':
            state.search.active = true;
            state.search.query.clear();
            state.search.results.clear();
            break;
        case 27 /* ESC */:
            state.vim.pending_g = false;
            if (state.focus == Focus::Diff && state.diff.visual_start.has_value()) {
                state.diff.visual_start.reset();
            } else {
                state.search.results.clear();
                state.search.query.clear();
                state.log.selected  = 0;
                state.log.scroll    = 0;
                state.needs_diff_reload = true;
            }
            break;
        case 'y': {
            if (state.focus == Focus::Diff) {
                std::string text;
                if (state.diff.visual_start.has_value()) {
                    auto [lo, hi] = state.diff.visual_range();
                    for (int i = lo; i <= hi && i < static_cast<int>(state.diff_lines.size()); ++i) {
                        text += state.diff_lines[i];
                        text += '\n';
                    }
                    if (!text.empty())
                        copy_to_clipboard(text);
                    state.diff.visual_start.reset();
                } else {
                    int cur = state.diff.cursor;
                    if (cur < static_cast<int>(state.diff_lines.size())) {
                        text = state.diff_lines[cur] + '\n';
                        copy_to_clipboard(text);
                    }
                }
            } else {
                const auto &commits = visible_commits(state);
                if (!commits.empty())
                    copy_to_clipboard(commits[state.log.selected].hash);
            }
            break;
        }
        case KEY_RESIZE:
            resize_windows(wins);
            clear();
            break;
        default:
            if (state.focus == Focus::Log)
                handle_log_keys(state, ch, pane_h);
            else
                handle_diff_keys(state, ch, pane_h);
            break;
        }
    }

    teardown_curses();
    spdlog::debug("glog exit");
    return 0;
}

} // namespace glog
