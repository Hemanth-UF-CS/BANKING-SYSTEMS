#include "bank.h"
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>

Bank::Bank(const std::string& data_file) : data_file_(data_file) {
    load();
}

Bank::~Bank() {
    std::lock_guard<std::mutex> lk(mu_);
    save();
}

void Bank::load() {
    std::ifstream f(data_file_);
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        try {
            Account a = Account::deserialize(line);
            if (a.id() >= next_id_) next_id_ = a.id() + 1;
            accounts_[a.id()] = a;
        } catch (...) {}
    }
}

void Bank::save() {
    std::ofstream f(data_file_, std::ios::trunc);
    for (auto& [id, acc] : accounts_)
        f << acc.serialize() << "\n";
}

std::string Bank::open_account(const std::string& fname, const std::string& lname, double balance) {
    if (!std::isfinite(balance) || balance < 500) return "ERR minimum opening balance is 500";
    std::lock_guard<std::mutex> lk(mu_);
    long id = next_id_++;
    accounts_.emplace(id, Account(id, fname, lname, balance));
    save();
    return "OK " + std::to_string(id);
}

std::string Bank::balance(long id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = accounts_.find(id);
    if (it == accounts_.end()) return "ERR account not found";
    std::ostringstream oss;
    oss << "OK " << it->second.first_name() << " " << it->second.last_name()
        << " balance=" << std::fixed << std::setprecision(2) << it->second.balance();
    return oss.str();
}

std::string Bank::deposit(long id, double amount) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = accounts_.find(id);
    if (it == accounts_.end()) return "ERR account not found";
    if (!it->second.deposit(amount)) return "ERR invalid amount";
    save();
    std::ostringstream oss;
    oss << "OK balance=" << std::fixed << std::setprecision(2) << it->second.balance();
    return oss.str();
}

std::string Bank::withdraw(long id, double amount) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = accounts_.find(id);
    if (it == accounts_.end()) return "ERR account not found";
    if (!it->second.withdraw(amount)) return "ERR insufficient funds or invalid amount";
    save();
    std::ostringstream oss;
    oss << "OK balance=" << std::fixed << std::setprecision(2) << it->second.balance();
    return oss.str();
}

std::string Bank::transfer(long from, long to, double amount) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it_from = accounts_.find(from);
    auto it_to   = accounts_.find(to);
    if (it_from == accounts_.end()) return "ERR source account not found";
    if (it_to   == accounts_.end()) return "ERR destination account not found";
    if (it_from != it_to && !it_to->second.can_deposit(amount)) {
        return "ERR invalid amount or destination balance would overflow";
    }
    if (!it_from->second.transfer_out(amount)) return "ERR insufficient funds";
    it_to->second.deposit(amount);
    save();
    return "OK transferred";
}

std::string Bank::close_account(long id) {
    std::lock_guard<std::mutex> lk(mu_);
    if (!accounts_.erase(id)) return "ERR account not found";
    save();
    return "OK closed";
}

std::string Bank::list_accounts() {
    std::lock_guard<std::mutex> lk(mu_);
    if (accounts_.empty()) return "OK (no accounts)";
    std::ostringstream oss;
    oss << "OK\n";
    for (auto& [id, acc] : accounts_)
        oss << "  " << id << "  " << acc.first_name() << " " << acc.last_name()
            << "  $" << std::fixed << std::setprecision(2) << acc.balance() << "\n";
    return oss.str();
}

std::string Bank::history(long id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = accounts_.find(id);
    if (it == accounts_.end()) return "ERR account not found";
    std::ostringstream oss;
    oss << "OK\n";
    for (auto& tx : it->second.history()) {
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&tx.timestamp));
        oss << "  " << buf << "  " << tx.type
            << "  " << std::fixed << std::setprecision(2) << tx.amount
            << "  bal=" << tx.balance_after << "\n";
    }
    return oss.str();
}
