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

class Translator {
    private:
        std::string comment;
        std::string asm_instructions;
        bool is_valid_command = true;
        int eq_command_cnt = 0;
        int lt_command_cnt = 0;
        int gt_command_cnt = 0;
    public:
        void TranslateVMtoASM(int CommandType, std::string Argument1, std::string Argument2) {
            switch(CommandType) {
            case CommandType::C_ARITHMETIC:
                comment = "\t//" + Argument1 + '\n';
                asm_instructions = "@SP\nM=M-1\nA=M\nD=M\nA=A-1\n";
                if (Argument1 == "add") {
                    asm_instructions += "M=D+M\n";
                    return;
                }
                else if (Argument1 == "sub") {
                    asm_instructions += "M=D-M\n";
                    return;
                }
                else if (Argument1 == "and") {
                    asm_instructions += "M=D&M\n";
                    return;
                }
                else if (Argument1 == "or") {
                    asm_instructions += "M=D|M\n";
                    return;
                }
                asm_instructions = "@SP\nA=M-1\n";
                if (Argument1 == "neg") {
                    asm_instructions += "M=-M\n";
                    return;
                }
                else if (Argument1 == "not") {
                    asm_instructions += "M=!M\n";
                    return;
                }
                asm_instructions = "@SP\nM=M-1\nA=M\nD=M\nA=A-1\nD=M-D\nM=-1\n";
                if (Argument1 == "eq") {
                    asm_instructions += "@$eq.end." + std::to_string(eq_command_cnt) + "$\n";
                    asm_instructions += "D;JEQ\n@SP\nA=M-1\nM=0\n";
                    asm_instructions += "($eq.end." + std::to_string(eq_command_cnt) + "$)\n";
                    eq_command_cnt++;
                    return;
                }
                else if (Argument1 == "lt") {
                    asm_instructions += "@$lt.end." + std::to_string(lt_command_cnt) + "$\n";
                    asm_instructions += "D;JLT\n@SP\nA=M-1\nM=0\n";
                    asm_instructions += "($lt.end." + std::to_string(lt_command_cnt) + "$)\n";
                    lt_command_cnt++;
                    return;
                }
                else if (Argument1 == "gt") {
                    asm_instructions += "@$gt.end." + std::to_string(gt_command_cnt) + "$\n";
                    asm_instructions += "D;JGT\n@SP\nA=M-1\nM=0\n";
                    asm_instructions += "($gt.end." + std::to_string(gt_command_cnt) + "$)\n";
                    gt_command_cnt++;
                    return;
                }
                is_valid_command = false;
                break;
            case CommandType::C_PUSH:

                break;
            case CommandType::C_POP:

                break;
            default:
                is_valid_command = false;
                break;
            }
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
