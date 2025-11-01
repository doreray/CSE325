/* Edge cases:
    - Not exactly 2 files (done) (passed)
    - -a and -t together (done) (passed)
    - not "a", "t" or "b" after "-" (done) (passed)
    - buffer size not provided after -b (done) (passed)
    - Same input and output file (done) (passed)
    - Buffer == 0 (done) (passed)
    - Repetition of an option (done) (passed)

    Correct Actions:
    destination doesn't exist => -a and -t still works by creating a new file
*/

#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <vector>
#include <cerrno>
#include <sys/stat.h>

int main(int argc, char* argv[]){
    size_t buffer_size = 64; //Default buffer size if not provided
    bool option_a = false;
    bool option_t = false;
    bool option_b = false;
    std::vector<std::string> files;

    for (int i = 1; i < argc; i++){
        std::string str = argv[i];
        if (str[0] == '-' && str.size() > 0){ //Option flag
            if(str[1] == 'a'){
                if(option_a){
                    std::cerr << "There are more than 1 instances of -a in the command line" << std::endl;
                    return 1;
                }
                option_a = true;
            }
            else if (str[1] == 't'){
                if(option_t){
                    std::cerr << "There are more than 1 instances of -t in the command line" << std::endl;
                    return 1;
                }
                option_t = true;
            }
            else if (str[1] == 'b'){
                if(option_b){
                    std::cerr << "There are more than 1 instances of -b in the command line" << std::endl;
                    return 1;
                }
                //Edge Case: If -b is at the end of the command line (No buffer size is given)
                if (i+1 >= argc){
                    std::cerr << "Error: Option -b requires a buffer size after it" << std::endl;
                    return 1; //error
                }

                //Try to change argument provided after -b to int
                try{
                    int temp_buffer_size = std::stoi(argv[i+1]);
                    if (temp_buffer_size <= 0) throw std::invalid_argument("zero_or_negative");
                    buffer_size = static_cast<size_t>(temp_buffer_size);
                }
                //If non-positive or not a number
                catch (const std::exception& e){
                    std::cerr << "Error: Buffer size provided is not valid (not a positive number)" << std::endl;
                    return 1;
                }

                option_b = true;
                i++; //Skip past the buffer size so that it's not treated as a file
            }
            //Not a, b, or t
            else {
                std::cerr << "Error: Invalid Option, must be -a, -b or -t" << std::endl;
                return 1;
            }
        }
        //Not a flag (a file)
        else{
            files.push_back(str);
        }
    }

    //Take care of errors after parsing
    if (files.size() != 2){
       std::cerr << "Error: Must have exactly 2 files (A source and destination file)" << std::endl;
       return 1;
    }
    if (option_a && option_t){
        std::cerr << "Error: Cannot do option \"-a\" and \"-t\" at the same time" <<std::endl;
        return 1;
    }
    if (files[0] == files[1]){
        std::cerr << "Error: Cannot have the same source and destination file" << std::endl;
        return 1;
    }

    std::string src = files[0];
    std::string dest = files[1];

    int src_fd = open(src.c_str(), O_RDONLY);
    if (src_fd == -1){
        std::cerr << "Error: Cannot open source file" << std::endl;
        return 1;
    }

    int dest_flags;
    if (option_a) dest_flags = O_WRONLY | O_CREAT | O_APPEND;
    else if (option_t) dest_flags = O_WRONLY | O_CREAT | O_TRUNC;
    else dest_flags = O_WRONLY | O_CREAT | O_EXCL;

    mode_t mode = S_IRUSR | S_IWUSR;

    int dest_fd = open(dest.c_str(), dest_flags, mode);
    if (dest_fd == -1){
        std::cerr << "Error: There was a problem when opening destination file" << std::endl;
        close(src_fd);
        return 1;
    }

    //Read/write loop from src to dest
    //A sequence/chunk of bytes to transfer data more efficient
    char* buf = new char[buffer_size];
    ssize_t file_read;
    while ((file_read = read(src_fd, buf, buffer_size)) > 0) {
        ssize_t need_write = file_read;
        char* write_buf = buf;

        while(need_write > 0){
            ssize_t file_write = write(dest_fd, write_buf, need_write);
            if (file_write == -1){
                std::cerr << "Error: There was a problem when writing to destination file" << std::endl;
                delete[] buf;
                close(src_fd);
                close(dest_fd);
                return 1;
            }

            need_write -= file_write;
            write_buf += file_write;
        }
    }
    if (file_read == -1){
        std::cerr << "Error: There was a problem when reading source file" << std::endl;
        delete[] buf;
        close(src_fd);
        close(dest_fd);
        return 1;
    }

    delete[] buf;
    close(src_fd);
    close(dest_fd);
    return 0;
}