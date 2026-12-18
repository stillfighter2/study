#include <fstream>
#include <iostream>

int main()
{
    {
        std::ofstream log("vehicle_cpp.log");

        if (!log)
        {
            std::cerr << "Failed to open log\n";
            return 1;
        }

        log << "Low beam ON\n";
        log << "Left signal ON\n";
        log.flush();

        if (!log)
        {
            std::cerr << "Failed to write log\n";
            return 1;
        }
    }

    std::cout << "C++ log written\n";

    return 0;
}
