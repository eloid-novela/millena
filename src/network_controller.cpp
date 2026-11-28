#include <millena/config.hpp>
#include <millena/network_controller.hpp>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <system_error>
#include <utility>

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace millena
{
static_assert(max_interface_name_length + 1 == IFNAMSIZ);

namespace
{
class Socket
{
public:
    Socket()
        : fd_(::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0))
    {
        if (fd_ == -1)
        {
            throw std::system_error(errno, std::generic_category(), "Cannot create control socket");
        }
    }
    ~Socket()
    {
        ::close(fd_);
    }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    int get() const
    {
        return fd_;
    }

private:
    int fd_;
};

ifreq read_flags(const Socket& socket, const std::string& interface)
{
    ifreq request{};
    // Length was validated in the constructor; zero-initialisation keeps the terminator.
    std::memcpy(request.ifr_name, interface.data(), interface.size());
    if (::ioctl(socket.get(), SIOCGIFFLAGS, &request) == -1)
    {
        throw std::system_error(
            errno, std::generic_category(), "Cannot read flags of interface '" + interface + "'");
    }
    return request;
}
}

NetworkController::NetworkController(std::string interface_name)
    : interface_(std::move(interface_name))
{
    if (interface_.empty() || interface_.size() > max_interface_name_length)
    {
        throw std::invalid_argument("Invalid interface name: '" + interface_ + "'");
    }
}

bool NetworkController::is_up() const
{
    const Socket socket;
    return (read_flags(socket, interface_).ifr_flags & IFF_UP) != 0;
}

void NetworkController::set_up(bool up) const
{
    const Socket socket;
    ifreq request = read_flags(socket, interface_);
    if (up)
    {
        request.ifr_flags = static_cast<short>(request.ifr_flags | IFF_UP);
    }
    else
    {
        request.ifr_flags = static_cast<short>(request.ifr_flags & ~IFF_UP);
    }

    if (::ioctl(socket.get(), SIOCSIFFLAGS, &request) == -1)
    {
        throw std::system_error(
            errno, std::generic_category(),
            std::string("Cannot bring interface '") + interface_ + "' " + (up ? "up" : "down"));
    }
}
}
