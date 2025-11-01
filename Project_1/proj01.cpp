#include <iostream>
#include <cstring> //for strlen
#include <cmath> //for pow()
#include <cstdint> //for int64_t

bool isHexaDecimal(const char* str){
    if (str == nullptr || strlen(str) == 0) return false;
    for (size_t i = 0; i < strlen(str); i++) {
        if (!((str[i] >= 48 && str[i] <= 57) || (str[i] >= 65 && str[i] <= 70) || (str[i] >= 97 && str[i] <= 102))) return false;
    }
    return true;
}

int main(int argc, char* argv[]){
    if (argc < 2) {
        std::cout << "Error: No Address!" << std::endl;
        return 1;
    }

    if (!isHexaDecimal(argv[1])){
        std::cout << "Error: Wrong Address, input provided is NOT a hexadecimal (0-9, A-F, a-f)" << std::endl;
        return 1;
    }

    size_t length = strlen(argv[1]);

    int size = length * 4;

    if (size > 32){
        std::cout << "Error: Address Size too big (must be <= 32 bits)" << std::endl;
        return 1;
    }

    std::cout << "Address Size: " << size << " bits" << std::endl;
    std::cout << "Memory Size: " << int64_t(pow(2,size)) << " bytes" << std::endl;

    return 0;
    }