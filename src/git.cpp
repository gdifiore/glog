#include "glog/git.hpp"

#include <array>
#include <cstdio>
#include <sstream>

namespace glog
{

namespace
{

std::string popen_read(const std::string &cmd)
{
    std::array<char, 4096> buf{};
    std::string out;
    FILE *pipe = popen(cmd.c_str(), "r");
    if (!pipe)
        return {};
    while (fgets(buf.data(), static_cast<int>(buf.size()), pipe))
        out += buf.data();
    pclose(pipe);
    return out;
}

std::vector<std::string> split_lines(const std::string &s)
{
    std::vector<std::string> lines;
    std::istringstream ss(s);
    std::string line;
    while (std::getline(ss, line))
        lines.push_back(std::move(line));
    return lines;
}

} // namespace

std::vector<Commit> load_commits(const std::string &repo_path, int limit)
{
    // %x09 = tab, used as field separator so author/subject can contain spaces.
    std::string cmd = "git -C " + repo_path +
                      " log --pretty=format:\"%H%x09%as%x09%an%x09%s\""
                      " -n " + std::to_string(limit) + " 2>/dev/null";

    auto raw = split_lines(popen_read(cmd));

    std::vector<Commit> commits;
    commits.reserve(raw.size());

    for (const auto &line : raw) {
        if (line.empty()) continue;

        auto t1 = line.find('\t');
        if (t1 == std::string::npos) continue;
        auto t2 = line.find('\t', t1 + 1);
        if (t2 == std::string::npos) continue;
        auto t3 = line.find('\t', t2 + 1);
        if (t3 == std::string::npos) continue;

        Commit c;
        c.hash    = line.substr(0, t1);
        c.date    = line.substr(t1 + 1, t2 - t1 - 1);
        c.author  = line.substr(t2 + 1, t3 - t2 - 1);
        c.subject = line.substr(t3 + 1);
        commits.push_back(std::move(c));
    }

    return commits;
}

std::vector<std::string> load_diff(const std::string &repo_path,
                                   const std::string &hash)
{
    std::string cmd = "git -C " + repo_path +
                      " show --color=never " + hash + " 2>/dev/null";
    return split_lines(popen_read(cmd));
}

std::vector<Commit> search_commits(const std::vector<Commit> &commits,
                                   const std::string &term)
{
    if (term.empty())
        return commits;

    std::vector<Commit> out;
    for (const auto &c : commits) {
        if (c.subject.find(term) != std::string::npos ||
            c.author.find(term)  != std::string::npos ||
            c.hash.find(term)    != std::string::npos)
            out.push_back(c);
    }
    return out;
}

} // namespace glog
