#include <iostream>

void change_by_value(int value)
{
    value = 100;
    std::cout << "Inside value function: " << value << '\n';
}

void change_by_pointer(int* value)
{
    if (value != nullptr)
    {
        *value = 100;
    }
}

void change_by_reference(int& value)
{
    value = 100;
}

int main()
{
    int speed = 60;

    std::cout << "Initial: " << speed << '\n';

    change_by_value(speed);
    std::cout << "After value: " << speed << '\n';

    change_by_pointer(&speed);
    std::cout << "After pointer: " << speed << '\n';

    speed = 60;

    change_by_reference(speed);
    std::cout << "After reference: " << speed << '\n';

    int& ref = speed;

    std::cout << "&speed = " << &speed << '\n';
    std::cout << "&ref   = " << &ref << '\n';

    return 0;
}
