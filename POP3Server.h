// POP3Server.h - POP3 server, ke thua TCPServer cua thu vien.
// TCPServer lo: lang nghe, vong accept(), tao luong cho moi ket noi (goi startNewSession).
// POP3Server lo: bang lenh POP3, chay mot phien, khoa hop thu, dung server dung cach.
#ifndef POP3SERVER_H
#define POP3SERVER_H

#include <condition_variable>
#include <mutex>
#include <set>
#include <string>

#include "tcpserver.h"

class POP3Session;

class POP3Server : public TCPServer {
public:
    explicit POP3Server(const string& configFile);
    ~POP3Server();

    // Nap lai server.conf va dat cong; goi truoc moi lan start.
    bool configServer();

    bool startServer();                    // false + getLastError() neu loi
    bool stopServer();                     // false neu server chua chay
    bool restartServer();
    string getStatus();
    const string& getLastError() const { return lastError; }

    bool lockMailbox(const string& user);  // false neu hop thu dang bi phien khac khoa
    void unlockMailbox(const string& user);

protected:
    void initCmd();                        // dang ky 10 lenh POP3 vao bang lenh
    void startNewSession(TcpSocket slave); // chay tren luong rieng cho moi khach

private:
    unsigned char parseCmd(const string& line, string argv[], int& argc);
    void registerSession(POP3Session* s);
    void unregisterSession(POP3Session* s);

    string confFile;
    string lastError;

    std::mutex mtx;
    std::condition_variable cv;
    std::set<string> lockedUsers;
    std::set<POP3Session*> sessions;
};

#endif
