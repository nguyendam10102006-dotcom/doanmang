#include "POP3ServerCLI.h"

#include <cstdlib>
#include <iostream>

POP3ServerCLI::POP3ServerCLI(POP3Server* srv) : CmdLineInterface(), server(srv) {
    setCmdPrompt("pop3server> ");
    initCmd();     // thu vien khong tu goi initCmd trong constructor
}

// Dang ky lenh: ten Viet khong dau + ten tieng Anh. "quit" la lenh co san cua thu vien.
void POP3ServerCLI::initCmd() {
    addCmd("batdau", CLI_CAST(&POP3ServerCLI::doStart));
    addCmd("start", CLI_CAST(&POP3ServerCLI::doStart));
    addCmd("dung", CLI_CAST(&POP3ServerCLI::doStop));
    addCmd("stop", CLI_CAST(&POP3ServerCLI::doStop));
    addCmd("khoidonglai", CLI_CAST(&POP3ServerCLI::doRestart));
    addCmd("restart", CLI_CAST(&POP3ServerCLI::doRestart));
    addCmd("trangthai", CLI_CAST(&POP3ServerCLI::doStatus));
    addCmd("status", CLI_CAST(&POP3ServerCLI::doStatus));
    addCmd("trogiup", CLI_CAST(&POP3ServerCLI::doHelp));
    addCmd("help", CLI_CAST(&POP3ServerCLI::doHelp));
    addCmd("thoat", CLI_CAST(&POP3ServerCLI::doExit));
    addCmd("exit", CLI_CAST(&POP3ServerCLI::doExit));
}

void POP3ServerCLI::doHelp(string[], int) {
    std::cout << "Các lệnh:\n"
              << "  batdau       - khởi động server          (start)\n"
              << "  dung         - dừng server               (stop)\n"
              << "  khoidonglai  - dừng rồi chạy lại, nạp lại cấu hình (restart)\n"
              << "  trangthai    - xem trạng thái server     (status)\n"
              << "  trogiup      - xem danh sách lệnh        (help)\n"
              << "  thoat        - dừng server và thoát      (exit, quit)\n";
}

void POP3ServerCLI::doStart(string[], int) {
    if (server->isRunning()) {
        std::cout << "Server đang chạy\n";
        return;
    }
    if (server->startServer()) std::cout << "Server đã bắt đầu chạy\n";
    else std::cout << "Lỗi: " << server->getLastError() << "\n";
}

void POP3ServerCLI::doStop(string[], int) {
    if (!server->isRunning()) {
        std::cout << "Server chưa chạy\n";
        return;
    }
    server->stopServer();
    std::cout << "Server đã dừng\n";
}

void POP3ServerCLI::doRestart(string[], int) {
    bool wasRunning = server->isRunning();
    if (server->restartServer()) std::cout << (wasRunning ? "Server đã khởi động lại\n" : "Server đã bắt đầu chạy\n");
    else std::cout << "Lỗi: " << server->getLastError() << " (server đang dừng)\n";
}

void POP3ServerCLI::doStatus(string[], int) { std::cout << server->getStatus() << "\n"; }

void POP3ServerCLI::doExit(string[], int) {
    if (server->isRunning()) {
        server->stopServer();
        std::cout << "Server đã dừng\n";
    }
    std::cout.flush();
    std::exit(0);
}
