#include "Bomb.h"

#include <algorithm>
#include <random>
#include <string>

using namespace std;

namespace
{
    mt19937& random_engine()
    {
        static mt19937 engine(random_device{}());
        return engine;
    }
}

Bomb::Bomb()
    : wire_colors{}, screen_number(0)
{
    auto& engine = random_engine();
    uniform_int_distribution<int> digit_distribution(0, 9);
    uniform_int_distribution<int> screen_distribution(10, 99);

    serial_number.reserve(10);
    for (int i = 0; i < 10; ++i)
    {
        serial_number += static_cast<char>('0' + digit_distribution(engine));
    }

    array<char, 4> available_colors{ 'R', 'G', 'B', 'Y' };
    shuffle(available_colors.begin(), available_colors.end(), engine);
    copy_n(available_colors.begin(), wire_colors.size(), wire_colors.begin());

    screen_number = screen_distribution(engine);
}

const string& Bomb::get_serial_number() const
{
    return serial_number;
}

const array<char, 3>& Bomb::get_wire_colors() const
{
    return wire_colors;
}

int Bomb::get_screen_number() const
{
    return screen_number;
}
