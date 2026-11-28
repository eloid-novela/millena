#include <millena/limiter.hpp>
#include <millena/period.hpp>

#include <stdexcept>

namespace millena
{
Limiter::Limiter(const Config& config, const StatsSource& stats, const StateStore& store)
    : config_(config), stats_(stats), store_(store), state_(store.load())
{
}

UsageStatus Limiter::update(std::int64_t now)
{
    const Sample sample = stats_.sample();
    const std::int64_t start = period_start(config_.period, now);
    bool new_period = false;

    if (!state_)
    {
        // First run: start counting from the current counter value.
        state_ = UsageState{
            .period_start = start,
            .used_bytes = 0,
            .last_counter = sample.bytes,
            .generation = sample.generation,
            .disabled_by_millena = false,
        };
    }
    else
    {
        const bool counter_restarted =
            sample.generation != state_->generation || sample.bytes < state_->last_counter;
        const std::uint64_t delta =
            counter_restarted ? sample.bytes : sample.bytes - state_->last_counter;

        // Only move forward: a clock set backwards must not wipe the usage.
        if (start > state_->period_start)
        {
            // Traffic since the previous sample belongs to the period that just ended.
            state_->period_start = start;
            state_->used_bytes = 0;
            new_period = true;
        }
        else
        {
            state_->used_bytes += delta;
        }
        state_->last_counter = sample.bytes;
        state_->generation = sample.generation;
    }

    store_.save(*state_);

    return UsageStatus{
        .used_bytes = state_->used_bytes,
        .limit_bytes = config_.limit_bytes,
        .period_start = state_->period_start,
        .limit_reached = state_->used_bytes >= config_.limit_bytes,
        .new_period = new_period,
    };
}

bool Limiter::disabled_by_millena() const
{
    return state_ && state_->disabled_by_millena;
}

void Limiter::set_disabled_by_millena(bool value)
{
    if (!state_)
    {
        throw std::logic_error("Limiter::update must be called before set_disabled_by_millena");
    }
    state_->disabled_by_millena = value;
    store_.save(*state_);
}
}
