#include <millena/app.hpp>
#include <millena/logger.hpp>

#include <exception>
#include <string>

int main(int argc, char** argv)
try
{
    return millena::App{}.run(argc, argv);
}
catch (const std::exception& error)
{
    millena::Logger::error(std::string("Fatal error: ") + error.what());
    return millena::exit_code::error;
}
