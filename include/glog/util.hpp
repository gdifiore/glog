#pragma once

#include <string>

namespace glog
{

// Copy text to the terminal clipboard via OSC 52.
// Works over SSH and in any terminal that supports OSC 52
// (kitty, WezTerm, iTerm2, tmux with set-clipboard on).
// Writes directly to /dev/tty so ncurses output buffering is bypassed.
void osc52_copy(const std::string &text);

} // namespace glog
