#include <iostream>
#include <string>
#include <cstring>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

static constexpr int    PORT     = 8080;
static constexpr size_t BUF_SIZE = 4096;

static void print_help() {
    std::cout <<
        "Commands:\n"
        "  OPEN <firstname> <lastname> <initial_balance>\n"
        "  BALANCE <account_id>\n"
        "  DEPOSIT <account_id> <amount>\n"
        "  WITHDRAW <account_id> <amount>\n"
        "  TRANSFER <from_id> <to_id> <amount>\n"
        "  HISTORY <account_id>\n"
        "  CLOSE <account_id>\n"
        "  LIST\n"
        "  QUIT\n";
}

int main(int argc, char* argv[]) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_port   = htons(PORT);
    if (inet_pton(AF_INET, host, &srv.sin_addr) <= 0) {
        std::cerr << "invalid address: " << host << "\n";
        return 1;
    }

    if (connect(fd, (sockaddr*)&srv, sizeof(srv)) < 0) {
        perror("connect"); return 1;
    }

    char buf[BUF_SIZE];
    std::string accum;

    auto read_response = [&]() {
        while (true) {
            if (auto pos = accum.find('\n'); pos != std::string::npos) {
                std::string line = accum.substr(0, pos);
                accum.erase(0, pos + 1);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                return line;
            }
            ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
            if (n <= 0) return std::string("ERR connection closed");
            buf[n] = '\0';
            accum += buf;
        }
    };

    std::cout << read_response() << "\n";
    print_help();

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        if (line == "HELP" || line == "help") { print_help(); continue; }

        line += "\n";
        send(fd, line.c_str(), line.size(), 0);

        std::string resp = read_response();
        std::cout << resp << "\n";
        while (!accum.empty()) {
            if (auto pos = accum.find('\n'); pos != std::string::npos) {
                std::string extra = accum.substr(0, pos);
                accum.erase(0, pos + 1);
                if (!extra.empty()) std::cout << extra << "\n";
            } else break;
        }
        if (resp == "BYE") break;
    }

    close(fd);
    return 0;
}
