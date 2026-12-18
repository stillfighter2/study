#include <iostream>
#include <memory>
#include <utility>
#include <vector>

class Sensor {
public:
    virtual ~Sensor() = default;

    virtual const char *name() const = 0;

    virtual int read() const = 0;
};

class Imu final : public Sensor {
public:
    const char *name() const override
    {
        return "IMU";
    }

    int read() const override
    {
        return 98;
    }
};

class Encoder final : public Sensor {
public:
    const char *name() const override
    {
        return "ENCODER";
    }

    int read() const override
    {
        return 2048;
    }
};

static void sample_sensor(const Sensor &sensor)
{
    std::cout << sensor.name()
              << " value="
              << sensor.read()
              << '\n';
}

int main()
{
    std::vector<std::unique_ptr<Sensor>> sensors;

    sensors.reserve(2);

    auto imu = std::make_unique<Imu>();

    sensors.push_back(std::move(imu));

    if (!imu) {
        std::cout << "IMU ownership transferred\n";
    }

    sensors.push_back(std::make_unique<Encoder>());

    std::cout << "sensor count=" << sensors.size() << '\n';

    for (int round = 1; round <= 2; ++round) {
        std::cout << "round=" << round << '\n';

        for (const auto &sensor : sensors) {
            sample_sensor(*sensor);
        }
    }

    std::cout << "shutdown\n";

    return 0;
}
