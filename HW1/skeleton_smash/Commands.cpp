#include <unistd.h>
#include <string.h>
#include <iostream>
#include <sstream>
#include <sys/wait.h>
#include <iomanip>
#include <regex>
#include <fcntl.h>
#include <dirent.h>
#include <sys/syscall.h>
#include "Commands.h"
#include <sys/stat.h>

using namespace std;

const std::string WHITESPACE = " \n\r\t\f\v";

#if 0
#define FUNC_ENTRY()  \
  cout << __PRETTY_FUNCTION__ << " --> " << endl;

#define FUNC_EXIT()  \
  cout << __PRETTY_FUNCTION__ << " <-- " << endl;
#else
#define FUNC_ENTRY()
#define FUNC_EXIT()
#endif

/* @returns Copy of str in the form of a mutable C-style string. */
char* copyString(const char *str) {
  if (str == nullptr) {
    return nullptr;
  }
  int sizeOfStr;
  for (sizeOfStr = 0 ; str[sizeOfStr] != '\0' ; sizeOfStr++);
  sizeOfStr++;
  char* copyOfStr = new char[sizeOfStr];
  for (int i = 0 ; i < sizeOfStr ; i++) {
    copyOfStr[i] = str[i];
  }
  return copyOfStr;
}

string _ltrim(const std::string &s) {
  size_t start = s.find_first_not_of(WHITESPACE);
  return (start == std::string::npos) ? "" : s.substr(start);
}

string _rtrim(const std::string &s) {
  size_t end = s.find_last_not_of(WHITESPACE);
  return (end == std::string::npos) ? "" : s.substr(0, end + 1);
}

string _trim(const std::string &s) {
  return _rtrim(_ltrim(s));
}

int _parseCommandLine(const char *cmd_line, char **args) {
  FUNC_ENTRY()
  int i = 0;
  std::istringstream iss(_trim(string(cmd_line)).c_str());
  for (std::string s; iss >> s;) {
    args[i] = (char *) malloc(s.length() + 1);
    memset(args[i], 0, s.length() + 1);
    strcpy(args[i], s.c_str());
    args[++i] = NULL;
  }
  return i;

  FUNC_EXIT()
}

bool _isBackgroundCommand(const char *cmd_line) {
  const string str(cmd_line);
  return str[str.find_last_not_of(WHITESPACE)] == '&';
}

void _removeBackgroundSign(char *cmd_line) {
  const string str(cmd_line);
  // find last character other than spaces
  std::size_t idx = str.find_last_not_of(WHITESPACE);
  // if all characters are spaces then return
  if (idx == string::npos) {
    return;
  }
  // if the command line does not end with & then return
  if (cmd_line[idx] != '&') {
    return;
  }
  // replace the & (background sign) with space and then remove all tailing spaces.
  cmd_line[idx] = ' ';
  // truncate the command line string up to the last non-space character
  cmd_line[str.find_last_not_of(WHITESPACE, idx) + 1] = 0;
}

// TODO: Add your implementation for classes in Commands.h 




/* ================== Command Start ================== */

/* @returns The number of segments in cmd_line */
int segmentCommandAndRemoveBackgroundSign(const char *cmd_line, char **targetArray) {
  for (int i = 0 ; i < COMMAND_MAX_ARGS ; ++i) {
    targetArray[i] = nullptr;
  }
  char *cmdCopy = copyString(cmd_line);
  _removeBackgroundSign(cmdCopy);
  return _parseCommandLine(cmdCopy, targetArray);
}


Command::Command(const char *cmd_line, bool isAliasedCommand, const char *aliasedCommand) :
  m_originalCommand(copyString(cmd_line)),
  m_segmentedCommand(nullptr),
  m_sizeOfSegmentedCommand(0),
  m_isBackgroundCommand(_isBackgroundCommand(cmd_line)),
  m_pid(getpid()),
  m_isAliasedCommand(isAliasedCommand),
  m_aliasedCommand(aliasedCommand)
{
  m_segmentedCommand = new char*[COMMAND_MAX_ARGS];
  m_sizeOfSegmentedCommand = segmentCommandAndRemoveBackgroundSign(cmd_line, m_segmentedCommand);
  //std::cout << "Command created with original command: " << m_originalCommand << std::endl; //////////////////////////////////////////////////////////////////////////////////////
}


Command::~Command() {
  if (m_segmentedCommand != nullptr) {
    for (int i = 0 ; (m_segmentedCommand[i] != nullptr) && (i < COMMAND_MAX_ARGS) ; ++i) {
      delete[] m_segmentedCommand[i];
    }
    delete[] m_segmentedCommand;
  }
}


const char* Command::getOriginalCommand() const {
  return m_originalCommand;
}


pid_t Command::getPid() const {
  return m_pid;
}

void Command::setPid(pid_t pid) {
  m_pid = pid;
}

bool Command::isAliased() const {
  return m_isAliasedCommand;
}

void Command::setAlias(bool isAliasedCommand) {
  m_isAliasedCommand = isAliasedCommand;
}

void Command::setAliasedCommand(const char* aliasedCommand) {
  m_aliasedCommand = aliasedCommand;
}

const char *Command::getAliasedCommand() const {
  return m_aliasedCommand;
}

/* ================== Command End ================== */





/* ================== BuiltInCommand Start ================== */

BuiltInCommand::BuiltInCommand(const char *cmd_line) :
  Command(cmd_line),
  m_commandWithoutBackgroundSign(nullptr)
{
  /*
  m_commandWithoutBackgroundSign = copyString(cmd_line);
  _removeBackgroundSign(m_commandWithoutBackgroundSign);
  m_sizeOfSegmentedCommand = segmentCommand(m_commandWithoutBackgroundSign, m_segmentedCommand);
  */
  m_isBackgroundCommand = false;
}


BuiltInCommand::~BuiltInCommand() {
  delete[] m_commandWithoutBackgroundSign;
}

/* ================== BuiltInCommand End ================== */





/* ================== ExternalCommand Start ================== */

bool hasPathPrefix(const char *command) {
  int length = 0;
  while (command[length++] != '\0');

  if (length == 0) {
    return false;
  }
  if (command[0] == '/') {
    return true;
  }
  if (length == 1) {
    return false;
  }
  if (command[0] == '.' && command[1] == '/') {
    return true;
  }
  if (length == 2) {
    return false;
  }
  if (command[0] == '.' && command[1] == '.' && command[2] == '/') {
    return true;
  }
  return false;
}


bool isComplexCommand(const char *cmd_line) {
  const string str(cmd_line);
  return ((str.find_first_of('*') != std::string::npos) || 
          (str.find_first_of('?') != std::string::npos));
}


ExternalCommand::ExternalCommand(const char *cmd_line) :
  Command(cmd_line)
{}

/* TO DO: ADD SUPPORT FOR BACKGROUND PROCESSES */
void ExternalCommand::execute() {
  pid_t pid = fork();
  if (pid < 0) {  // fork failed
    perror("smash error: fork failed");
    return;
  } else if (pid == 0) {  // child process
    setpgrp();  // changes the child's group id. Still not sure why we need it.

    if (isComplexCommand(m_originalCommand)) {
      char *const complexCommandSegments[] = {copyString("/bin/bash"), 
                                              copyString("-c"), 
                                              copyString(m_originalCommand),
                                              nullptr};
      if (execv(complexCommandSegments[0], complexCommandSegments) == -1) {
        perror("smash error: execv failed");
        exit(1);
      }
    }

    if (hasPathPrefix(m_segmentedCommand[0])) {     // has a path prefix: Use execv()
      if (execv(m_segmentedCommand[0], m_segmentedCommand) == -1) {
        perror("smash error: execv failed");
        exit(1);
      }
    } else {  // doesn't have a path prefix: Use execvp()
      if (execvp(m_segmentedCommand[0], m_segmentedCommand) == -1) {
        perror("smash error: execv failed");
        exit(1);
      }
    }
  } else {  // parent process
    this->setPid(pid);  // update this pid to hold the child's pid (the one that's actually executing the command)
    if (m_isBackgroundCommand) {    // don't wait() if it's a background process
      SmallShell::getInstance().getJobsList()->addJob(this);
    } else {
      SmallShell::getInstance().setForegroundPid(pid);
      if (waitpid(pid, NULL, 0) == -1) {
        perror("smash error: waitpid failed");
      }
    }
  }
}

/* ================== ExternalCommand End ================== */




/* ================== chprompt Start ================== */

ChangePromptCommand::ChangePromptCommand(const char *cmd_line) :
  BuiltInCommand(cmd_line),
  m_currentPrompt(m_defaultPrompt)
{
  m_currentPrompt = SmallShell::getInstance().getPrompt();
}


void ChangePromptCommand::execute() {
  if (m_sizeOfSegmentedCommand <= 1) { // If the command doesn't contain a new prompt.
    m_currentPrompt = m_defaultPrompt;
  } else {
    m_currentPrompt = m_segmentedCommand[1];
  }
  SmallShell::getInstance().setPrompt(m_currentPrompt);
}

/* ================== chprompt End ================== */





/* ================== showpid Start ================== */

ShowPidCommand::ShowPidCommand(const char *cmd_line) :
  BuiltInCommand(cmd_line)
{}

void ShowPidCommand::execute() {
  std::cout << "smash pid is " << SmallShell::getInstance().getPid() << std::endl;
}

/* ================== showpid End ================== */





/* ================== pwd Start ================== */

GetCurrDirCommand::GetCurrDirCommand(const char *cmd_line) :
  BuiltInCommand(cmd_line)
{}

void GetCurrDirCommand::execute() {
  std::cout << SmallShell::getInstance().getCurrentWorkingDirectory() << std::endl;
}

/* ================== pwd End ================== */





/* ================== cd Start ================== */

ChangeDirCommand::ChangeDirCommand(const char *cmd_line) :
  BuiltInCommand(cmd_line)
{}

void ChangeDirCommand::execute() {
  if (m_sizeOfSegmentedCommand > 2) {
    std::cerr << "smash error: cd: too many arguments" << std::endl;
    return;
  }
  else if (m_sizeOfSegmentedCommand == 1) {  //No argument was provided.
    return;
  }

  std::string pathName(m_segmentedCommand[1]);
  SmallShell &shell = SmallShell::getInstance();
  std::string oldPath = shell.getOldWorkingDirectory();
  std::string currentPath = shell.getCurrentWorkingDirectory();
  if (pathName.compare("-") == 0) {
    if (oldPath.compare("") == 0) {
      std::cerr << "smash error: cd: OLDPWD not set" << std::endl;
      return;
    }
    if (shell.changeWorkingDirectory(oldPath.c_str()) != 0) {
      std::cout << "Path: " << m_segmentedCommand[1] << std::endl;
      perror("smash error: chdir failed");
    } else {
      shell.setOldWorkingDirectory(currentPath);
    }
  } else {
    if (shell.changeWorkingDirectory(m_segmentedCommand[1]) != 0) {
      perror("smash error: chdir failed");
    } else {
      shell.setOldWorkingDirectory(currentPath);
    }
  }
}

/* ================== cd End ================== */




/* ================== fg Start ================== */

ForegroundCommand::ForegroundCommand(const char *cmd_line, JobsList *jobs) : 
  BuiltInCommand(cmd_line),
  m_jobsList(jobs)
{}


void ForegroundCommand::execute() {
  if (m_sizeOfSegmentedCommand > 2) {
    std::cerr << "smash error: fg: invalid arguments" << std::endl;
    return;
  }
  else if (m_sizeOfSegmentedCommand == 1) {
    JobsList::JobEntry *lastJob = m_jobsList->getLastJob();
    if (lastJob == nullptr) {
      std::cerr << "smash error: fg: jobs list is empty" << std::endl;
      return;
    }
    /* Bring the job with the maximal job id to the foreground */
    moveToForeground(lastJob->getJobId());
  }
  else if (m_sizeOfSegmentedCommand == 2) {
    int jobId = -1;
    try {
      jobId = stoi(m_segmentedCommand[1]);
    } catch(const std::exception& e) {
      std::cerr << "smash error: fg: invalid arguments" << std::endl;
      return;
    }
    if (jobId < 1) {
      std::cerr << "smash error: fg: invalid arguments" << std::endl;
      return;
    }
    /* Bring the job with jobId to the foreground */
    moveToForeground(jobId);
  }
}


void ForegroundCommand::moveToForeground(int jobId) {
  JobsList::JobEntry *job = m_jobsList->getJobById(jobId);
  if (job == nullptr) {
    std::cerr << "smash error: fg: job-id " 
              << jobId 
              << " does not exist" << std::endl;
    return;
  }

  pid_t pid = job->getPid();
  const Command *command = job->getCommand();
  std::cout << (command->isAliased() ? command->getAliasedCommand() : command->getOriginalCommand())
            << ' ' 
            << pid << std::endl;
  SmallShell::getInstance().setForegroundPid(pid);
  if (waitpid(pid, NULL, 0) == -1) {
    perror("smash error: waitpid failed");
    return;
  }
  m_jobsList->removeJobById(jobId);
  //m_jobsList->removeFinishedJobs();
}

/* ================== fg End ================== */





/* ================== quit Start ================== */

QuitCommand::QuitCommand(const char *cmd_line, JobsList *jobs) :
  BuiltInCommand(cmd_line),
  m_jobsList(jobs)
{}


void QuitCommand::execute() {
  if (m_sizeOfSegmentedCommand >= 2) {
    std::string argumet(m_segmentedCommand[1]);
    if (argumet.compare("kill") == 0) {
      m_jobsList->killAllJobs();
    }
  }
  exit(0);
}

/* ================== quit End ================== */





/* ================== kill Start ================== */

KillCommand::KillCommand(const char *cmd_line, JobsList *jobs) :
  BuiltInCommand(cmd_line),
  m_jobsList(jobs)
{}


void KillCommand::execute() {
  if (m_sizeOfSegmentedCommand != LEGAL_COMMAND_SIZE) {
    std::cerr << "smash error: kill: invalid arguments" << std::endl;
    return;
  }

  std::string firstArgument(m_segmentedCommand[1]);
  std::string secondArgument(m_segmentedCommand[2]);
  if (firstArgument[0] != '-') {
    std::cerr << "smash error: kill: invalid arguments" << std::endl;
    return;
  }
  firstArgument.erase(0, 1);  // remove the '-' sign from the first argument

  int signalNumber, jobId;
  try {
    signalNumber = stoi(firstArgument);
    jobId = stoi(secondArgument);
  } catch(const std::exception& e) {
    std::cerr << "smash error: kill: invalid arguments" << std::endl;
    return;
  }

/*
  if (signalNumber < 0 || signalNumber > 31) {
    std::cerr << "smash error: kill: invalid arguments" << std::endl;
    return;
  }
*/

  if (jobId < 1) {
    std::cerr << "smash error: kill: invalid arguments" << std::endl;
    return;
  }

  JobsList::JobEntry *job = m_jobsList->getJobById(jobId);
  if (job == nullptr) {
    std::cerr << "smash error: kill: job-id " 
              << jobId 
              << " does not exist" << std::endl;
    return;
  }

  // Only at this point we can be sure that the command has legal arguments
  // For some reason they still want us to print, even if the signal number is illegal

  pid_t JobPid = job->getPid();
  std::cout << "signal number " 
        << signalNumber
        << " was sent to pid " << JobPid << std::endl;

  if (kill(JobPid, signalNumber) == -1) {
    perror("smash error: kill failed");
  } else {

  }
}

/* ================== kill End ================== */





/* ================== alias Start ================== */

bool legalAliasFormat(const std::string &command) {
  std::regex aliasRegex("^alias [a-zA-Z0-9_]+='[^']*'$");
  return std::regex_match(command, aliasRegex);
}


void extractAliasAndCommand(const char *cmd_line, std::string *alias, std::string *command) {
  int firstIndex = 6;  //skip "alias " in the command

  int equalsSignIndex = firstIndex;
  while (cmd_line[equalsSignIndex] != '=') {
    equalsSignIndex++;
  };

  int firstQuoteIndex = equalsSignIndex-- + 2;

  int secondQuoteIndex = firstQuoteIndex;
  while (cmd_line[secondQuoteIndex] != '\'') {
    secondQuoteIndex++;
  }
  secondQuoteIndex--;

  std::string temp(cmd_line);
  *alias = temp.substr(firstIndex, (equalsSignIndex - firstIndex + 1));
  *command = temp.substr(firstQuoteIndex, (secondQuoteIndex - firstQuoteIndex + 1));
}


aliasCommand::aliasCommand(const char *cmd_line) :
  BuiltInCommand(cmd_line)
{}


void aliasCommand::execute() {
  if (m_sizeOfSegmentedCommand == 1) {
    SmallShell::getInstance().printAliases();
    return;
  }

  
  char *temp = copyString(m_originalCommand);
  _removeBackgroundSign(temp);
  std::string commandAsString(temp);
  commandAsString = _trim(commandAsString);
  m_originalCommand = copyString(commandAsString.c_str());
  delete[] temp;

  if (!legalAliasFormat(commandAsString)) {
    std::cerr << "smash error: alias: invalid alias format" << std::endl;
    return;
  }

  /* At this point the formatting is correct */
  std::string alias, command;
  extractAliasAndCommand(m_originalCommand, &alias, &command);

  std::string cmd_s = _trim(std::string(command.c_str()));
  std::string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));

  SmallShell &instance = SmallShell::getInstance();
  if (instance.isLegalCommand(alias) || instance.aliasExists(alias)) {
    std::cerr <<"smash error: alias: "<< alias <<" already exists or is a reserved command"  << std::endl;
    return;
  }
  
  instance.addAlias(alias, command);
}

/* ================== alias End ================== */





/* ================== unalias Start ================== */

unaliasCommand::unaliasCommand(const char *cmd_line) :
  BuiltInCommand(cmd_line) 
{}

void unaliasCommand::execute() {
  if (m_sizeOfSegmentedCommand < 2) {
    std::cerr << "smash error: unalias: not enough arguments" << std::endl;
    return;
  }

  std::string aliasToRemove;
  SmallShell &instance = SmallShell::getInstance();
  for (int i = 1 ; i < m_sizeOfSegmentedCommand ; ++i) {
    aliasToRemove = m_segmentedCommand[i];
    if (!instance.removeAlias(aliasToRemove)) {
      std::cerr << "smash error: unalias: " << aliasToRemove << " alias does not exist" << std::endl;
      return;
    }
  }
}

/* ================== unalias End ================== */





/* ================== aliasedCommand Start ================== */

CreateFromAliasCommand::CreateFromAliasCommand(const char *cmd_line, const std::string &actualCommand) :
  Command(cmd_line),
  m_reconstructedCommand(actualCommand),
  m_actualCommand(actualCommand)
{
  for (int i = 1 ; (m_segmentedCommand[i] != NULL) && (i < COMMAND_MAX_ARGS) ; ++i) {
    m_reconstructedCommand += " ";
    m_reconstructedCommand += m_segmentedCommand[i];
  }
  if (m_isBackgroundCommand) {
    m_reconstructedCommand += " &";
  }
}


void CreateFromAliasCommand::execute() {
  SmallShell::getInstance().executeCommand(m_reconstructedCommand.c_str(), true, m_originalCommand);
}

/* ================== aliasedCommand End ================== */





/* ================== JobsList Start ================== */

JobsList::JobEntry::JobEntry(Command *cmd, bool isStopped, int jobId) :
  m_command(cmd),
  m_isStopped(isStopped),
  m_jobId(jobId)
{}


JobsList::JobEntry::~JobEntry() {
  delete m_command;
}


int JobsList::JobEntry::getJobId() const {
  return m_jobId;
}


const Command* JobsList::JobEntry::getCommand() const {
  return m_command;
}


pid_t JobsList::JobEntry::getPid() const {
  return m_command->getPid();
}


JobsList::JobsList() : 
  m_jobsList()
{}


void JobsList::addJob(Command *cmd, bool isStopped) {
  //std::cout << "Adding job with original command: " << cmd->getOriginalCommand() << " (address: " << cmd << ")" << std::endl; ///////////////////////////////////////////
  removeFinishedJobs();
  int lastJobId = (m_jobsList.empty()) ? 0 : m_jobsList.back()->getJobId();
  JobEntry* toAdd = new JobEntry(cmd, isStopped, lastJobId + 1);
  m_jobsList.push_back(toAdd);

/*
  std::cout << "Size of m_jobsList: " << m_jobsList.size() << std::endl;
  std::cout << "First element: " << m_jobsList.front()->getCommand()->getOriginalCommand() << std::endl;
  std::cout << "Last element: " << m_jobsList.back()->getCommand()->getOriginalCommand() << std::endl;
*/
}


void JobsList::printJobsList() {
  removeFinishedJobs();
  SmallShell &instance = SmallShell::getInstance();

  for (const JobEntry* job : m_jobsList) {
    const Command *command = job->getCommand();
    std::string commandName = command->isAliased() ? command->getAliasedCommand() : command->getOriginalCommand();
    if (instance.aliasExists(commandName)) {
      commandName = instance.getCommandFromAlias(commandName);
    }
    std::cout << "[" << job->getJobId() << "] " << commandName << std::endl;
  }
}


void JobsList::killAllJobs() {
  removeFinishedJobs();
  std::cout << "smash: sending SIGKILL signal to " 
            << m_jobsList.size() 
            << " jobs:" << std::endl;

  for (const JobEntry* job : m_jobsList) {
    const Command *command = job->getCommand();
    std::cout << job->getPid() << ": " 
              << (command->isAliased() ? command->getAliasedCommand() : command->getOriginalCommand()) 
              << std::endl;
    if (kill(job->getPid(), SIGKILL) == -1) {
      perror("smash error: kill failed");
    }
  }
}

/*
void JobsList::printJobsList() {
    this->removeFinishedJobs(); // Remove completed jobs first
    std::cout << "JobsList Debug Output:" << std::endl; // Add a debug header
    for (const JobEntry* entry : m_jobsList) {
        if (entry == nullptr) {
            std::cout << "Null JobEntry encountered!" << std::endl; // Debug for null entries
            continue;
        }
        if (entry->getCommand() == nullptr) {
            std::cout << "JobEntry with null Command pointer!" << std::endl; // Debug for null commands
            continue;
        }
        std::cout << "[" << entry->getJobId() << "] "
                  << entry->getCommand()->getOriginalCommand() 
                  << " pid: " << entry->getPid()
                  << " (Command address: " << entry->getCommand() << ")" // Debug: Command memory address
                  << std::endl;
    }
    std::cout << "End of JobsList Debug Output" << std::endl;
}
*/

bool isFinished(JobsList::JobEntry* job) {
  if (job == nullptr) {
    return true;
  }
  int returnValue = waitpid(job->getPid(), NULL, WNOHANG);
  if (returnValue == -1) {
    perror("smash error: waitpid failed");
  }
  return (returnValue != 0);
}


void JobsList::removeFinishedJobs() {
  for (auto it = m_jobsList.begin() ; it != m_jobsList.end() ; ) {
    if (isFinished(*it)) {
      delete *it;             // Free the memory of the object
      it = m_jobsList.erase(it); // Remove the pointer and update the iterator
    } else {
      ++it; // Only advance if nothing is erased
    }
  }
}


JobsList::JobEntry* JobsList::getJobById(int jobId) {
  removeFinishedJobs();
  for (JobEntry* entry : m_jobsList) {
    if (entry->getJobId() == jobId) {
      return entry;
    }
  }
  return nullptr;
}


void JobsList::removeJobById(int jobId) {
  for (auto it = m_jobsList.begin() ; it != m_jobsList.end() ; ++it) {
    if ((*it)->getJobId() == jobId) {
      m_jobsList.erase(it);
      return;
    }
  }
}


JobsList::JobEntry *JobsList::getLastJob() {
  if (m_jobsList.empty()) {
    return nullptr;
  }
  return m_jobsList.back();
}

/* ================== JobsList End ================== */





/* ================== jobs Start ================== */

JobsCommand::JobsCommand(const char *cmd_line, JobsList *jobs) :
  BuiltInCommand(cmd_line),
  m_jobsList(jobs)
{}


void JobsCommand::execute() {
  m_jobsList->printJobsList();
}

/* ================== jobs End ================== */





/* ================== RedirectionCommand Start ================== */

void RedirectionCommand::parseRedirectionCommand() {
  char *originalCommand = copyString(m_originalCommand);
  _removeBackgroundSign(originalCommand); // remove the '&' sign
  std::string command = _trim(std::string(originalCommand)); // trim leading/trailing whitespaces

  // Find the position of the redirection symbol
  std::size_t pos = command.find(">>");
  if (pos != std::string::npos) {
    // ">>" found, set append mode to true
    m_isAppend = true;
  } else {
    // Otherwise, it must be ">", set append mode to false
    pos = command.find('>');
    m_isAppend = false;
  }

  // Split the command into the part before and after the redirection symbol
  m_trimmedCommand = copyString(command.substr(0, pos).c_str()); // Before ">" or ">>"
  m_outputPath = copyString(command.substr(pos + (m_isAppend ? 2 : 1)).c_str()); // After ">" or ">>"

  // m_trimmedCommand and m_outputPath may contain whitespaces. Remove them:
  char **trimmedCommandSegments = new char*[COMMAND_MAX_ARGS];
  char **trimmedOutputPathSegments = new char*[COMMAND_MAX_ARGS];

  // this is a really retarded way of doing this. I don't have time to make something more efficient
  int commandLength = _parseCommandLine(m_trimmedCommand, trimmedCommandSegments);
  int pathLength = _parseCommandLine(m_outputPath, trimmedOutputPathSegments);

  std::string trimmedCommand(trimmedCommandSegments[0]);
  for (int i = 1 ; i < commandLength ; ++i) {
    std::string currentSegment(trimmedCommandSegments[i]);
    trimmedCommand += " " + currentSegment;
  }

  std::string trimmedOutputPath(trimmedOutputPathSegments[0]);
  for (int i = 1 ; i < pathLength ; ++i) {
    std::string currentSegment(trimmedOutputPathSegments[i]);
    trimmedOutputPath += " " + currentSegment;
  }

  m_trimmedCommand = copyString(trimmedCommand.c_str());
  m_outputPath = copyString(trimmedOutputPath.c_str());

  // Clean up
  delete[] originalCommand;

  for (int j = 0 ; (trimmedCommandSegments[j] != nullptr) && (j < COMMAND_MAX_ARGS) ; ++j) {
    delete[] trimmedCommandSegments[j];
  }
  delete[] trimmedCommandSegments;

  for (int j = 0 ; (trimmedOutputPathSegments[j] != nullptr) && (j < COMMAND_MAX_ARGS) ; ++j) {
    delete[] trimmedOutputPathSegments[j];
  }
  delete[] trimmedOutputPathSegments;
}

  


  // It's impossible for '>' to not be found, since make the check before calling the c'tor 


/*
void RedirectionCommand::parseRedirectionCommand() {
  int i = 0;
  std::string command(m_segmentedCommand[i++]);
  while (i < m_sizeOfSegmentedCommand) {
    std::string segmentToCheck(m_segmentedCommand[i]);
    if (segmentToCheck.compare(">") == 0) {
      m_isAppend = false;
      i++;
      break;
    }
    if (segmentToCheck.compare(">>") == 0) {
      m_isAppend = true;
      i++;
      break;
    }
    command += " ";
    command += std::string(m_segmentedCommand[i++]);
  }

  m_trimmedCommand = copyString(command.c_str());
  m_outputPath = m_segmentedCommand[i];
}
*/


RedirectionCommand::RedirectionCommand(const char *cmd_line) :
  Command(cmd_line),
  m_trimmedCommand(nullptr),
  m_outputPath(nullptr),
  m_isAppend(false)
{
  this->parseRedirectionCommand();
}


RedirectionCommand::~RedirectionCommand() {
  delete(m_trimmedCommand);
}


void RedirectionCommand::execute() {
  /*  Get a file descriptor for the file we're writing to */
  int oldfd;
  if (m_isAppend) {
    oldfd = open(m_outputPath, O_CREAT | O_WRONLY | O_APPEND, 0666);
  } else {
    oldfd = open(m_outputPath, O_CREAT | O_WRONLY | O_TRUNC, 0666);
  }
  if (oldfd == -1) {
    perror("smash error: open failed");
    return;
  }

  /*  Create a copy of the current stdout fd. We will use this to restore stdout. */
  int stdoutCopy = dup(STDOUT_FILENO);
  if (stdoutCopy == -1) {
    perror("smash error: dup failed");
    close(oldfd);
    return;
  }

  /*  Overwrite stdout fd with our file's fd */
  if (dup2(oldfd, STDOUT_FILENO) == -1) {
    perror("smash error: dup2 failed");
    close(oldfd);
    close(stdoutCopy);
    return;
  }

  /* We no longer need our file's old fd */
  close(oldfd);

  /* Run the command. The output will be written to our file instead of stdout */
  SmallShell::getInstance().executeCommand(m_trimmedCommand);

  /* Restore stdout from the copy */
  if (dup2(stdoutCopy, STDOUT_FILENO) == -1) {
    perror("smash error: dup2 failed");
    close(stdoutCopy);
    return;
  }

  close(stdoutCopy);
}

/* ================== RedirectionCommand End ================== */




/* ================== listdir Start ================== */

ListDirCommand::ListDirCommand(const char *cmd_line) :
  Command(cmd_line)
{}


// Prints names with tab indentation
void printIndented(const std::string &name, int depth) {
  for (int i = 0 ; i < depth ; ++i) {
    std::cout << "\t"; // Print tabs for depth
  }
  std::cout << name << std::endl; // Print the name
}


void ListDirCommand::execute() {
  if (m_sizeOfSegmentedCommand > 2) {
    std::cerr << "smash error: listdir: too many arguments" << std::endl;
    return;
  }
  // Determine the path to list
  const char *path = (m_sizeOfSegmentedCommand == 1) ? "." : m_segmentedCommand[1];
  try {
    listDirectory(path, 0);
  } catch (int e) { // An int is thrown whenever a syscall fails. It'll unwind the stack for us.
    return;
  }
}

/* How the fuck was I meant to figure all this on my own?????? */

void ListDirCommand::listDirectory(const char *path, int depth) {
  // Open the directory
  int fd = open(path, O_RDONLY | O_DIRECTORY);
  if (fd == -1) {
    perror("smash error: open failed"); 
    throw -1;
  }

  // Buffer for reading directory entries using the getdents syscall.
  char buffer[MAX_BUFFER_SIZE];
  std::vector<std::string> directories;   // Stores the names of directories.
  std::vector<std::string> files;         // Stores the names of files.

  while (true) {
    // Use syscall to read directory and file entries into the buffer
    int bytesRead = syscall(SYS_getdents, fd, buffer, MAX_BUFFER_SIZE);
    if (bytesRead == -1) {
      close(fd);
      perror("smash error: getdents failed"); 
      throw -1;
    }
    if (bytesRead == 0) { // No more entries to read
      break; 
    }

    // Process entries
    int offset = 0;
    while (offset < bytesRead) {
      /*  buffer = address of the buffer[] array. This pointer arithmetic returns the correct
          position of each linux_dirent entry in the buffer. */
      struct linux_dirent *entry = (struct linux_dirent *)(buffer + offset);

      /*  Each folderEntry cotains the name of the directory or file.  */
      std::string nameOfEntry(entry->d_name);

      /*  Skip "." and ".."
          If we don't, we'll enter a loop that keeps accessing the current directory. */
      if (nameOfEntry == "." || nameOfEntry == "..") {
        offset += entry->d_reclen;
        continue;
      }

      // Construct full path and get attributes for directory or file in fullPath.
      std::string fullPath = std::string(path) + "/" + nameOfEntry;
      struct stat entryStat;
      if (stat(fullPath.c_str(), &entryStat) == -1) {
        perror("smash error: stat failed"); 
        throw -1;
      }

      // S_ISDIR allows us to check whether a file system entry is a directory.
      if (S_ISDIR(entryStat.st_mode)) {
        directories.push_back(nameOfEntry);
      } else {
        files.push_back(nameOfEntry);
      }

      // Move to the next entry and analyze it.
      offset += entry->d_reclen; 
    }
  }

  /* At this point we're done analyzing all directories and files at this depth. */
  close(fd);

  // Sort directories and files alphabetically
  std::sort(directories.begin(), directories.end());
  std::sort(files.begin(), files.end());

  // Print directories and recursively process them.
  for (const auto &dirName : directories) {
    printIndented(dirName, depth);
    listDirectory((std::string(path) + "/" + dirName).c_str(), depth + 1);
  }

  // After we're done with the directories, print all the files.
  for (const auto &fileName : files) {
    printIndented(fileName, depth);
  }
}

/* ================== listdir End ================== */





/* ================== whoami Start ================== */

WhoAmICommand::WhoAmICommand(const char *cmd_line) :
  Command(cmd_line)
{}


void WhoAmICommand::execute() {
  int fd = open("/etc/passwd", O_RDONLY);
  if (fd == -1) {
    perror("smash error: open failed");
    return;
  }

  int userId_int = getuid();
  if (userId_int == -1) {
    perror("smash error: getuid failed");
    close(fd);
    return;
  }
  std::string userId_str = std::to_string(userId_int);

  char buffer[MAX_BUFFER_SIZE];
  std::string passwd;
  while (true) {
    int bytesRead = read(fd, buffer, MAX_BUFFER_SIZE - 1);  // account for null terminator
    if (bytesRead == -1) {
      perror("smash error: read failed");
      close(fd);
      return;
    }
    if (bytesRead == 0) {
      break;
    }

    buffer[bytesRead] = '\0';
    passwd += buffer;
  }
  close(fd);

  int sizeOfPasswd = passwd.size();
  int i = 0;
  while (i < sizeOfPasswd) {
    int startingIndex = i;
    int firstColon = startingIndex;
    int secondColon = passwd.find(":", firstColon + 1); 

    // firstColon and secondColon are in between the Username field.
    std::string username = passwd.substr(firstColon, secondColon - firstColon);

    secondColon = passwd.find(":", secondColon + 1);  // Skip password field.

    firstColon = secondColon;
    secondColon = passwd.find(":", secondColon + 1);
    // firstColon and secondColon are in between the User ID field.
    std::string userId = passwd.substr(firstColon + 1, secondColon - firstColon - 1);

    secondColon = passwd.find(":", secondColon + 1);  // Skip group ID field.
    secondColon = passwd.find(":", secondColon + 1);  // Skip user ID info field.

    firstColon = secondColon;
    secondColon = passwd.find(":", secondColon + 1);
    // firstColon and secondColon are in between the Home directory field..
    std::string homeDirectory = passwd.substr(firstColon + 1, secondColon - firstColon - 1);

    if (userId_str.compare(userId) == 0) {
      std::cout << username << " " << homeDirectory << std::endl;
      return;
    }

    secondColon = passwd.find('\n', secondColon + 1); // Find the end of the line.
    i = secondColon + 1;
  }
}

/* ================== whoami End ================== */





/* ================== SmallShell Start ================== */

SmallShell::SmallShell() :
  m_pid(getpid()),
  m_prompt("smash"),
  m_oldWorkingDirectory(""),
  m_jobsList(nullptr),
  m_aliasMap(),
  m_aliasList(),
  m_legalCommands(),
  m_foregroundPid(-1)
{
  m_jobsList = new JobsList();
  this->initializeLegalCommands();
}


SmallShell::~SmallShell() {
  delete m_jobsList;
}


void SmallShell::setPrompt(const std::string& prompt) {
  m_prompt = prompt;
}


const std::string& SmallShell::getPrompt() const {
  return m_prompt;
}

/**
* Creates and returns a pointer to Command class which matches the given command line (cmd_line)
*/
Command *SmallShell::CreateCommand(const char *cmd_line) {
  char *cmd_s_c = copyString(cmd_line);
  _removeBackgroundSign(cmd_s_c);   // remove the '&' sign for easier command creation (otherwise, for example, chprompt& wouldn't be recognized as the legal command chprompt)
  std::string cmd_s = _trim(std::string(cmd_s_c));
  std::string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n")); // The name of the command

  /*  First, check that the command is not an alias for an already registered command.
      If it is, it creates a pseudo command (CreateFromAliasCommand) whose entire purpose
      is to reconstruct the real command tied to the alias, and call SmallShell::executeCommand
      again with the real command. */
  if (aliasExists(firstWord)) { 
    return new CreateFromAliasCommand(cmd_line, getCommandFromAlias(firstWord));
  }
  // If it's not an alias, attempt to create a Command:
  if (firstWord.compare("alias") != 0 && cmd_s.find('>') != std::string::npos) {
    return new RedirectionCommand(cmd_line);
  }
  if (firstWord.compare("chprompt") == 0) {
    return new ChangePromptCommand(cmd_line);
  }
  else if (firstWord.compare("showpid") == 0) {
    return new ShowPidCommand(cmd_line);
  }
  else if (firstWord.compare("pwd") == 0) {
    return new GetCurrDirCommand(cmd_line);
  }
  else if (firstWord.compare("cd") == 0) {
    return new ChangeDirCommand(cmd_line);
  } 
  else if (firstWord.compare("jobs") == 0) {
    return new JobsCommand(cmd_line, SmallShell::getInstance().getJobsList());
  }
  else if (firstWord.compare("fg") == 0) {
    return new ForegroundCommand(cmd_line, SmallShell::getInstance().getJobsList());
  }
  else if (firstWord.compare("quit") == 0) {
    return new QuitCommand(cmd_line, SmallShell::getInstance().getJobsList());
  }
  else if (firstWord.compare("kill") == 0) {
    return new KillCommand(cmd_line, SmallShell::getInstance().getJobsList());
  }
  else if (firstWord.compare("alias") == 0) {
    return new aliasCommand(cmd_line);
  }
  else if (firstWord.compare("unalias") == 0) {
    return new unaliasCommand(cmd_line);
  }
  else if (firstWord.compare("listdir") == 0) {
    return new ListDirCommand(cmd_line);
  }
  else if (firstWord.compare("whoami") == 0) {
    return new WhoAmICommand(cmd_line);
  }
  //else if (firstWord.compare("alias") != 0 && cmd_s.find('>') != std::string::npos) { //////////////////////////////////////////////////
  //  return new RedirectionCommand(cmd_line);      //////////////////////////////////////////////////
  //}                                                 //////////////////////////////////////////////////
  else {
    return new ExternalCommand(cmd_line);
  }
  return nullptr;
}


void SmallShell::executeCommand(const char *cmd_line, bool isAliasedCommand, const char *aliasedCommand) {
    // Please note that you must fork smash process for some commands (e.g., external commands....)
    Command* cmd = CreateCommand(cmd_line);
    if (cmd == nullptr) {
      return;
    }
    if (isAliasedCommand) {
      cmd->setAlias(isAliasedCommand);
      cmd->setAliasedCommand(aliasedCommand);
    }
    cmd->execute();
    //delete cmd;   // This line breaks jobsList
}


pid_t SmallShell::getPid() const {
  return m_pid;
}


std::string SmallShell::getCurrentWorkingDirectory() {
  char temp[COMMAND_MAX_LENGTH];
  getcwd(temp, COMMAND_MAX_LENGTH);
  return std::string(temp);
}


const std::string &SmallShell::getOldWorkingDirectory() const {
  return m_oldWorkingDirectory;
}


void SmallShell::setOldWorkingDirectory(const std::string& pathName) {
  m_oldWorkingDirectory = pathName;
}


int SmallShell::changeWorkingDirectory(const char *pathName) {
  return chdir(pathName);
}


JobsList *SmallShell::getJobsList() {
  return m_jobsList;
}


void SmallShell::addAlias(const std::string &alias, const std::string &command) {
  m_aliasMap[alias] = command;
  m_aliasList.push_back(alias);
}


bool SmallShell::aliasExists(const std::string &alias) {
  return (m_aliasMap.find(alias) != m_aliasMap.end());
} 


void SmallShell::printAliases() const {
  for (const std::string &alias : m_aliasList) {
    std::cout << alias << "='"
              << m_aliasMap.at(alias)
              << "'"
              << std::endl;
  }
}


bool SmallShell::removeAlias(const std::string &alias) {
  auto mapIterator = m_aliasMap.find(alias);
  if (mapIterator == m_aliasMap.end()) {
    return false;
  }
  m_aliasMap.erase(mapIterator);

  m_aliasList.remove(alias);
  return true;
}

// The name is wrong - this merely checks if it's a built-in or a special command, not legal!
bool SmallShell::isLegalCommand(const std::string &command) const {
  for (const std::string &aCommand : m_legalCommands) {
    if (command.compare(aCommand) == 0) {
      return true;
    }
  }
  return false;
}


void SmallShell::setForegroundPid(pid_t pid) {
  m_foregroundPid = pid;
}


pid_t SmallShell::getForegroundPid() const {
  return m_foregroundPid;
}


const std::string &SmallShell::getCommandFromAlias(const std::string &alias) const {
  return m_aliasMap.at(alias);
}


void SmallShell::initializeLegalCommands()
{
  m_legalCommands.push_back("chprompt");
  m_legalCommands.push_back("showpid");
  m_legalCommands.push_back("pwd");
  m_legalCommands.push_back("cd");
  m_legalCommands.push_back("jobs");
  m_legalCommands.push_back("fg");
  m_legalCommands.push_back("quit");
  m_legalCommands.push_back("kill");
  m_legalCommands.push_back("alias");
  m_legalCommands.push_back("unalias");
  m_legalCommands.push_back("listdir");
  m_legalCommands.push_back("whoami");
  m_legalCommands.push_back("netinfo");
}

/* ================== SmallShell End ================== */







