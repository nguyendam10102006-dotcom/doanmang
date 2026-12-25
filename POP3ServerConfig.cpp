#include "POP3ServerConfig.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static string trimStr(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

POP3ServerConfig::POP3ServerConfig() : port(110), mailRoot("Mailbox") {
    timeout = 600;   // thanh vien cua ServerConfig (giay)
}

bool POP3ServerConfig::loadAccountsFromFile(const string& filename) {
    std::ifstream in(filename);
    if (!in) {
        lastError = "cannot open config file: " + filename;
        return false;
    }
    port = 110;
    mailRoot = "Mailbox";
    timeout = 600;
    removeAllAccount();

    string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        line = trimStr(line);
        if (line.empty() || line[0] == '#') continue;

        string key, val;
        if (!readAttribute(line, key, val)) {          // ham co san cua thu vien: tach "ten=gia tri"
            lastError = "config line " + std::to_string(lineNo) + ": expected key=value";
            return false;
        }
        key = trimStr(key);
        val = trimStr(val);

        if (key == "port") {
            int p = std::atoi(val.c_str());
            if (p < 1 || p > 65535) {
                lastError = "config line " + std::to_string(lineNo) + ": invalid port";
                return false;
            }
            port = p;
        } else if (key == "mailroot") {
            if (val.empty()) {
                lastError = "config line " + std::to_string(lineNo) + ": empty mailroot";
                return false;
            }
            mailRoot = val;
        } else if (key == "idle_timeout") {
            int t = std::atoi(val.c_str());
            if (t < 1) {
                lastError = "config line " + std::to_string(lineNo) + ": invalid idle_timeout";
                return false;
            }
            timeout = t;
        } else if (key == "user") {                    // user=ten:matkhau
            size_t c = val.find(':');
            if (c == string::npos || c == 0) {
                lastError = "config line " + std::to_string(lineNo) + ": expected user=name:password";
                return false;
            }
            string name = val.substr(0, c);
            if (name.find_first_of(" /\\") != string::npos || name == "." || name == "..") {
                lastError = "config line " + std::to_string(lineNo) + ": invalid user name";
                return false;
            }
            Account* acc = getAccount(name);
            if (!acc) {
                acc = new Account(name);
                addAccount(acc);
            }
            acc->setPassword(val.substr(c + 1));
        } else {
            lastError = "config line " + std::to_string(lineNo) + ": unknown key '" + key + "'";
            return false;
        }
    }
    if (accMap.empty()) {
        lastError = "config has no user accounts";
        return false;
    }

    // Dam bao moi tai khoan co thu muc hop thu
    std::error_code ec;
    for (auto& kv : accMap) {
        fs::create_directories(getMailboxDir(kv.first), ec);
        if (ec) {
            lastError = "cannot create mailbox dir for " + kv.first + ": " + ec.message();
            return false;
        }
    }
    return true;
}

string POP3ServerConfig::getMailboxDir(const string& username) const {
    return (fs::path(mailRoot) / username).string();
}
