#include "account.h"
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

static constexpr double MIN_BALANCE = 500.0;

Account::Account(long id, const std::string& fname, const std::string& lname, double balance)
    : id_(id), first_name_(fname), last_name_(lname), balance_(balance) {
    record("OPEN", balance);
}

bool Account::can_deposit(double amount) const {
    return std::isfinite(amount) && amount > 0 && std::isfinite(balance_ + amount);
}

bool Account::deposit(double amount) {
    if (!can_deposit(amount)) return false;
    balance_ += amount;
    record("DEPOSIT", amount);
    return true;
}

bool Account::withdraw(double amount) {
    if (!std::isfinite(amount) || amount <= 0 || balance_ - amount < MIN_BALANCE) return false;
    balance_ -= amount;
    record("WITHDRAW", amount);
    return true;
}

bool Account::transfer_out(double amount) {
    if (!std::isfinite(amount) || amount <= 0 || balance_ - amount < MIN_BALANCE) return false;
    balance_ -= amount;
    record("TRANSFER_OUT", amount);
    return true;
}

void Account::record(const std::string& type, double amount) {
    history_.push_back({type, amount, balance_, std::time(nullptr)});
}

std::string Account::serialize() const {
    std::ostringstream oss;
    oss << id_ << "|" << first_name_ << "|" << last_name_ << "|"
        << std::setprecision(std::numeric_limits<double>::max_digits10) << balance_;
    return oss.str();
}

Account Account::deserialize(const std::string& line) {
    std::istringstream iss(line);
    std::string tok;
    std::vector<std::string> parts;
    while (std::getline(iss, tok, '|')) parts.push_back(tok);
    if (parts.size() < 4) throw std::runtime_error("corrupt record: " + line);
    const double balance = std::stod(parts[3]);
    if (!std::isfinite(balance)) throw std::runtime_error("non-finite balance");
    return Account(std::stol(parts[0]), parts[1], parts[2], balance);
}
