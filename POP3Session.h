// POP3Session.h - Mot phien POP3, ke thua Session cua thu vien.
// Cac ham doXxx co chu ky (string argv[], int argc) de dang ky vao bang lenh cua TCPServer (CMD_FUNC).
#ifndef POP3SESSION_H
#define POP3SESSION_H

#include <string>

#include "Maildrop.h"
#include "POP3SessionInfo.h"
#include "session.h"

class POP3Server;
class POP3ServerConfig;

class POP3Session : public Session {
public:
    enum ReadResult { RC_CLOSED = 0, RC_OK = 1, RC_TOO_LONG = 2 };

    POP3Session(const TcpSocket& slave, ServerConfig* conf, POP3Server* server);
    ~POP3Session();

    // --- doc / gui ---
    int readCmd(string& line);                 // doc 1 dong lenh (bo CRLF)
    void reply(const string& text);            // gui 1 dong + CRLF (nem SocketException khi loi)
    void abort();                              // ngat tu luong khac (khi server dung)
    void finish();                             // mo khoa hop thu (goi duoc nhieu lan)

    // --- cac lenh POP3 ---
    void doUnknown(string cmd_argv[], int cmd_argc);
    void doUser(string cmd_argv[], int cmd_argc);
    void doPass(string cmd_argv[], int cmd_argc);
    void doStat(string cmd_argv[], int cmd_argc);
    void doList(string cmd_argv[], int cmd_argc);
    void doUidl(string cmd_argv[], int cmd_argc);
    void doRetr(string cmd_argv[], int cmd_argc);
    void doDele(string cmd_argv[], int cmd_argc);
    void doRset(string cmd_argv[], int cmd_argc);
    void doNoop(string cmd_argv[], int cmd_argc);
    void doQuit(string cmd_argv[], int cmd_argc);

private:
    bool requireState(int allowedStates);      // gui -ERR neu lenh khong hop le o trang thai hien tai
    static bool parseMsgNumber(const string& arg, int& n);
    MailEntry* findMsg(const string& arg, int& n);   // thu ton tai va chua bi xoa
    POP3ServerConfig* cfg();

    POP3Server* server;
    POP3SessionInfo info;
    Maildrop maildrop;
};

#endif
