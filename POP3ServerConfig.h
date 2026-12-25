// POP3ServerConfig.h - Cau hinh POP3 server, ke thua ServerConfig cua thu vien
#ifndef POP3SERVERCONFIG_H
#define POP3SERVERCONFIG_H

#include <string>

#include "serverconfig.h"

class POP3ServerConfig : public ServerConfig {
public:
    POP3ServerConfig();

    // Nap server.conf (port, mailroot, idle_timeout, user=ten:matkhau).
    // Tra ve false va dat getLastError() neu tep sai / khong doc duoc.
    bool loadAccountsFromFile(const string& filename);

    const string& getLastError() const { return lastError; }
    int getPort() const { return port; }
    string getMailboxDir(const string& username) const;

private:
    int port;
    string mailRoot;
    string lastError;
};

#endif
