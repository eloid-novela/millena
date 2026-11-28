#include <millena/cli.hpp>

#ifndef MILLENA_VERSION
#define MILLENA_VERSION "dev"
#endif

#ifndef MILLENA_DEFAULT_CONFIG
#define MILLENA_DEFAULT_CONFIG "/etc/millena/millena.json"
#endif

namespace millena
{
Options parse_arguments(int argc, const char* const* argv)
{
    Options options;
    options.config_path = MILLENA_DEFAULT_CONFIG;

    for (int index = 1; index < argc; ++index)
    {
        const std::string_view argument = argv[index];
        if (argument == "--once")
        {
            options.once = true;
        }
        else if (argument == "--config" || argument == "-c")
        {
            if (index + 1 >= argc)
            {
                throw UsageError(std::string(argument) + " requires a path");
            }
            options.config_path = argv[++index];
        }
        else if (argument.starts_with("--config="))
        {
            options.config_path = argument.substr(std::string_view("--config=").size());
        }
        else if (argument == "--help" || argument == "-h")
        {
            options.show_help = true;
        }
        else if (argument == "--version" || argument == "-V")
        {
            options.show_version = true;
        }
        else
        {
            throw UsageError("Unknown argument: " + std::string(argument));
        }
    }

    if (options.config_path.empty())
    {
        throw UsageError("Configuration path must not be empty");
    }
    return options;
}

std::string usage()
{
    return "Usage: millena [--config PATH] [--once]\n"
           "\n"
           "Monitors network usage on one interface and brings it down when the data cap is reached.\n"
           "\n"
           "Options:\n"
           "  -c, --config PATH  Configuration file (default: " MILLENA_DEFAULT_CONFIG ")\n"
           "      --once         Check once and exit (0 = below cap, 2 = cap reached)\n"
           "  -h, --help         Show this help\n"
           "  -V, --version      Show the version\n";
}

std::string_view version()
{
    return MILLENA_VERSION;
}
}
