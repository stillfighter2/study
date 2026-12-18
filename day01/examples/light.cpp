#include <cstdint>
#include <cstdio>

class LightController
{
public:
    static constexpr std::uint8_t LOW_BEAM     = 1u << 0;
    static constexpr std::uint8_t HIGH_BEAM    = 1u << 1;
    static constexpr std::uint8_t LEFT_SIGNAL  = 1u << 2;
    static constexpr std::uint8_t RIGHT_SIGNAL = 1u << 3;

    LightController() : reg_(0)
    {
        std::puts("LightController created");
    }

    ~LightController()
    {
        std::puts("LightController destroyed");
    }

    void turn_on(std::uint8_t mask)
    {
        reg_ |= mask;
    }

    void turn_off(std::uint8_t mask)
    {
        reg_ &= static_cast<std::uint8_t>(~mask);
    }

    void toggle(std::uint8_t mask)
    {
        reg_ ^= mask;
    }

    bool is_on(std::uint8_t mask) const
    {
        return (reg_ & mask) != 0u;
    }

    std::uint8_t value() const
    {
        return reg_;
    }

    void show() const
    {
        std::printf("Register = 0x%02X\n",
                    static_cast<unsigned>(reg_));
    }

private:
    std::uint8_t reg_;
};

int main()
{
    std::puts("Program start");

    {
        LightController light;

        light.show();

        light.turn_on(LightController::LOW_BEAM);
        light.show();

        light.turn_on(LightController::LEFT_SIGNAL);
        light.show();

        light.turn_off(LightController::LOW_BEAM);
        light.show();

        light.toggle(LightController::RIGHT_SIGNAL);
        light.show();

        std::printf("Left signal: %s\n",
                    light.is_on(LightController::LEFT_SIGNAL)
                        ? "ON"
                        : "OFF");
    }

    std::puts("Program end");

    return 0;
}
