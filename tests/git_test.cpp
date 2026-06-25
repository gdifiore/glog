#include "glog/git.hpp"

#include <gtest/gtest.h>

using namespace glog;

static std::vector<Commit> sample()
{
    return {
        {"abc123def456", "2026-06-01", "Alice", "feat: add login"},
        {"def456abc123", "2026-06-02", "Bob",   "fix: null check in parser"},
        {"111222333444", "2026-06-03", "Alice", "chore: update deps"},
    };
}

TEST(SearchCommits, EmptyTermReturnsAll)
{
    auto s = sample();
    EXPECT_EQ(search_commits(s, "").size(), s.size());
}

TEST(SearchCommits, FiltersBySubject)
{
    auto result = search_commits(sample(), "login");
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0].hash, "abc123def456");
}

TEST(SearchCommits, FiltersByAuthor)
{
    auto result = search_commits(sample(), "Bob");
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0].hash, "def456abc123");
}

TEST(SearchCommits, FiltersByHash)
{
    auto result = search_commits(sample(), "111222");
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0].author, "Alice");
}

TEST(SearchCommits, MultipleMatches)
{
    // Both Alice commits match on author.
    auto result = search_commits(sample(), "Alice");
    EXPECT_EQ(result.size(), 2u);
}

TEST(SearchCommits, NoMatch)
{
    auto result = search_commits(sample(), "zzz-no-match");
    EXPECT_TRUE(result.empty());
}
