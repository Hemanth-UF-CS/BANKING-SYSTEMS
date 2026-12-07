#pragma once
#include <string>
#include <vector>
#include <ctime>

struct Transaction {
    std::string type;
    double amount;
    double balance_after;
    std::time_t timestamp;
};

class Account {
public:
    Account() = default;
    Account(long id, const std::string& fname, const std::string& lname, double balance);

    long   id()        const { return id_; }
    std::string first_name() const { return first_name_; }
    std::string last_name()  const { return last_name_; }
    double balance()   const { return balance_; }
    const std::vector<Transaction>& history() const { return history_; }

    bool can_deposit(double amount) const;
    bool deposit(double amount);
    bool withdraw(double amount);
    bool transfer_out(double amount);

    std::string serialize() const;
    static Account deserialize(const std::string& line);

private:
    long        id_ = 0;
    std::string first_name_;
    std::string last_name_;
    double      balance_ = 0.0;
    std::vector<Transaction> history_;

    void record(const std::string& type, double amount);
};
