// POP3ServerCLI.h - Giao dien dong lenh cho Admin, ke thua CmdLineInterface cua thu vien
#ifndef POP3SERVERCLI_H
#define POP3SERVERCLI_H

#include "POP3Server.h"
#include "cli.h"

class POP3ServerCLI : public CmdLineInterface {
public:
    explicit POP3ServerCLI(POP3Server* server);

    void doStart(string cmd_argv[], int cmd_argc);
    void doStop(string cmd_argv[], int cmd_argc);
    void doRestart(string cmd_argv[], int cmd_argc);
    void doStatus(string cmd_argv[], int cmd_argc);
    void doHelp(string cmd_argv[], int cmd_argc);
    void doExit(string cmd_argv[], int cmd_argc);

protected:
    void initCmd();

private:
    POP3Server* server;
};

#endif
