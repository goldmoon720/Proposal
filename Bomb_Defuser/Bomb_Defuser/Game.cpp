#include "Game.h"
#include "Display.h"
#include "Bomb.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <windows.h>

using namespace std;

namespace
{
    int unlocked_stage_progress = 1;

    bool has_wire(const Bomb& bomb, char color)
    {
        const auto& colors = bomb.get_wire_colors();
        return find(colors.begin(), colors.end(), color) != colors.end();
    }


    string keypad_code(int value)
    {
        if (value == 0)
        {
            return "00";
        }
        return to_string(value);
    }
    struct DefusalPlan
    {
        vector<char> wires;
        vector<string> keypad_codes;
        vector<string> actions;
    };

    DefusalPlan build_plan(int stage, const Bomb& bomb)
    {
        DefusalPlan plan;
        int serial_sum = 0;
        for (char digit : bomb.get_serial_number())
        {
            serial_sum += digit - '0';
        }

        // Stage 1: even sum cuts red (or presses 3 if red is absent); odd sum enters the screen number.
        if (stage >= 1)
        {
            if (serial_sum % 2 == 0)
            {
                if (has_wire(bomb, 'R'))
                {
                    plan.wires.push_back('R');
                }
                else
                {
                    plan.keypad_codes.push_back(keypad_code(3));
                }
            }
            else
            {
                plan.keypad_codes.push_back(keypad_code(bomb.get_screen_number()));
            }
        }

        // Stage 2: screen 50 or higher cuts blue, or yellow if blue is absent.
        if (stage >= 2 && bomb.get_screen_number() >= 50)
        {
            plan.wires.push_back(has_wire(bomb, 'B') ? 'B' : 'Y');
        }

        // Stage 4: cut green; if green is absent, enter 13 instead.
        if (stage >= 4)
        {
            if (has_wire(bomb, 'G'))
            {
                plan.wires.push_back('G');
            }
            else
            {
                plan.keypad_codes.push_back(keypad_code(13));
            }
        }

        // Stage 5 can add another wire action, so resolve it before evaluating Stage 3.
        if (stage >= 5 && bomb.get_screen_number() % 2 == 0)
        {
            const int difference = bomb.get_screen_number() - serial_sum;
            if (difference >= 0)
            {
                plan.keypad_codes.push_back(keypad_code(difference));
            }
            else
            {
                plan.wires.push_back(has_wire(bomb, 'B') ? 'B' : 'R');
            }
        }

        // Stage 3 considers wire cuts required by every active manual, including Stages 4 and 5.
        if (stage >= 3)
        {
            plan.keypad_codes.push_back(keypad_code(plan.wires.empty() ? 7 : 20));
        }

        vector<char> unique_wires;
        for (char color : plan.wires)
        {
            if (find(unique_wires.begin(), unique_wires.end(), color) == unique_wires.end())
            {
                unique_wires.push_back(color);
            }
        }
        plan.wires = unique_wires;

        const string& serial = bomb.get_serial_number();
        const string priority = (serial[1] - '0' >= 5) ? "GRYB" : "RGBY";
        sort(plan.wires.begin(), plan.wires.end(), [&priority](char left, char right)
        {
            return priority.find(left) < priority.find(right);
        });

        stable_sort(plan.keypad_codes.begin(), plan.keypad_codes.end(), [](const string& left, const string& right)
        {
            return stoi(left) > stoi(right);
        });

        for (char color : plan.wires)
        {
            plan.actions.push_back(string(1, color));
        }
        for (const string& code : plan.keypad_codes)
        {
            plan.actions.push_back(code);
        }

        return plan;
    }
    void wait_for_enter()
    {
        string ignored;
        cout << "\n엔터를 누르면 계속합니다.";
        getline(cin, ignored);
    }

    bool is_color_action(char action)
    {
        return action == 'R' || action == 'G' || action == 'B' || action == 'Y';
    }

    bool is_numeric_code(const string& input)
    {
        return !input.empty() && all_of(input.begin(), input.end(), [](unsigned char ch)
        {
            return isdigit(ch) != 0;
        });
    }

    void stage_cleared(int stage, int& highest_unlocked_stage)
    {
        cout << "\n스테이지 " << stage << " 클리어! 폭탄을 해체했습니다.\n";
        if (stage < 5)
        {
            highest_unlocked_stage = max(highest_unlocked_stage, stage + 1);
            cout << "스테이지 " << stage + 1 << "이 열렸습니다.\n";
        }
        else
        {
            cout << "모든 스테이지를 클리어했습니다!\n";
        }
        wait_for_enter();
    }

    void play_stage(int stage, int& highest_unlocked_stage)
    {
        Bomb bomb;
        const DefusalPlan plan = build_plan(stage, bomb);
        size_t next_action = 0;
        vector<char> cut_wire_colors;

        while (true)
        {
            system("cls");
            cout << "스테이지 " << stage << "\n\n";
            show_bomb(bomb, cut_wire_colors);

            if (plan.actions.empty())
            {
                cout << "\n현재까지의 매뉴얼 조건에 해당하는 조작이 없습니다.\n";
                cout << "엔터: 폭탄 해체 확인 / M: 매뉴얼 / 0: 스테이지 선택\n> ";
            }
            else
            {
                cout << "\n행동을 입력하세요. 전선 R/G/B/Y 또는 키패드 코드 / M: 매뉴얼 / 0: 스테이지 선택\n";
            }

            string input;
            if (!getline(cin, input))
            {
                return;
            }

            if (input == "0")
            {
                return;
            }

            if (input.size() == 1 && toupper(static_cast<unsigned char>(input[0])) == 'M')
            {
                system("cls");
                show_manual(stage);
                wait_for_enter();
                continue;
            }

            if (plan.actions.empty() && input.empty())
            {
                stage_cleared(stage, highest_unlocked_stage);
                return;
            }

            string action = input;
            if (action.size() == 1)
            {
                action[0] = static_cast<char>(toupper(static_cast<unsigned char>(action[0])));
            }


            const bool valid_action = (action.size() == 1 && is_color_action(action[0])) || is_numeric_code(action);
            if (!valid_action)
            {
                cout << "\n잘못된 값입니다. 폭탄이 터졌습니다.\n스테이지 1부터 다시 시작합니다.\n";
                highest_unlocked_stage = 1;
                wait_for_enter();
                return;
            }

            if (next_action < plan.actions.size() && action == plan.actions[next_action])
            {
                if (action.size() == 1 && is_color_action(action[0]))
                {
                    cut_wire_colors.push_back(action[0]);
                }

                ++next_action;
                if (next_action == plan.actions.size())
                {
                    system("cls");
                    cout << "스테이지 " << stage << "\n\n";
                    show_bomb(bomb, cut_wire_colors);
                    stage_cleared(stage, highest_unlocked_stage);
                    return;
                }
                continue;
            }

            cout << "\n잘못된 값 또는 순서입니다. 폭탄이 터졌습니다.\n스테이지 1부터 다시 시작합니다.\n";
            highest_unlocked_stage = 1;
            wait_for_enter();
            return;
        }
    }
}

int menu_choice()
{
    while (true)
    {
        cout << "숫자로 선택 (1~4): ";
        string input;
        if (!getline(cin, input))
        {
            return 4;
        }

        if (input.size() == 1 && input[0] >= '1' && input[0] <= '4')
        {
            return input[0] - '0';
        }

        cout << "1부터 4까지의 숫자를 입력해주세요.\n";
    }
}

void game_start()
{
    int& highest_unlocked_stage = unlocked_stage_progress;

    while (true)
    {
        system("cls");
        show_stage_select(highest_unlocked_stage);
        cout << "스테이지 선택 (1~5, 0: 메인 메뉴): ";

        string input;
        if (!getline(cin, input))
        {
            return;
        }

        if (input == "0")
        {
            return;
        }

        if (input.size() != 1 || input[0] < '1' || input[0] > '5')
        {
            cout << "1, 2, 3, 4, 5 또는 0을 입력하세요.\n";
            wait_for_enter();
            continue;
        }

        int selected_stage = input[0] - '0';
        if (selected_stage > highest_unlocked_stage)
        {
            cout << "스테이지가 잠겨있습니다.\n";
            wait_for_enter();
            continue;
        }

        play_stage(selected_stage, highest_unlocked_stage);
    }
}

void screen_setting()
{
    show_screen_setting();
}

void description()
{
    show_description();
}