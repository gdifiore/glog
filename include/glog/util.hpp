#pragma once

#include <string>

namespace glog
{

// Copy text to the system clipboard.
// Tries OSC 52 first (SSH-safe), then falls back to xclip/xsel/wl-copy.
void copy_to_clipboard(const std::string &text);

// Returns the byte count of the longest prefix of s that fits within
// max_cols terminal display columns (handles multi-byte UTF-8).
size_t utf8_cols_to_bytes(const std::string &s, int max_cols);

} // namespace glog
