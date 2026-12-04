#include <iostream>
#include <cstdlib>
#include <string>
#include <windows.h>

#include "Display.h"
#include "Game.h"

using namespace std;

int main()
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    bool running = true;
    while (running)
    {
        system("cls");
        show_main_menu();
        int choice = menu_choice();

        switch (choice)
        {
        case 1:
            game_start();
            break;
        case 2:
        {
            system("cls");
            screen_setting();
            string ignored;
            getline(cin, ignored);
            break;
        }
        case 3:
        {
            system("cls");
            description();
            string ignored;
            getline(cin, ignored);
            break;
        }
        case 4:
            running = false;
            break;
        }
    }

    return 0;
}