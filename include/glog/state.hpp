#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace glog
{

struct Commit {
    std::string hash;
    std::string date;
    std::string author;
    std::string subject;
};

// Tracks the `gg` leader sequence — same pattern as kestrel's VimState.
struct VimState {
    bool   pending_g      = false;
    double pending_g_time = 0.0;
};

struct LogPane {
    int selected = 0;
    int scroll   = 0;
};

struct DiffPane {
    int scroll       = 0;
    int cursor       = 0;          // focused line (absolute index into diff_lines)
    std::optional<int> visual_start; // set when V is active; anchor line

    // Returns {lo, hi} inclusive line range of the current visual selection.
    // Only call when visual_start.has_value().
    std::pair<int,int> visual_range() const {
        return { std::min(*visual_start, cursor), std::max(*visual_start, cursor) };
    }
};

enum class Focus { Log, Diff };

struct SearchState {
    bool        active = false;
    std::string query;
    // Non-empty during live search and after committing with Enter.
    std::vector<Commit> results;
};

struct AppState {
    std::vector<Commit>      commits;
    std::vector<std::string> diff_lines;
    LogPane     log{};
    DiffPane    diff{};
    VimState    vim{};
    SearchState search{};
    Focus       focus             = Focus::Log;
    bool        quit              = false;
    bool        needs_diff_reload = true;
};

// Returns the commit list currently visible (filtered or full).
inline const std::vector<Commit> &visible_commits(const AppState &s)
{
    if (!s.search.results.empty())
        return s.search.results;
    return s.commits;
}

} // namespace glog
