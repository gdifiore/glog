#pragma once

#include <string>

namespace glog
{

// Copy text to the system clipboard.
// Tries OSC 52 first (SSH-safe), then falls back to xclip/xsel/wl-copy.
void copy_to_clipboard(const std::string &text);

} // namespace glog
