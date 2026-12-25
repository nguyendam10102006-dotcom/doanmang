#include "POP3Session.h"

#include <cctype>
#include <sstream>

#include "POP3Server.h"
#include "POP3ServerConfig.h"

POP3Session::POP3Session(const TcpSocket& s, ServerConfig* c, POP3Server* srv)
    : Session(s, c), server(srv) {}

POP3Session::~POP3Session() { finish(); }

POP3ServerConfig* POP3Session::cfg() { return static_cast<POP3ServerConfig*>(conf); }

void POP3Session::finish() {
    if (info.loginOk) {
        server->unlockMailbox(info.userName);
        info.loginOk = false;
    }
}

void POP3Session::abort() { slave.shutdown(SHUTDOWN_BOTH); }

void POP3Session::reply(const string& text) { slave.send(text + "\r\n"); }

// Doc 1 dong lenh. recvLine cua thu vien doc tung byte toi CRLF; neu dai qua bo dem thi dung giua chung,
// khi do doc bo phan con lai cua dong de khong lam lech lenh ke tiep.
int POP3Session::readCmd(string& line) {
    char buf[SERVER_CMD_BUF_LEN];
    int n;
    try {
        n = slave.recvLine(buf, sizeof(buf));
    } catch (SocketException&) {
        return RC_CLOSED;
    }
    if (n <= 0) return RC_CLOSED;                       // 0: khach dong, -2: het thoi gian cho

    bool complete = n >= 2 && buf[n - 2] == '\r' && buf[n - 1] == '\n';
    if (!complete) {
        for (;;) {                                      // bo phan thua cua dong qua dai
            char tmp[SERVER_CMD_BUF_LEN];
            int m;
            try {
                m = slave.recvLine(tmp, sizeof(tmp));
            } catch (SocketException&) {
                return RC_CLOSED;
            }
            if (m <= 0) return RC_CLOSED;
            if (tmp[m - 1] == '\n') break;
        }
        return RC_TOO_LONG;
    }
    line.assign(buf, (size_t)(n - 2));
    return RC_OK;
}

bool POP3Session::requireState(int allowedStates) {
    if (!(allowedStates & (int)info.state)) {
        reply("-ERR command not valid in this state");
        return false;
    }
    return true;
}

bool POP3Session::parseMsgNumber(const string& arg, int& n) {
    if (arg.empty() || arg.size() > 9) return false;
    for (size_t i = 0; i < arg.size(); ++i)
        if (!std::isdigit((unsigned char)arg[i])) return false;
    n = std::stoi(arg);
    return true;
}

MailEntry* POP3Session::findMsg(const string& arg, int& n) {
    if (!parseMsgNumber(arg, n)) return nullptr;
    MailEntry* e = maildrop.get(n);
    return (e && !e->deleted) ? e : nullptr;
}

void POP3Session::doUnknown(string[], int) { reply("-ERR unknown command"); }

// ----------------------------------------------------------- AUTHORIZATION
void POP3Session::doUser(string argv[], int argc) {
    if (!requireState(STATE_AUTHORIZATION)) return;
    string name = argc > 1 ? argv[1] : "";
    if (name.empty() || !conf->isValidUser(name)) {
        info.pendingUser.clear();
        reply("-ERR no such mailbox");
        return;
    }
    info.pendingUser = name;
    reply("+OK");
}

void POP3Session::doPass(string argv[], int argc) {
    if (!requireState(STATE_AUTHORIZATION)) return;
    if (info.pendingUser.empty()) {
        reply("-ERR no USER given");
        return;
    }
    string user = info.pendingUser;
    info.pendingUser.clear();                   // moi lan thu mat khau phai gui lai USER
    string pass = argc > 1 ? argv[1] : "";
    if (!conf->authenticate(user, pass)) {
        reply("-ERR invalid password");
        return;
    }
    if (!server->lockMailbox(user)) {
        reply("-ERR unable to lock maildrop");
        return;
    }
    maildrop.load(cfg()->getMailboxDir(user));
    info.userName = user;
    info.loginOk = true;
    info.state = STATE_TRANSACTION;
    reply("+OK maildrop has " + std::to_string(maildrop.count()) + " messages");
}

// ------------------------------------------------------------- TRANSACTION
void POP3Session::doStat(string[], int) {
    if (!requireState(STATE_TRANSACTION)) return;
    reply("+OK " + std::to_string(maildrop.count()) + " " + std::to_string(maildrop.totalSize()));
}

void POP3Session::doList(string argv[], int argc) {
    if (!requireState(STATE_TRANSACTION)) return;
    if (argc > 1) {
        int n = 0;
        MailEntry* e = findMsg(argv[1], n);
        if (!e) {
            reply("-ERR no such message");
            return;
        }
        reply("+OK " + std::to_string(e->index) + " " + std::to_string(e->size));
        return;
    }
    std::ostringstream os;
    os << "+OK " << maildrop.count() << " messages (" << maildrop.totalSize() << " octets)\r\n";
    const std::vector<MailEntry>& v = maildrop.entries();
    for (size_t i = 0; i < v.size(); ++i)
        if (!v[i].deleted) os << v[i].index << " " << v[i].size << "\r\n";
    os << ".\r\n";
    slave.send(os.str());
}

void POP3Session::doUidl(string argv[], int argc) {
    if (!requireState(STATE_TRANSACTION)) return;
    if (argc > 1) {
        int n = 0;
        MailEntry* e = findMsg(argv[1], n);
        if (!e) {
            reply("-ERR no such message");
            return;
        }
        reply("+OK " + std::to_string(e->index) + " " + e->uid);
        return;
    }
    std::ostringstream os;
    os << "+OK\r\n";
    const std::vector<MailEntry>& v = maildrop.entries();
    for (size_t i = 0; i < v.size(); ++i)
        if (!v[i].deleted) os << v[i].index << " " << v[i].uid << "\r\n";
    os << ".\r\n";
    slave.send(os.str());
}

void POP3Session::doRetr(string argv[], int argc) {
    if (!requireState(STATE_TRANSACTION)) return;
    int n = 0;
    MailEntry* e = findMsg(argc > 1 ? argv[1] : "", n);
    if (!e) {
        reply("-ERR no such message");
        return;
    }
    string content;
    try {
        content = maildrop.readContent(n);
    } catch (const std::exception&) {
        reply("-ERR unable to read message");
        return;
    }
    // dot-stuffing: dong bat dau bang "." them mot dau "."
    string out = "+OK " + std::to_string(content.size()) + " octets\r\n";
    out.reserve(out.size() + content.size() + 16);
    bool lineStart = true;
    for (size_t i = 0; i < content.size(); ++i) {
        if (lineStart && content[i] == '.') out += '.';
        out += content[i];
        lineStart = (content[i] == '\n');
    }
    out += ".\r\n";
    slave.send(out);
}

void POP3Session::doDele(string argv[], int argc) {
    if (!requireState(STATE_TRANSACTION)) return;
    int n = 0;
    if (!parseMsgNumber(argc > 1 ? argv[1] : "", n) || !maildrop.get(n)) {
        reply("-ERR no such message");
        return;
    }
    if (!maildrop.markDeleted(n)) {
        reply("-ERR message " + std::to_string(n) + " already deleted");
        return;
    }
    reply("+OK message " + std::to_string(n) + " deleted");
}

void POP3Session::doRset(string[], int) {
    if (!requireState(STATE_TRANSACTION)) return;
    maildrop.resetDeleted();
    reply("+OK maildrop has " + std::to_string(maildrop.count()) + " messages");
}

void POP3Session::doNoop(string[], int) {
    if (!requireState(STATE_TRANSACTION)) return;
    reply("+OK");
}

// ------------------------------------------------------------------- QUIT
void POP3Session::doQuit(string[], int) {
    if (!requireState(STATE_AUTHORIZATION | STATE_TRANSACTION)) return;
    bool ok = true;
    if (info.state == STATE_TRANSACTION) {
        info.state = STATE_UPDATE;
        ok = maildrop.commit();               // chi o day thu moi bi xoa that
        finish();                             // mo khoa hop thu
    }
    quitSession = true;                       // bao vong lap cua server ket thuc phien
    reply(ok ? "+OK POP3 server signing off" : "-ERR some deleted messages not removed");
}
