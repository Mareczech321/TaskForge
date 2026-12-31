#include <iostream>
#include "./include/TaskManager.h"
#include "./include/commands.h"
#include "./include/colors.h"

int main() {

    UINT oldInput = GetConsoleCP();
    UINT oldOutput = GetConsoleOutputCP();
    SetConsoleCP(852);
    SetConsoleOutputCP(CP_UTF8);

    Commands();

    SetConsoleCP(oldInput);
    SetConsoleOutputCP(oldOutput);
    
    return 0;
}