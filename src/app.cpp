#include <millena/app.hpp>
#include <millena/cli.hpp>
#include <millena/config.hpp>
#include <millena/limiter.hpp>
#include <millena/logger.hpp>
#include <millena/network_controller.hpp>
#include <millena/sysfs_stats.hpp>
#include <millena/usage_state.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <ctime>
#include <format>
#include <iostream>
#include <thread>

namespace millena
{
namespace
{
std::atomic<bool> stop_requested{false};

void handle_stop_signal(int)
{
    stop_requested.store(true);
}

void install_signal_handlers()
{
    struct sigaction action{};
    action.sa_handler = handle_stop_signal;
    sigemptyset(&action.sa_mask);
    ::sigaction(SIGINT, &action, nullptr);
    ::sigaction(SIGTERM, &action, nullptr);
}

// Returns false if a stop was requested while sleeping.
bool sleep_unless_stopped(std::chrono::seconds duration)
{
    using namespace std::chrono_literals;
    const auto deadline = std::chrono::steady_clock::now() + duration;
    while (!stop_requested.load())
    {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline)
        {
            return true;
        }
        std::this_thread::sleep_for(
            std::min<std::chrono::steady_clock::duration>(deadline - now, 200ms));
    }
    return false;
}

std::string format_gb(std::uint64_t bytes)
{
    return std::format("{:.2f} GB", static_cast<double>(bytes) / 1e9);
}

std::string format_date(std::int64_t timestamp)
{
    const auto time = static_cast<std::time_t>(timestamp);
    std::tm local{};
    ::localtime_r(&time, &local);
    char buffer[16];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d", &local);
    return buffer;
}

// Runs one check and enforces the cap. Returns true if the cap is reached.
bool check_and_enforce(Limiter& limiter, const NetworkController& network, const Config& config)
{
    const UsageStatus status = limiter.update(std::time(nullptr));
    if (status.new_period)
    {
        Logger::info(std::format(
            "A new {} period started on {}", to_string(config.period), format_date(status.period_start)));
    }
    Logger::info(std::format(
        "Usage: {} of {} (since {})",
        format_gb(status.used_bytes), format_gb(status.limit_bytes), format_date(status.period_start)));

    if (status.limit_reached)
    {
        if (network.is_up())
        {
            Logger::warn(std::format("Data cap reached; bringing interface '{}' down", config.interface));
            network.set_up(false);
            limiter.set_disabled_by_millena(true);
        }
        return true;
    }

    if (limiter.disabled_by_millena())
    {
        Logger::info(std::format("Usage is below the cap again; bringing interface '{}' up", config.interface));
        network.set_up(true);
        limiter.set_disabled_by_millena(false);
    }
    return false;
}
}

int App::run(int argc, const char* const* argv)
{
    Options options;
    try
    {
        options = parse_arguments(argc, argv);
    }
    catch (const UsageError& error)
    {
        Logger::error(error.what());
        std::cerr << usage();
        return exit_code::usage;
    }

    if (options.show_help)
    {
        std::cout << usage();
        return exit_code::ok;
    }
    if (options.show_version)
    {
        std::cout << "millena " << version() << '\n';
        return exit_code::ok;
    }

    const Config config = Config::load(options.config_path);
    Logger::info(std::format(
        "Starting millena {}: {} cap of {} on '{}'",
        version(), to_string(config.period), format_gb(config.limit_bytes), config.interface));

    const SysfsStats stats(config.interface);
    const StateStore store(config.state_file);
    Limiter limiter(config, stats, store);
    const NetworkController network(config.interface);

    if (options.once)
    {
        return check_and_enforce(limiter, network, config) ? exit_code::limit_reached : exit_code::ok;
    }

    install_signal_handlers();
    do
    {
        try
        {
            check_and_enforce(limiter, network, config);
        }
        catch (const std::exception& error)
        {
            // Transient problems (interface unplugged, ...) should not stop the daemon.
            Logger::error(error.what());
        }
    } while (sleep_unless_stopped(std::chrono::seconds(config.poll_interval_seconds)));

    Logger::info("Stopping millena");
    return exit_code::ok;
}
}
