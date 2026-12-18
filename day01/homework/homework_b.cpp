#include <cstdint>
#include <cstdio>

class BodyController
{
public:
    BodyController() : status_(0)
    {
        std::puts("BodyController created");
    }

    ~BodyController()
    {
        std::puts("BodyController destroyed");
    }

    void set_bit(std::uint8_t bit)
    {
        /* TODO */
        status_ |= 1u << bit;

    }

    /* 注意：这里故意保留了一个经典位运算 Bug，先不要改，做完 TODO 后用调试器/日志定位它！ */
    void clear_bit(std::uint8_t bit)
    {
        const auto mask = static_cast<std::uint8_t>(1u << bit);
        status_ &= ~mask;
    }

    void toggle_bit(std::uint8_t bit)
    {

        /* TODO */
        status_ ^= 1u << bit;
    }

    bool get_bit(std::uint8_t bit) const
    {
        /* TODO: replace this placeholder */
        if((status_ & (1u<<bit)) == 0){
            return false;
        }
        return true;
    }

    std::uint8_t value() const
    {
        std::uint8_t flag=status_;
        return flag;
    }

    void show() const
    {
        std::printf("Status = 0x%02X\n",
                    static_cast<unsigned>(status_));
    }

private:
    std::uint8_t status_;
};

void start_vehicle(BodyController& body)
{
    /* TODO: set bit 3 */
    body.set_bit(3);
}

int main()
{
    {
        BodyController body;

        body.set_bit(0);
        body.set_bit(2);
        body.show();
        printf("\nxxx\n");
        start_vehicle(body);

        body.show();

        body.clear_bit(0);

        body.show();

        body.toggle_bit(1);

        body.show();

        std::printf("Engine: %s\n",
                    body.get_bit(3) ? "ON" : "OFF");
    }

    BodyController car_a;
    BodyController car_b;

    car_a.set_bit(3);

    car_a.show();
    car_b.show();


    std::puts("Program finished");

    return 0;
}
