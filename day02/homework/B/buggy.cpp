#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>

struct SensorFrame {
    std::uint8_t id{};
    std::uint16_t value{};
};

static void initialize_frames(SensorFrame* frames,
                              std::size_t count)
{
    if (frames == nullptr) {
        return;
    }

    for (std::size_t i = 0; i <= count; ++i) {
        frames[i].id = static_cast<std::uint8_t>(i + 1);
        frames[i].value =
            static_cast<std::uint16_t>((i + 1) * 100);
    }
}

int main()
{
    constexpr std::size_t count = 4;

    auto frames = std::make_unique<SensorFrame[]>(count);

    initialize_frames(frames.get(), count);

    for (std::size_t i = 0; i < count; ++i) {
        std::cout
            << "id=" << static_cast<unsigned int>(frames[i].id)
            << " value=" << frames[i].value
            << '\n';
    }

    return 0;
}
