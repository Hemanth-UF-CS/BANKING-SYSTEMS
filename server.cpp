#include "bank.h"
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <cstring>
#include <stdexcept>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

static constexpr int    PORT     = 8080;
static constexpr int    BACKLOG  = 32;
static constexpr size_t BUF_SIZE = 4096;

static void log(const std::string& msg) {
    auto t = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
    std::cout << "[" << buf << "] " << msg << "\n" << std::flush;
}

static std::string handle(Bank& bank, const std::string& line) {
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;

    if (cmd == "OPEN") {
        std::string fn, ln; double bal;
        if (!(iss >> fn >> ln >> bal)) return "ERR usage: OPEN <firstname> <lastname> <balance>";
        return bank.open_account(fn, ln, bal);
    }
    if (cmd == "BALANCE") {
        long id; if (!(iss >> id)) return "ERR usage: BALANCE <id>";
        return bank.balance(id);
    }
    if (cmd == "DEPOSIT") {
        long id; double amt; if (!(iss >> id >> amt)) return "ERR usage: DEPOSIT <id> <amount>";
        return bank.deposit(id, amt);
    }
    if (cmd == "WITHDRAW") {
        long id; double amt; if (!(iss >> id >> amt)) return "ERR usage: WITHDRAW <id> <amount>";
        return bank.withdraw(id, amt);
    }
    if (cmd == "TRANSFER") {
        long from, to; double amt;
        if (!(iss >> from >> to >> amt)) return "ERR usage: TRANSFER <from_id> <to_id> <amount>";
        return bank.transfer(from, to, amt);
    }
    if (cmd == "CLOSE") {
        long id; if (!(iss >> id)) return "ERR usage: CLOSE <id>";
        return bank.close_account(id);
    }
    if (cmd == "LIST")    return bank.list_accounts();
    if (cmd == "HISTORY") {
        long id; if (!(iss >> id)) return "ERR usage: HISTORY <id>";
        return bank.history(id);
    }
    if (cmd == "QUIT" || cmd == "EXIT") return "BYE";
    return "ERR unknown command";
}

static void client_session(int fd, Bank& bank, const std::string& addr) {
    log("connect " + addr);
    char buf[BUF_SIZE];
    std::string accum;

    auto send_all = [&](const std::string& s) {
        std::string out = s + "\n";
        send(fd, out.c_str(), out.size(), 0);
    };

    send_all("OK Banking System v1.0 — type HELP for commands");

    while (true) {
        ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';
        accum += buf;

        size_t pos;
        while ((pos = accum.find('\n')) != std::string::npos) {
            std::string line = accum.substr(0, pos);
            accum.erase(0, pos + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;

            log(addr + " > " + line);
            std::string resp = handle(bank, line);
            send_all(resp);
            if (resp == "BYE") goto done;
        }
    }
done:
    close(fd);
    log("disconnect " + addr);
}

int main() {
    Bank bank("accounts.dat");
    log("bank loaded — data file: accounts.dat");

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return 1; }

    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(PORT);

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(srv, BACKLOG) < 0) { perror("listen"); return 1; }

    log("listening on port " + std::to_string(PORT));

    while (true) {
        sockaddr_in cli{};
        socklen_t len = sizeof(cli);
        int fd = accept(srv, (sockaddr*)&cli, &len);
        if (fd < 0) { perror("accept"); continue; }

        std::string cli_addr = std::string(inet_ntoa(cli.sin_addr)) + ":" + std::to_string(ntohs(cli.sin_port));
        std::thread(client_session, fd, std::ref(bank), cli_addr).detach();
    }
}
