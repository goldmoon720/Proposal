#pragma once

#include "Bomb.h"
#include <vector>

void show_main_menu();
void show_bomb(const Bomb& bomb, const std::vector<char>& cut_wire_colors = {});
void show_stage_select(int highest_unlocked_stage);
void show_manual(int stage);
void show_screen_setting();
void show_description();
