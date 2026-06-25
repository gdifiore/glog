#include "glog/app.hpp"

#include <filesystem>
#include <iostream>

int main(int argc, char **argv)
{
    std::string repo = (argc > 1) ? argv[1] : ".";

    // Accepts both a bare repo root and a path anywhere inside the worktree;
    // git -C handles the rest — we just do a quick sanity check here.
    std::error_code ec;
    bool has_git = std::filesystem::exists(repo + "/.git", ec);
    if (!has_git) {
        // Could be a subdir — try to let git decide.
        std::string probe = "git -C " + repo + " rev-parse --git-dir >/dev/null 2>&1";
        if (std::system(probe.c_str()) != 0) {
            std::cerr << "glog: not a git repository: " << repo << "\n";
            return 1;
        }
    }

    return glog::run_app(repo);
}
