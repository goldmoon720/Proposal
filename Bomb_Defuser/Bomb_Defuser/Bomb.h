#pragma once

#include <array>
#include <string>

class Bomb
{
public:
    Bomb();
    const std::string& get_serial_number() const; //일련 번호
    const std::array<char, 3>& get_wire_colors() const; //전선 색
    int get_screen_number() const; //스크린 숫자

private:
    std::string serial_number; //일련 번호
    std::array<char, 3> wire_colors; //전선 색
    int screen_number; //스크린 숫자
};
