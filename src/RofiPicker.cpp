#include "RofiPicker.hpp"
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>

namespace {
    void error(std::string content) {
        std::cerr << "[ERR] - " << content << "\n";
    }
}

RofiPicker::RofiPicker(const std::vector<Action>& actions) {
    for (const auto& action : actions) {
        action_names.push_back(action.name + "\n");
    }
};

void RofiPicker::PrintActions() const {
    for (const auto& action : action_names) {
        std::cout << action;
    }
}

bool RofiPicker::InitFileActions() {
    if (posix_spawn_file_actions_init(&file_actions) != 0) {
        error("file actions initialization failed");
        return false;
    }

    if (posix_spawn_file_actions_adddup2(
                &file_actions, 
                input_pipe.get_read_end(), 
                0) != 0) {
        error("failed to duplicate input pipe");
        return false;
    }

    if (posix_spawn_file_actions_adddup2(
                &file_actions, 
                output_pipe.get_write_end(), 
                1) != 0) {
        error("failed to duplicate output pipe");
        return false;
    }

    return true;
};

bool RofiPicker::InitializeProcess() {
    if (!input_pipe.init()) {
        error("Input pipe couldn't be created");
        return false;
    }

    if (!output_pipe.init()) {
        error("Output pipe couldn't be created");
        return false;
    }

    if (!InitFileActions())
        return false;
    
    return true;
}

// - Spawn Rofi using `posix_spawnp`.
// - Handle launch failures.
// - Close the appropriate unused pipe endpoints in the parent.
// - Destroy spawn file actions once they are no longer needed.
bool RofiPicker::LaunchRofi() {
    if (posix_spawnp(
        &pid,
        rofi_exec,
        &file_actions,
        nullptr,
        args,
        environ
    ) == -1) {
        error("Rofi couldn't open");
        return false;
    }
    
    input_pipe.close_read_end();
    output_pipe.close_write_end();

    if (posix_spawn_file_actions_destroy(&file_actions) != 0) {
        error("Non-Fatal: Failed to destroy file actions");
    }

    return true;
}

// Todo: rewrite to take a string view instead of an action list, 
// putting the loop in RunPicker instead of here
bool RofiPicker::PassActionList(const std::vector<Action>& action_list) {
    for (const auto& action : action_list) {
        std::string name = action.name + '\n';
        const char *cname = name.c_str();
        size_t total_bytes_written = 0;

        while (total_bytes_written < name.size()) {

            auto bytes_written = write(
                input_pipe.get_write_end(),
                cname + total_bytes_written, 
                name.size() - total_bytes_written
            );

            if (bytes_written == -1) {
                if (errno == EINTR) {
                    continue;
                }

                error("Failed to print action to rofi's input pipe");
                return false;
            }

            if (bytes_written == 0) {
                error("Zero bytes written to rofi's input pipe");
                return false;
            }

            total_bytes_written += bytes_written; 
        }
    }
    input_pipe.close_write_end();
    return true;
}

bool RofiPicker::AwaitRofiResponse() {

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        error("waitpid failed");
        return false;
    }

    if (!WIFEXITED(status)) {
        error("Rofi did not exit normally");
        return false;
    }

    int rofi_status = WEXITSTATUS(status);

    if (rofi_status != 0) {
        error("Rofi errored");
        return false;
    }
    
    // Read bytes from the output pipe if rofi didn't error
    if (read(output_pipe.get_read_end(), response_buffer, buffer_size) == -1) {
        error("Could not read rofi's output");
        return false;
    }

    if (response_buffer[0] == '\0') {
        error("returned rofi index is an empty string");
        return false;
    }

    return true;
}

bool RofiPicker::TryParseResponse() {
    size_t length = strlen(response_buffer);

    if (length <= 0) {
        error("response length is 0");
        return false;
    }

    int result;
    auto [ptr, errcon] = std::from_chars(
        response_buffer,
        response_buffer + length,
        result,
        10
    );

    if (errcon == std::errc::invalid_argument) {
        std::cout << "This is not a number.\n";
        return false;
    }

    if (errcon == std::errc::result_out_of_range) {
        std::cout << "This number is larger than an int.\n";
        return false;
    }

    action_index = result;
    return true;
}


// Rofi returns 0 if row has been selected by user
// and 1 if user cancelled the selection. it doesn't
// seem to have unique error codes
// int RofiPicker::RunPicker() {
//     if (posix_spawnp(
//         &pid,
//         rofi_exec,
//         &file_actions,
//         nullptr,
//         args,
//         environ
//     ) == -1) {
//         error("Rofi couldn't open");
//         return -1;
//     }
//
//     // Cleanup now that rofi is launched
//     input_pipe.close_read_end();
//     output_pipe.close_write_end();
//     posix_spawn_file_actions_destroy(&file_actions);
//
//     // Print the action list
//     for (const auto& action : action_names) {
//         write(input_pipe.get_write_end(), action.c_str(), action.size());
//     }
//     input_pipe.close_write_end();
//
//     // Check rofi's exit status
//     int status;
//     if (waitpid(pid, &status, 0) == -1) {
//         error("waitpid failed");
//         return -1;
//     }
//
//     if (!WIFEXITED(status)) {
//         error("Rofi did not exit normally");
//         return -1;
//     }
//
//     int rofi_status = WEXITSTATUS(status);
//
//     if (rofi_status != 0) {
//         error("Rofi errored");
//         return -1;
//     }
//
//     // Read bytes from the output pipe if rofi didn't error
//     read(output_pipe.get_read_end(), response_buffer, buffer_size);
//
//     if (response_buffer[0] == '\0') {
//         error("returned rofi index is an empty string");
//         return -1;
//     }
//
//     return atoi(response_buffer);
// }
