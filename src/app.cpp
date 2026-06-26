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

    auto advance = [&](int delta) {
        s.diff.scroll = std::clamp(s.diff.scroll + delta, 0, std::max(0, n - visible));
    };

    switch (ch) {
    case 'j': case KEY_DOWN:                advance(+1);       break;
    case 'k': case KEY_UP:                  advance(-1);       break;
    case 'G':  s.diff.scroll = std::max(0, n - visible);      break;
    case 4  /* Ctrl-D */:                   advance(+half);    break;
    case 21 /* Ctrl-U */:                   advance(-half);    break;
    case KEY_NPAGE:                         advance(+visible); break;
    case KEY_PPAGE:                         advance(-visible); break;
    case 'g':
        if (s.vim.pending_g && (t - s.vim.pending_g_time) < 1.0) {
            s.diff.scroll   = 0;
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
        s.search.active  = false;
        s.search.query.clear();
        s.search.results.clear();
        s.log.selected   = 0;
        s.log.scroll     = 0;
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
    s.search.results  = search_commits(s.commits, s.search.query);
    s.log.selected    = 0;
    s.log.scroll      = 0;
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

        if (state.needs_diff_reload) {
            const auto &commits = visible_commits(state);
            if (!commits.empty() && state.log.selected < static_cast<int>(commits.size())) {
                state.diff_lines    = load_diff(repo_path, commits[state.log.selected].hash);
                state.diff.scroll   = 0;
            }
            state.needs_diff_reload = false;
        }

        clamp_log_scroll(state, pane_h);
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
            // Clear search results and return to full log.
            state.search.results.clear();
            state.search.query.clear();
            state.log.selected  = 0;
            state.log.scroll    = 0;
            state.needs_diff_reload = true;
            break;
        case 'y': {
            if (state.focus == Focus::Diff) {
                std::string text;
                for (const auto &l : state.diff_lines) {
                    text += l;
                    text += '\n';
                }
                copy_to_clipboard(text);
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
