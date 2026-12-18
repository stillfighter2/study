#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

using RawFrame = std::array<std::uint8_t, 5>;

struct SensorFrame {
    std::uint8_t id{};
    std::uint16_t value{};
};

class SensorHistory {
public:
    explicit SensorHistory(std::size_t limit)
        : limit_(limit)
    {
        frames_.reserve(limit_);
    }

    bool add(const RawFrame& raw)
    {
        if (frames_.size() >= limit_) {
            return false;
        }

        if (raw[0] != 0xAAu) {
            return false;
        }

        const auto checksum =
            static_cast<std::uint8_t>(
                raw[1] + raw[2] + raw[3]);

        if (checksum != raw[4]) {
            return false;
        }

        const auto value =
            static_cast<std::uint16_t>(
                static_cast<std::uint16_t>(raw[2])
                | (static_cast<std::uint16_t>(raw[3]) << 8));

        frames_.push_back(SensorFrame{raw[1], value});

        return true;
    }

    std::size_t size() const
    {
        return frames_.size();
    }

    bool update_first(std::uint16_t value)
    {
        if (frames_.empty()) {
            return false;
        }

        frames_.front().value = value;
        return true;
    }

    void print() const
    {
        for (const auto& frame : frames_) {
            std::cout
                << "id=" << static_cast<unsigned int>(frame.id)
                << " value=" << frame.value
                << '\n';
        }
    }

private:
    std::size_t limit_;
    std::vector<SensorFrame> frames_;
};

int main()
{
    const RawFrame first{
        0xAA, 0x01, 0x34, 0x12, 0x47
    };

    const RawFrame second{
        0xAA, 0x02, 0xFF, 0x00, 0x01
    };

    const RawFrame invalid{
        0xAA, 0x01, 0x34, 0x12, 0x00
    };

    SensorHistory history(2);

    std::cout << std::boolalpha;

    std::cout << "add first: "
              << history.add(first) << '\n';

    std::cout << "add invalid: "
              << history.add(invalid) << '\n';

    std::cout << "add second: "
              << history.add(second) << '\n';

    std::cout << "add when full: "
              << history.add(first) << '\n';

    std::cout << "size=" << history.size() << '\n';

    SensorHistory backup = history;

    if (!backup.update_first(999)) {
        return 1;
    }

    std::cout << "original:\n";
    history.print();

    std::cout << "backup:\n";
    backup.print();

    return 0;
}
