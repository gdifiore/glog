#pragma once

#include "glog/state.hpp"

#include <string>
#include <vector>

namespace glog
{

// Load up to `limit` commits from the repo rooted at `repo_path`.
std::vector<Commit> load_commits(const std::string &repo_path, int limit = 500);

// Load the full `git show` output for a single commit hash.
std::vector<std::string> load_diff(const std::string &repo_path,
                                   const std::string &hash);

// Case-sensitive substring match against hash, author, and subject.
std::vector<Commit> search_commits(const std::vector<Commit> &commits,
                                   const std::string &term);

} // namespace glog
