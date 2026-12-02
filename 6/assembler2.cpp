//this is the second version of the assembler where I try to use classes
//and try to have more support for error handdling.
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <sstream>
#include <bitset>
#include <filesystem>
#include <algorithm>
#include <vector>

struct Line {
    std::string instruction;
    unsigned global_line_num;
    int instruction_type;
};

class CleanInstructions {
    private:
        std::vector<Line> cleaned_instructions_list = {};
        unsigned index = 0;
    public:
        CleanInstructions() {};
        bool push(std::string line, unsigned line_num, int type) {
            if (cleaned_instructions_list.size() > 32767) {
                return false;
            }
            cleaned_instructions_list.push_back({line, line_num, type});
            return true;
        }
        int get_size() {
            return cleaned_instructions_list.size();
        }
        bool getline(Line* current) {
            if (current != nullptr && cleaned_instructions_list.size() > index) {
                *current = cleaned_instructions_list[index];
                index++;
                return true;
            }
            return false;
        }
};

class Cleaning {
    private:
        std::string cleaned_line = "";
        bool is_valid_line = true; //if it is only an instruction or a blanc line, is set to false.
    public:
        Cleaning(const std::string& current_line) {
            int current_line_length = current_line.length();
            for (int i = 0; i < current_line_length; i++) {
                char current_char = current_line[i];
                if (current_char == ' ' || current_char == '\t' || current_char == '\r') {
                    continue;
                }
                if (current_char == '/' && i < current_line_length - 1) {
                    if (current_line[i + 1] == '/') {
                        break;
                    }
                }
                cleaned_line += current_char;
            }
            if (cleaned_line.length() < 1) {
                is_valid_line = false;
                return;
            }
        }
        bool is_valid() const {
            return is_valid_line;
        }
        const std::string& get_line() const {
            return cleaned_line;
        }
};

enum ErrorCode {
    none = 0,
    NoFileDetected = 1,
    WrongFilePath = 2,
    InvalidLabelSyntax = 3,
    InvalidAInstruction = 4,
    DuplicateLabel = 5,
    InvalidVariableName = 6,
    InvalidRegisterSyntax = 7,
    InvalidCompSyntax = 8,
    InvalidJumpSyntax = 9,
    TooManyArguments = 10,
    InvalidCInstruction = 11
};

enum InstructionType {
    ATypeInstruction = 0,
    CTypeInstruction = 1
};

int main (int argc, char* argv[]) {
    std::unordered_map<std::string, int> symbol_duplicate_check;
    std::unordered_map<std::string, int> symbol_table = {
        {"R0", 0},  {"R1", 1},  {"R2", 2},  {"R3", 3}, 
        {"R4", 4},  {"R5", 5},  {"R6", 6},  {"R7", 7},
        {"R8", 8},  {"R9", 9},  {"R10", 10},{"R11", 11},
        {"R12", 12},{"R13", 13},{"R14", 14},{"R15", 15},
        {"SP", 0},  {"LCL", 1}, {"ARG", 2}, {"THIS", 3},
        {"THAT", 4},{"SCREEN", 16384},      {"KBD", 24576},
    };
    std::unordered_map<std::string, std::string> dest_table = {
        {"",    "000"}, {"M",   "001"}, {"D",   "010"}, {"MD",  "011"}, 
        {"A",   "100"}, {"AM",  "101"}, {"AD",  "110"}, {"AMD", "111"}
    };
    std::unordered_map<std::string, std::string> comp_table = {
        {"0",   "0101010"}, {"1",   "0111111"}, {"-1",  "0111010"}, {"D",   "0001100"},
        {"A",   "0110000"}, {"!D",  "0001101"}, {"!A",  "0110001"}, {"-D",  "0001111"},
        {"-A",  "0110011"}, {"D+1", "0011111"}, {"A+1", "0110111"}, {"D-1", "0001110"},
        {"A-1", "0110010"}, {"D+A", "0000010"}, {"D-A", "0010011"}, {"A-D", "0000111"},
        {"D&A", "0000000"}, {"D|A", "0010101"}, {"M",   "1110000"}, {"!M",  "1110001"},
        {"-M",  "1110011"}, {"M+1", "1110111"}, {"M-1", "1110010"}, {"D+M", "1000010"},
        {"D-M", "1010011"}, {"M-D", "1000111"}, {"D&M", "1000000"}, {"D|M", "1010101"}
    };
    std::unordered_map<std::string, std::string> jump_table = {
        {"", "000"},    {"JGT", "001"},
        {"JEQ", "010"}, {"JGE", "011"},
        {"JLT", "100"}, {"JNE", "101"},
        {"JLE", "110"}, {"JMP", "111"}
    };

    if (argc < 2) {
        std::cerr << "Please append Global file path\nThe command should look like:\tthis_file.exe \"Global_File_Path\"\n";
        return ErrorCode::NoFileDetected;
    }
    else if (argc > 2) {
        std::cerr << "To many arguments appended.\nThe command should look like:\tthis_file.exe \"Global_File_Path\"\n";
        return ErrorCode::TooManyArguments;
    }
    char* input_path = argv[1];
    std::ifstream asm_file(input_path);
    if (!asm_file.is_open()) {
        std::cerr << "File does not exist:\t" << input_path << '\n';
        return ErrorCode::WrongFilePath;
    }
    
    //pass1
    std::string current_line;
    std::string cleaned_line;
    CleanInstructions cleaned_list = {};
    unsigned line_num = 0;
    while (std::getline(asm_file, current_line)) {
        line_num++;
        //cleaning and skipping comments.
        Cleaning line = {current_line};
        if (!line.is_valid()) {
            continue;
        }
        cleaned_line = line.get_line();
        //check if its valid a label
        if (cleaned_line[0] == '(') {
            if (cleaned_line.back() != ')') {                    
                std::cerr << "Invalid Label Syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll Labels must end with a closing parenthesis ')'.\n";
                return ErrorCode::InvalidLabelSyntax;
            }
            if (cleaned_line.length() <= 2) {
                std::cerr << "Invalid Label Syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll Labels must be named\n";
                return ErrorCode::InvalidLabelSyntax;
            }
            if (cleaned_line[1] <= '9' && cleaned_line[1] >= '0') {
                std::cerr << "Invalid Label Syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nLabel names cannot start with numbers 0-9.\n";
                return ErrorCode::InvalidLabelSyntax;
            }
            std::string symbol = cleaned_line.substr(1, cleaned_line.length() - 2);
            if (symbol_duplicate_check.contains(symbol)) {
                std::cerr << "Duplicate Label: " << symbol << " at line: " << std::to_string(symbol_duplicate_check[symbol]) << " and " << line_num << "\nDuplicate Label Declarations are not allowed.\n";
                return ErrorCode::DuplicateLabel;
            }
            char current_char;
            for (int i = 1; i < cleaned_line.length() - 1; i++) {
                current_char = cleaned_line[i];
                if ((current_char <= '9' && current_char >= '0') || (current_char <= 'Z' && current_char >= 'A') || (current_char <= 'z' && current_char >= 'a') || current_char == '_' || current_char == '.' || current_char == '$' || current_char == ':') {
                    continue;
                }
                std::cerr << "Illegal Character(s) in: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAllowed characters: a-z, A-Z, 0-9, _, ., $, and :. \n";
                return ErrorCode::InvalidLabelSyntax;
            }
            symbol_table[symbol] = cleaned_list.get_size();
            symbol_duplicate_check[symbol] = line_num;
            continue;
        }
        //checks if its a valid A-Instrcution
        if (cleaned_line[0] == '@') {
            if (cleaned_line.length() < 2) {
                std::cerr << "The A type instruction: " << cleaned_line << " at line: "<< std::to_string(line_num) << "\nAll A-Type Instruction must contain some sort of number or variable name.\n";
                return ErrorCode::InvalidAInstruction;
            }
            if (cleaned_line[1] <= '9' && cleaned_line[1] >= '0') {
                for (int i = 2; i < cleaned_line.length(); i++) {
                    if (cleaned_line[i] <= '9' && cleaned_line[i] >= '0') {
                        continue;
                    }
                    std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll A-Type Instruction must be composed of a variable name (cannot start with a number) or a valid number.\n";
                    return ErrorCode::InvalidAInstruction;
                }
                if (cleaned_line.length() > 6) {
                    std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nA-Type Instruction that have numbers must be in the range: 0-32767.\n";
                    return ErrorCode::InvalidAInstruction;
                }
                if ((std::stoi(cleaned_line.substr(1)) > 32767)) {
                    std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nA-Type Instruction that have numbers must be in the range: 0-32767.\n";
                    return ErrorCode::InvalidAInstruction;
                }
            }
            else {
                char current_char;
                for (int i = 1; i < cleaned_line.length(); i++) {
                    current_char = cleaned_line[i];
                    if ((current_char <= '9' && current_char >= '0') || (current_char <= 'Z' && current_char >= 'A') || (current_char <= 'z' && current_char >= 'a') || current_char == '_' || current_char == '.' || current_char == '$' || current_char == ':') {
                        continue;
                    }
                    std::cerr << "Illegal Character(s) in: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAllowed characters: a-z, A-Z, 0-9, _, ., $, and :.\n";
                    return ErrorCode::InvalidAInstruction;
                }
            }
            cleaned_list.push(cleaned_line, line_num, InstructionType::ATypeInstruction);
            continue;
        }
        //checks if its a valid C-Instruction
        if (!(cleaned_line.contains('=') || cleaned_line.contains(';'))) {
            std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll C-Type Instruction must have some sort of operation or jump operand.\n";
            return ErrorCode::InvalidCInstruction;
        }
        cleaned_list.push(cleaned_line, line_num, InstructionType::CTypeInstruction);
    }