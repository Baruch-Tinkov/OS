#include <iostream>
#include <signal.h>
#include "signals.h"
#include "Commands.h"
#include <sys/wait.h>

using namespace std;

void ctrlCHandler(int sig_num) {
    std::cout << "smash: got ctrl-C" << std::endl;

    SmallShell &instance = SmallShell::getInstance();
    pid_t pid = instance.getForegroundPid();

    if (pid == -1) {    // In case no Command has been issued, or ctrl-C has already been just issued.
        return;
    }

    if (kill(pid, SIGKILL) == 0) {
        std::cout << "smash: process " << pid << " was killed" << std::endl;
        instance.setForegroundPid(-1);
    } else {
        if (errno == ESRCH) {   // No such process exists
            return;
        } else {
            perror("smash error: kill failed");
        }
    }    

/*
    int returnValue = waitpid(pid, NULL, WNOHANG);
    if (returnValue == -1) {
        perror("smash error: waitpid failed");
    }
    else if (returnValue == 0) {    // process still alive
        if (kill(pid, SIGKILL) == -1) {
            perror("smash error: kill failed");
            return;
        }
        std::cout << "smash: process " << pid << " was killed" << std::endl;
        instance.setForegroundPid(-1);
    }
*/
}
