// POP3 Server - Nhom 02 - Lap trinh he thong mang (dung thu vien mang cua giang vien)
// Cach dung: pop3server [tep_cau_hinh]   (mac dinh: server.conf)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <csignal>
#endif

#include <filesystem>
#include <iostream>

#include "POP3Server.h"
#include "POP3ServerCLI.h"

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // hien thi dung tieng Viet co dau
#else
    signal(SIGPIPE, SIG_IGN);      // gui cho khach da dong ket noi khong duoc lam chet chuong trinh
#endif
    namespace fs = std::filesystem;
    std::string configFile = (argc > 1) ? argv[1] : "server.conf";

    // Neu khong co tep cau hinh trong thu muc hien tai, chuyen sang thu muc chua tep .exe
    // (de chay duoc du IDE dat thu muc lam viec o dau).
    std::error_code ec;
    if (argc <= 1 && !fs::exists(configFile, ec) && argv[0] && argv[0][0]) {
        fs::path exeDir = fs::absolute(fs::path(argv[0]), ec).parent_path();
        if (!ec && fs::exists(exeDir / configFile, ec)) fs::current_path(exeDir, ec);
    }

    POP3Server server(configFile);
    POP3ServerCLI cli(&server);
    cli.run();
    return 0;
}
