#include "POP3Server.h"

#include <cctype>
#include <chrono>
#include <new>
#include <thread>

#include "POP3ServerConfig.h"
#include "POP3Session.h"

POP3Server::POP3Server(const string& configFile) : TCPServer(110), confFile(configFile) {
    conf = new POP3ServerConfig();
    initCmd();
}

POP3Server::~POP3Server() {
    stopServer();
    delete conf;
    conf = NULL;
}

// Dang ky lenh: ten lenh + ham xu ly cua POP3Session (FUNC_CAST doi sang kieu CMD_FUNC cua thu vien).
void POP3Server::initCmd() {
    numCmd = 0;
    addCmd("USER", FUNC_CAST(&POP3Session::doUser));
    addCmd("PASS", FUNC_CAST(&POP3Session::doPass));
    addCmd("STAT", FUNC_CAST(&POP3Session::doStat));
    addCmd("LIST", FUNC_CAST(&POP3Session::doList));
    addCmd("UIDL", FUNC_CAST(&POP3Session::doUidl));
    addCmd("RETR", FUNC_CAST(&POP3Session::doRetr));
    addCmd("DELE", FUNC_CAST(&POP3Session::doDele));
    addCmd("RSET", FUNC_CAST(&POP3Session::doRset));
    addCmd("NOOP", FUNC_CAST(&POP3Session::doNoop));
    addCmd("QUIT", FUNC_CAST(&POP3Session::doQuit));
}

bool POP3Server::configServer() {
    POP3ServerConfig* c = static_cast<POP3ServerConfig*>(conf);
    if (!c->loadAccountsFromFile(confFile)) {
        lastError = c->getLastError();
        return false;
    }
    port = (unsigned short)c->getPort();
    return true;
}

bool POP3Server::startServer() {
    if (isRunning()) {
        lastError = "server is running";
        return false;
    }
    if (!configServer()) return false;
#ifdef __linux__
    // Thu vien chi bat SO_REUSEADDR khi tao socket trong constructor. Sau stop() (socket da dong),
    // setListen() tao socket moi KHONG co tuy chon nay nen bind() co the bao "Address already in use"
    // do cac ket noi TIME_WAIT. Tao lai doi tuong master de co socket moi day du tuy chon.
    master.~TcpServerSocket();
    new (&master) TcpServerSocket();
#endif
    if (!start()) {
        lastError = "cannot listen on port " + std::to_string(port) + " (port in use or permission denied)";
        return false;
    }
    return true;
}

bool POP3Server::stopServer() {
    if (!isRunning()) return false;
    stop();                                         // running = false, dong socket lang nghe
    std::unique_lock<std::mutex> lk(mtx);
    for (std::set<POP3Session*>::iterator it = sessions.begin(); it != sessions.end(); ++it)
        (*it)->abort();                             // danh thuc cac phien dang cho lenh
    cv.wait_for(lk, std::chrono::seconds(5), [this] { return sessions.empty(); });
    lockedUsers.clear();
    lk.unlock();
    // TCPServer::run() khong bao khi nao no thoat. Cho luong accept() cu thoat han truoc khi
    // cho phep start lai, neu khong se co hai luong cung nhan ket noi tren mot socket.
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    return true;
}

bool POP3Server::restartServer() {
    if (isRunning()) {
        stopServer();
    }
    return startServer();
}

string POP3Server::getStatus() {
    if (!isRunning()) return "Server đang dừng";
    std::lock_guard<std::mutex> lk(mtx);
    return "Server đang chạy | cổng " + std::to_string(port) +
           " | số phiên đang kết nối: " + std::to_string(sessions.size());
}

bool POP3Server::lockMailbox(const string& user) {
    std::lock_guard<std::mutex> lk(mtx);
    return lockedUsers.insert(user).second;         // false neu da co phien khac khoa
}

void POP3Server::unlockMailbox(const string& user) {
    std::lock_guard<std::mutex> lk(mtx);
    lockedUsers.erase(user);
}

void POP3Server::registerSession(POP3Session* s) {
    std::lock_guard<std::mutex> lk(mtx);
    sessions.insert(s);
}

void POP3Server::unregisterSession(POP3Session* s) {
    std::lock_guard<std::mutex> lk(mtx);
    sessions.erase(s);
    cv.notify_all();
}

// Tach dong lenh thanh argv[0] = ten lenh (CHU HOA), argv[1] = phan con lai (tham so, giu nguyen
// khoang trang de mat khau co the chua dau cach). Tra ve id lenh trong bang, hoac SERVER_CMD_UNKNOWN.
unsigned char POP3Server::parseCmd(const string& line, string argv[], int& argc) {
    argc = 0;
    size_t b = line.find_first_not_of(" \t");
    if (b == string::npos) return SERVER_CMD_UNKNOWN;
    size_t sp = line.find(' ', b);
    string cmd = line.substr(b, sp == string::npos ? string::npos : sp - b);
    for (size_t i = 0; i < cmd.size(); ++i) cmd[i] = (char)std::toupper((unsigned char)cmd[i]);
    argv[argc++] = cmd;
    if (sp != string::npos) {
        string arg = line.substr(sp + 1);
        if (!arg.empty()) argv[argc++] = arg;
    }
    for (unsigned short i = 0; i < numCmd; ++i)
        if (cmdNameList[i] == cmd) return (unsigned char)i;
    return SERVER_CMD_UNKNOWN;
}

// Chay mot phien tren luong rieng (TCPServer::run tao luong va goi ham nay).
void POP3Server::startNewSession(TcpSocket slave) {
    POP3Session session(slave, conf, this);
    registerSession(&session);
    try {
        session.reply("+OK POP3 server ready");
        string line;
        string argv[SERVER_CMD_ARG_NUM];
        int argc;
        while (!session.isQuit()) {
            int rc = session.readCmd(line);
            if (rc == POP3Session::RC_CLOSED) break;     // khach dong, het thoi gian cho, hoac server dung
            if (rc == POP3Session::RC_TOO_LONG) {
                session.reply("-ERR command line too long");
                continue;
            }
            unsigned char id = parseCmd(line, argv, argc);
            doCmd(&session, id, argv, argc);
        }
    } catch (SocketException&) {
        // mat ket noi giua chung: khong commit, thu da DELE van con
    } catch (std::exception&) {
    }
    session.finish();                                    // mo khoa hop thu truoc khi go khoi danh sach
    unregisterSession(&session);
}
