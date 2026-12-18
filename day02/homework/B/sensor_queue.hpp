#ifndef SENSOR_QUEUE_HPP
#define SENSOR_QUEUE_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

struct SensorFrame {
    std::uint8_t id{};
    std::uint16_t value{};
};

class SensorQueue {
public:
    static constexpr std::size_t capacity = 4;

    bool push(const SensorFrame& frame)
    {
        /* TODO */
        (void)frame;
        return false;
    }

    bool pop(SensorFrame& out)
    {
        /* TODO */
        (void)out;
        return false;
    }

    bool peek(SensorFrame& out) const
    {
        /* TODO */
        (void)out;
        return false;
    }

    bool empty() const
    {
        /* TODO */
        return true;
    }

    bool full() const
    {
        /* TODO */
        return false;
    }

    std::size_t size() const
    {
        /* TODO */
        return 0;
    }

    void clear()
    {
        /* TODO */
    }

    std::vector<SensorFrame> snapshot() const
    {
        /* TODO */
        return {};
    }

private:
    std::array<SensorFrame, capacity> data_{};

    std::size_t head_{0};
    std::size_t tail_{0};
    std::size_t count_{0};
};

#endif
