//this is the first version of the Virtual Machine Code
//to assembly translator as is dictated by the Nand2Tetris course.
//This translator is from chapter 7 and assumes that no syntax errors are present in the code.
//It also does not initialize the SP to 256, or the LCL, THIS, THAT, etc. pointers.

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>

enum CommandType {
    C_ARITHMETIC,
    C_PUSH,
    C_POP,
    C_LABEL,
    C_GOTO,
    C_IF,
    C_FUNCTION,
    C_RETURN,
    C_CALL
};

enum ErrorCode {
    None,
    NoFilePath,
    TooManyArguments,
    FileDoesNotExist
};

std::string get_next_word(std::string* input) {
    if ((*input).contains(' ')) {
        std::string temp = (*input).substr(0, (*input).find(' '));
        (*input) = (*input).substr((*input).find(' ') + 1);
        return temp;
    }
    *input = "";
    return *input;
}

class Parser {
    private:
        int command_type;
        std::string argument1;
        std::string argument2;
        bool is_valid_code;
    public:
        Parser(std::string input) {
            std::string temp = "";
            bool ok_to_remove_spaces = true;
            for (int i = 0; i < input.length(); i++) {
                if ((input[i] == ' ' || input[i] == '\t' || input[i] == '\r') && ok_to_remove_spaces) {
                    continue;
                }
                if ((input[i] == '\t' || input[i] == '\r') && !ok_to_remove_spaces){
                    continue;
                }
                if (input[i] == '/' && i + 1 < input.length()) {
                    if (input[i + 1] == '/') {
                        break;
                    }
                }
                temp += input[i];
                ok_to_remove_spaces = false;
            }
            input = temp;
            if (input.length() == 0) {
                is_valid_code = false;
                return;
            }
            std::string command = get_next_word(&input);
            if (command == "push") {
                command_type = CommandType::C_PUSH;
                argument1 = get_next_word(&input);
                argument2 = get_next_word(&input);
            }
            else if (command == "pop") {
                command_type = CommandType::C_POP;
                argument1 = get_next_word(&input);
                argument2 = get_next_word(&input);
            }
            else if (command == "add" || command == "sub" || command == "neg" || command == "eq" || command == "gt" || command == "lt" || command == "and" || command == "or" || command == "not") {
                command_type = CommandType::C_ARITHMETIC;
                argument1 = command;
                argument2 = "";
            }
            is_valid_code = true;
            return;
        }
        int get_command_type() {
            return command_type;
        }
        std::string get_argument1() {
            return argument1;
        }
        std::string get_argument2() {
            return argument2;
        }
        bool is_valid() {
            return is_valid_code;
        }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Please append file path. The command should look like:\tthis_file.exe \"Global_File_Path\"\n";
        return ErrorCode::NoFilePath;
    }
    if (argc > 2) {
        std::cerr << "Too many arguments appended. The command should look like:\tthis_file.exe \"Global_File_Path\"\n";
        return ErrorCode::TooManyArguments;
    }
    char* input_path = argv[1];
    std::ifstream vmc_file(input_path);
    if (!vmc_file.is_open()) {
        std::cerr << "Could not open file with file path: " << input_path << '\n';
        return ErrorCode::FileDoesNotExist;
    }
    std::string current_line;
    while (std::getline(vmc_file, current_line)) {
        Parser current_instruction = {current_line};
        if (!current_instruction.is_valid()) continue;

        

    }
    return ErrorCode::None;
}
