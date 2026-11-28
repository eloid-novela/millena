#pragma once

#include <string>

namespace millena
{
// Brings a network interface up or down via ioctl(SIOCSIFFLAGS). Needs CAP_NET_ADMIN.
// Errors are reported as std::system_error.
class NetworkController
{
public:
    explicit NetworkController(std::string interface_name);

    bool is_up() const;
    void set_up(bool up) const;

private:
    std::string interface_;
};
}
