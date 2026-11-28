#include <millena/logger.hpp>

#include <iostream>

namespace millena
{
namespace
{
// Everything goes to stderr: unbuffered, and captured by journald under systemd.
void write(std::string_view level, std::string_view message)
{
    std::cerr << '[' << level << "] " << message << '\n';
}
}

void Logger::info(std::string_view message)
{
    write("INFO", message);
}

void Logger::warn(std::string_view message)
{
    write("WARN", message);
}

void Logger::error(std::string_view message)
{
    write("ERROR", message);
}
}
