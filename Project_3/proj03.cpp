/*
Note: I used both open(), close(), read() from <fcntl.h> and <unistd.h> 
      as well as std::ifstream from <fstream> to read files.
      This is just to strengthen my understanding of file I/O in C++.
      In a real project, I would stick to one method for consistency.

      It is also mentioned in the project description that priority
      only matters at the start and has no impact in an ongoing run.
      Therefore, I did not re-sort the ready queue after going from blocked to ready.
*/
#include <iostream>
#include <string>
#include <queue>
#include <vector>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>
#include <deque>
#include <fstream>
#include <sstream>

struct Process{
    int pid;
    int priority;
    std::queue<std::string> instructions; //Use std::queue since it's FIFO
    int pc = 0; //Program counter
    bool halted = false;
};

struct BlockedProcess{
    Process* process;
    int remainingCycles;
    int addedCycle;
};

//Make a function to strip line (Kind off like python's strip())
std::string strip(const std::string& str){
    size_t first = str.find_first_not_of(' \n\t\r');
    if (first == std::string::npos) return ""; // All spaces
    size_t last = str.find_last_not_of(' \n\t\r');
    return str.substr(first, (last - first + 1));
}

bool isSysCall(const std::string &str, const std::string &prefix){
    if (str.size() < prefix.size()) return false;
    for (size_t i = 0; i < prefix.size(); ++i){
        if (str[i] != prefix[i]) return false;
    }

    return true;
}

int main(int argc, char* argv[]){
    if (argc < 2){
        std::cerr << "Usage: " << argv[0] << " <processN file>" << std::endl;
        return 1;
    }

    bool debug = false;
    if (argc >= 3 && std::string(argv[2]) == "-debug"){
        debug = true;
    }

    int N;
    try {
        N = std::stoi(argv[1]);
    } catch (...) {
        std::cerr << "Invalid number of processes: " << argv[1] << std::endl;
        return 1;
    }

    if (N <= 0) {
        std::cerr << "Number of processes must be positive." << std::endl;
        return 1;
    }

    std::vector<Process> processes;
    //Open files and read instructions
    for (int i = 1; i <= N; ++i){
        std::string filename = "process" + std::to_string(i);
        int fd = open(filename.c_str(), O_RDONLY);
        if (fd == -1){
            std::cerr << "Error opening file: " << filename << std::endl;
            return 1;
        }

        Process proc;
        proc.pid = i;
        proc.priority = i; //Initial priority is the same as pid

        char buffer[256];
        ssize_t bytesRead;
        std::string fileContent;

        while ((bytesRead = read(fd, buffer, sizeof(buffer) - 1)) > 0){
            buffer[bytesRead] = '\0';
            fileContent += buffer;
        }

        if (bytesRead == -1){
            std::cerr << "Error reading file: " << filename << std::endl;
            close(fd);
            return 1;
        }

        close(fd);

        // Split fileContent into lines
        size_t pos = 0;
        bool prioritySet = false;
        while ((pos = fileContent.find('\n')) != std::string::npos){
            std::string line = strip(fileContent.substr(0, pos));
            if (!line.empty()){
                if (!prioritySet){
                    try {
                        proc.priority = std::stoi(line);
                    } catch (...) {
                        std::cerr << "Invalid priority in file: " << filename << std::endl;
                        return 1;
                    }
                    prioritySet = true;
                } else {
                    proc.instructions.push(line);
                }
            }
            fileContent.erase(0, pos + 1);
        }
        // Add the last line if there's no newline at the end
        std::string lastLine = strip(fileContent);
        if (!lastLine.empty()){
            if (!prioritySet){
                try {
                    proc.priority = std::stoi(lastLine);
                } catch (...) {
                    std::cerr << "Invalid priority in file: " << filename << std::endl;
                    return 1;
                }
            } else {
                proc.instructions.push(lastLine);
            }
        }

        processes.push_back(proc);

        if (debug){
            std::cout << "Loaded " << filename
                      << " (pid=" << processes.back().pid 
                      << ", priority=" << processes.back().priority 
                      << ", instr=" << processes.back().instructions.size() 
                      << ")\n";
        }
    }

    //Create ready queue to be used in scheduling
    std::deque<Process*> readyQueue;
    for (auto &proc : processes){
        readyQueue.push_back(&proc);
    }
    //Sort ready queue by priority (higher number = higher priority)
    std::sort(readyQueue.begin(), readyQueue.end(), [](Process* a, Process* b){
        if (a->priority != b->priority) return a->priority > b->priority;
        return a->pid < b->pid; //If same priority, lower pid first
    });

    //Simulation loop
    std::vector<BlockedProcess> blockedQueue;
    Process* currentProcess = nullptr;
    int cycle = 0;
    int timer = 0;
    int total_halted = 0;
    const int TIME_INTERVAl = 5;

    std::ofstream logFile("LOG.txt", std::ios::trunc);
    if(!logFile.good()){
        std::cerr << "Error creating log file." << std::endl;
        return 1;
    }

    auto log = [&](int pid, const std::string &from, const std::string &to){
        logFile << "Cycle " << cycle << ": Process " << pid 
                << " transitioned from " << from << " to " << to << "\n";
    };

    //Main loop
    while (total_halted < N){
        ++cycle;

        //If no current process, pick one from ready queue
        if (!currentProcess && !readyQueue.empty()){
            currentProcess = readyQueue.front();
            readyQueue.pop_front();
            
            //If no instructions left, halt it
            if (currentProcess->instructions.empty()){
                currentProcess->halted = true;
                total_halted++;
                log(currentProcess->pid, "Ready", "Halted");
                currentProcess = nullptr;
            } else {
                log(currentProcess->pid, "Ready", "Running");
                timer = 0;
            }
        }

        //If there's a current process, execute its next instruction
        if (currentProcess){
            if (!currentProcess->instructions.empty()){
                std::string instr = currentProcess->instructions.front();
                currentProcess->instructions.pop();
                currentProcess->pc++;
                timer++;

                if (debug){
                    std::cout << "Cycle " << cycle << ": Process " << currentProcess->pid 
                              << " executing instruction: " << instr
                              << " | Process Counter: " << currentProcess->pc << "\n";
                }

                if (isSysCall(instr, "SYS_CALL")){
                    //Check for TERMINATE
                    if (instr == "SYS_CALL, TERMINATE"){
                        log(currentProcess->pid, "Running", "Halted");
                        currentProcess->halted = true;
                        ++total_halted;
                        currentProcess = nullptr;
                    } else { //Any other SYS_CALL
                        int blockCycles = 0;
                        // Parse the last token from the SYS_CALL line as an integer
                        // e.g. "SYS_CALL, NETWORK 3" -> 3
                        std::string s = strip(instr);
                        size_t pos = s.find_last_of(' ');
                        if (pos != std::string::npos){
                            std::string lastTok = s.substr(pos + 1);
                            try {
                                blockCycles = std::stoi(lastTok);
                            } catch (...) {
                                blockCycles = 0; // fallback if parse fails
                            }
                        }
                        if (blockCycles <= 0) blockCycles = 1; // ensure at least 1 cycle

                        log(currentProcess->pid, "Running", "Blocked");
                        blockedQueue.push_back({currentProcess, blockCycles, cycle});
                        currentProcess = nullptr;
                    }
                } else if (currentProcess->instructions.empty()){
                    //No more instructions, halt it
                    log(currentProcess->pid, "Running", "Halted");
                    currentProcess->halted = true;
                    ++total_halted;
                    currentProcess = nullptr;
                }

                //Timer preemption check
                if (currentProcess && timer >= TIME_INTERVAl){
                    log(currentProcess->pid, "Running", "Ready");
                    readyQueue.push_back(currentProcess);
                    currentProcess = nullptr;
                    timer = 0;
                }
        }
    }
    //Update blocked processes
    for (auto b = blockedQueue.begin(); b != blockedQueue.end(); ){
        b->remainingCycles--;
        if (b->remainingCycles <= 0){
            log(b->process->pid, "Blocked", "Ready");
            readyQueue.push_back(b->process);
            //Priority is only relevant at the start and has no impact in an ongoing run
            //=> No need to sort readyQueue again
            b = blockedQueue.erase(b);
        } else {
            ++b;
        }
    }
}

    std::cout << "Sucessfully loaded " << N << " processes.\n";
    return 0;
}