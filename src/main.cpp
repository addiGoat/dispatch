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

    RofiPicker picker;

    int action_index;
    if (!picker.RunPicker(action_list, action_index))
        return 1;

    std::cout << action_index << std::endl;
    std::cout << action_list.at(action_index).name;
}

