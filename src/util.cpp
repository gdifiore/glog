#include "glog/util.hpp"

#include <cstdio>
#include <cwchar>
#include <fcntl.h>
#include <string>
#include <unistd.h>

namespace glog
{

namespace
{

std::string base64_encode(const std::string &in)
{
    static constexpr char kTable[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string out;
    out.reserve(((in.size() + 2) / 3) * 4);

    unsigned int val = 0; int bits = -6;
    for (unsigned char c : in) {
        val   = (val << 8) + c;
        bits += 8;
        while (bits >= 0) {
            out += kTable[(val >> bits) & 0x3F];
            bits -= 6;
        }
    }
    if (bits > -6)
        out += kTable[((val << 8) >> (bits + 8)) & 0x3F];
    while (out.size() % 4)
        out += '=';

    return out;
}

// Pipe text into a clipboard utility (xclip, xsel, wl-copy).
// Returns false if the command is not found, the pipe fails, or the write is short.
bool pipe_to_cmd(const std::string &text, const char *cmd)
{
    FILE *p = popen(cmd, "w");
    if (!p) return false;
    bool ok = fwrite(text.data(), 1, text.size(), p) == text.size();
    return pclose(p) == 0 && ok;
}

} // namespace

void copy_to_clipboard(const std::string &text)
{
    // 1. OSC 52 — works in kitty, WezTerm, iTerm2, tmux with set-clipboard.
    //    xterm needs AllowWindowOps, which is often off, so this may silently
    //    fail; the X11 fallback below catches that case.
    {
        std::string seq = "\033]52;c;" + base64_encode(text) + "\a";
        int fd = open("/dev/tty", O_WRONLY | O_CLOEXEC);
        if (fd >= 0) {
            const char *ptr = seq.data();
            size_t remaining = seq.size();
            while (remaining > 0) {
                ssize_t n = write(fd, ptr, remaining);
                if (n <= 0) break;
                ptr      += n;
                remaining -= static_cast<size_t>(n);
            }
            close(fd);
        }
    }

    // 2. X11 / Wayland fallback — use the first available clipboard utility.
    //    Runs only when a display server is reachable so it's a no-op over
    //    plain SSH without X forwarding.
    const char *display   = getenv("DISPLAY");
    const char *wayland   = getenv("WAYLAND_DISPLAY");

    if (wayland && *wayland) {
        pipe_to_cmd(text, "wl-copy");
    } else if (display && *display) {
        if (!pipe_to_cmd(text, "xclip -selection clipboard"))
            pipe_to_cmd(text, "xsel --clipboard --input");
    }
}

size_t utf8_cols_to_bytes(const std::string &s, int max_cols)
{
    const char *p   = s.c_str();
    const char *end = p + s.size();
    int cols = 0;
    while (p < end && cols < max_cols) {
        wchar_t wc;
        std::mbstate_t st{};
        size_t n = std::mbrtowc(&wc, p, static_cast<size_t>(end - p), &st);
        if (n == 0 || n == static_cast<size_t>(-1) || n == static_cast<size_t>(-2))
            break;
        int cw = wcwidth(wc);
        if (cw < 0) cw = 1;
        if (cols + cw > max_cols) break;
        cols += cw;
        p    += n;
    }
    return static_cast<size_t>(p - s.c_str());
}

} // namespace glog
