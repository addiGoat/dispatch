#include <iostream>
#include <unistd.h>
#include <vector>
#include <RofiPicker.hpp>

std::vector<Action> GetExampleActions() {
    Action no_name;
    no_name.executable = "dolphin";

    return  {
        {
            "test",
            "notify-send",
            { "", "hello", "hi" }
        },
        no_name,
        {
            "terminal",
            "kitty"
        }
    };
}

void FormatActions(std::vector<Action> *actions) {
    std::vector<Action>::iterator it = actions->begin();
    while (it != actions->end()) {
        if (it->executable.empty()) {
            it = actions->erase(it);
        }

        if (it->name.empty()) {
            it->name = it->executable;
        }
        it++;
    }
}


Action GetActionByIndex(const int index, const std::vector<Action>& actions) {
    return actions.at(index);
}

int main() {
    auto action_list = GetExampleActions();
    FormatActions(&action_list);

    RofiPicker picker(action_list);

    picker.PrintActions();

    if (!picker.InitializeProcess()) {
        std::cerr << "Couldn't initialize rofi\n";
        return 1;
    }

    if (!picker.LaunchRofi()) {
        std::cerr << "Couldn't launch rofi\n";
        return 1;
    }

    if (!picker.PassActionList(action_list)) {
        std::cerr << "Couldn't pass action list to rofi\n";
        return 1;
    }
}
