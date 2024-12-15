#ifndef SMASH_COMMAND_H_
#define SMASH_COMMAND_H_

#include <vector>
#include <list>
#include <map>
#include <set>

#define COMMAND_MAX_LENGTH (200)
#define COMMAND_MAX_ARGS (21)
#define MAX_BUFFER_SIZE (1024)

/*
    glibc does not provide a wrapper for getdents(); call getdents()
    using syscall(2).  In that case you will need to define the
    linux_dirent or linux_dirent64 structure yourself. 
*/

// Used in ListDirCommand for the getdents syscall.
struct linux_dirent {
    long            d_ino;      // Inode number
    off_t           d_off;      // Offset to the next dirent
    unsigned short  d_reclen;   // Length of this dirent
    char            d_name[];   // Filename (null-terminated)
};


class Command {
protected:
    const char *m_originalCommand;

    /*   - Holds the arguments of a command as an array of C-style NULL-terminated strings without any whitespaces or the closing background sign.
         - The string in index 0 is the name of the command.
         - If the Command is Command::BuiltInCommand, then the last segment will NOT have a background symbol (&). */
    char **m_segmentedCommand;

    /*  The number of arguments in m_segmentedCommand, including the name of the command. */
    int m_sizeOfSegmentedCommand;
    bool m_isBackgroundCommand;
    pid_t m_pid;

    bool m_isAliasedCommand;
    const char *m_aliasedCommand;

public:
    Command(const char *cmd_line, bool isAliasedCommand = false, const char *aliasedCommand = nullptr);
    virtual ~Command();
    virtual void execute() = 0;
    const char *getOriginalCommand() const;
    //virtual void prepare();
    //virtual void cleanup();
    // TODO: Add your extra methods if needed

    pid_t getPid() const;
    void setPid(pid_t pid);
    bool isAliased() const;
    void setAlias(bool isAliasedCommand);
    void setAliasedCommand(const char* aliasedCommand);
    const char *getAliasedCommand() const;
};

class BuiltInCommand : public Command {
    /* Holds a modified version of m_originalCommand (cmd_line) without the background symbol (&). */
    char *m_commandWithoutBackgroundSign;

public:
    BuiltInCommand(const char *cmd_line);
    virtual ~BuiltInCommand();
};


class ExternalCommand : public Command {
public:
    ExternalCommand(const char *cmd_line);

    virtual ~ExternalCommand() {
    }

    void execute() override;
};

class PipeCommand : public Command {
    // TODO: Add your data members
public:
    PipeCommand(const char *cmd_line);

    virtual ~PipeCommand() {
    }

    void execute() override;
};

class RedirectionCommand : public Command {
    // TODO: Add your data members
    char *m_trimmedCommand;   // Holds the part before the redirection symbol (> or >>).
    char *m_outputPath;   // Holds the part after the redirection symbol (> or >>).
    bool m_isAppend;   // Is true only if the redirection command has the symbol >>.

    /*  Used to populate RedirectionCommand's fields with by exctracting 
        the relevant data from the raw command (cmd_line). */
    void parseRedirectionCommand();

public:

    explicit RedirectionCommand(const char *cmd_line);

    virtual ~RedirectionCommand();

    void execute() override;
};

class ChangePromptCommand : public BuiltInCommand {
    const std::string m_defaultPrompt = "smash";
    std::string m_currentPrompt;

public:
    ChangePromptCommand(const char *cmd_line);

    ~ChangePromptCommand() = default;

    void execute() override;
};

class ChangeDirCommand : public BuiltInCommand {
    // TODO: Add your data members 

public:
    ChangeDirCommand(const char *cmd_line);

    virtual ~ChangeDirCommand() {
    }

    void execute() override;
};

class GetCurrDirCommand : public BuiltInCommand {
public:
    GetCurrDirCommand(const char *cmd_line);

    virtual ~GetCurrDirCommand() = default;

    void execute() override;
};

class ShowPidCommand : public BuiltInCommand {
public:
    ShowPidCommand(const char *cmd_line);

    virtual ~ShowPidCommand() = default;

    void execute() override;
};

class JobsList;

class QuitCommand : public BuiltInCommand {
    // TODO: Add your data members 
    JobsList *m_jobsList;

public:
    QuitCommand(const char *cmd_line, JobsList *jobs);

    virtual ~QuitCommand() {
    }

    void execute() override;
};

////////////////////////// TO DO : JOBSLIST //////////////////////////
/*
    1. Add pid tracking - DONE. The pids as storred in m_command, and can be retrieved using get_pid().
    2. Add alias support - PROBABLY NOT NECESSARY
    3. removeFinishedJobs() - 80% DONE.
*/
class JobsList {
public:
    /*The nodes of JobsList.*/
    class JobEntry {
        Command *m_command;
        bool m_isStopped;
        int m_jobId;
        
    public:
        JobEntry(Command *cmd, bool isStopped, int jobId);
        ~JobEntry();
        int getJobId() const;
        const Command* getCommand() const;
        pid_t getPid() const;
    };

    JobsList();
    ~JobsList() = default;
    void addJob(Command *cmd, bool isStopped = false);
    void printJobsList();
    void killAllJobs();
    void removeFinishedJobs();

    /* @returns nullptr if there's no job with jobId. */
    JobEntry *getJobById(int jobId);
    void removeJobById(int jobId);

    /* @returns nullptr if the list is empty. */
    JobEntry *getLastJob();
    JobEntry *getLastStoppedJob(int *jobId);

    // TODO: Add extra methods or modify exisitng ones as needed
private:
    std::list<JobEntry*> m_jobsList;
};


class JobsCommand : public BuiltInCommand {
    JobsList *m_jobsList;

public:
    JobsCommand(const char *cmd_line, JobsList *jobs);

    virtual ~JobsCommand() {
    }

    void execute() override;
};

class KillCommand : public BuiltInCommand {
    static const int LEGAL_COMMAND_SIZE = 3;
    JobsList *m_jobsList;

public:
    KillCommand(const char *cmd_line, JobsList *jobs);
    virtual ~KillCommand() {
    }
    void execute() override;
};

class ForegroundCommand : public BuiltInCommand {
    JobsList *m_jobsList;

public:
    ForegroundCommand(const char *cmd_line, JobsList *jobs);
    void moveToForeground(int jobId);
    virtual ~ForegroundCommand() {
    }
    void execute() override;
};

class ListDirCommand : public Command {
protected:
    void listDirectory(const char *path, int depth);

public:
    ListDirCommand(const char *cmd_line);

    virtual ~ListDirCommand() {
    }

    void execute() override;
};

class WhoAmICommand : public Command {
public:
    WhoAmICommand(const char *cmd_line);

    virtual ~WhoAmICommand() {
    }

    void execute() override;
};

class NetInfo : public Command {
    // TODO: Add your data members
public:
    NetInfo(const char *cmd_line);

    virtual ~NetInfo() {
    }

    void execute() override;
};

class aliasCommand : public BuiltInCommand {
public:
    aliasCommand(const char *cmd_line);

    virtual ~aliasCommand() {
    }

    void execute() override;
};

class unaliasCommand : public BuiltInCommand {
public:
    unaliasCommand(const char *cmd_line);

    virtual ~unaliasCommand() {
    }

    void execute() override;
};

class CreateFromAliasCommand : public Command {
    std::string m_reconstructedCommand;
    std::string m_actualCommand;
    std::string m_alias;

public:
    /*  @param cmd_line  The full command line.
        @param actualCommand  The command associated with the alias. Can be retrieved using SmallShell::getCommandFromAlias().*/
    CreateFromAliasCommand(const char *cmd_line, const std::string &alias);

    virtual ~CreateFromAliasCommand() = default;

    void execute() override;
};






class SmallShell {
private:
    pid_t m_pid;
    std::string m_prompt;       //The prompt that's printed to screen in smash.cpp.
    std::string m_currentWorkingDirectory;
    std::string m_oldWorkingDirectory;     //Used in ChangePromptCommand.
    JobsList* m_jobsList;       //Used to track background jobs. THIS IS NOT FULLY IMPLEMENTED YET
    std::map<std::string, std::string> m_aliasMap;  //Used to track registered aliases. Key: alias string, Value: command string.
    std::list<std::string> m_aliasList;    //Used in conjuction with m_aliasMap. A list is used to maintain the order of the aliases.
    std::vector<std::string> m_legalCommands;   //Used in alias commands to check if the command is legal.
    bool m_redirectingOutput;
    pid_t m_foregroundPid;

    void initializeLegalCommands();
    SmallShell();

public:
    static SmallShell &getInstance() { // make SmallShell singleton
        static SmallShell instance; // Guaranteed to be destroyed.
        // Instantiated on first use.
        return instance;
    }
    SmallShell(SmallShell const &) = delete; // disable copy ctor
    void operator=(SmallShell const &) = delete; // disable = operator
    ~SmallShell();

    const std::string &getPrompt() const;
    void setPrompt(const std::string& prompt);
    pid_t getPid() const;
    std::string getCurrentWorkingDirectory();
    const std::string &getOldWorkingDirectory() const;
    void setOldWorkingDirectory(const std::string& pathName);

    /*  @return 0 on success. -1 on failure.*/
    int changeWorkingDirectory(const char *pathName);
    JobsList *getJobsList();

    void addAlias(const std::string &alias, const std::string &command);
    bool aliasExists(const std::string &alias);
    void printAliases() const;

    /*  @returns false if alias was not removed (since it was not found), true if removal was successful.*/
    bool removeAlias(const std::string &alias);
    bool isLegalCommand(const std::string &command) const;
    void setForegroundPid(pid_t pid);
    pid_t getForegroundPid() const;

    /*  @returns The command associated with an alias.
        Does NOT check if the alias exists - use aliasExists() for that.*/
    const std::string &getCommandFromAlias(const std::string &alias) const;
    Command *CreateCommand(const char *cmd_line);
    void executeCommand(const char *cmd_line, bool isAliasedCommand = false, const char *aliasedCommand = nullptr);

    // TODO: add extra methods as needed
};

#endif //SMASH_COMMAND_H_
