// POP3SessionInfo.h - Trang thai cua mot phien POP3
#ifndef POP3SESSIONINFO_H
#define POP3SESSIONINFO_H

#include <string>

enum SessionState {
    STATE_AUTHORIZATION = 1,   // gia tri bit de kiem tra lenh hop le theo trang thai
    STATE_TRANSACTION = 2,
    STATE_UPDATE = 4
};

struct POP3SessionInfo {
    SessionState state;
    std::string pendingUser;   // ten da gui bang USER, cho PASS
    std::string userName;      // ten nguoi dung da dang nhap
    bool loginOk;              // true khi da dang nhap va giu khoa hop thu
    POP3SessionInfo() : state(STATE_AUTHORIZATION), loginOk(false) {}
};

#endif
