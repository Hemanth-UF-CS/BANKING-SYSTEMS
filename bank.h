#pragma once
#include "account.h"
#include <map>
#include <mutex>
#include <string>

class Bank {
public:
    explicit Bank(const std::string& data_file);
    ~Bank();

    std::string open_account(const std::string& fname, const std::string& lname, double balance);
    std::string balance(long id);
    std::string deposit(long id, double amount);
    std::string withdraw(long id, double amount);
    std::string transfer(long from, long to, double amount);
    std::string close_account(long id);
    std::string list_accounts();
    std::string history(long id);

private:
    std::string        data_file_;
    std::map<long, Account> accounts_;
    long               next_id_ = 1000;
    std::mutex         mu_;

    void load();
    void save();
};
