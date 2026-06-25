#include "glog/util.hpp"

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

    int val = 0, bits = -6;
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

} // namespace

void osc52_copy(const std::string &text)
{
    std::string seq = "\033]52;c;" + base64_encode(text) + "\a";

    // Write directly to the terminal device so the sequence bypasses
    // ncurses' output buffer and any stdout redirection.
    int fd = open("/dev/tty", O_WRONLY | O_CLOEXEC);
    if (fd < 0)
        return;
    (void)write(fd, seq.data(), seq.size());
    close(fd);
}

} // namespace glog
