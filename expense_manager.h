#ifndef EXPENSE_MANAGER_H
#define EXPENSE_MANAGER_H

#include <string>
#include <vector>

struct Expense {
    int id;
    std::string date;        // e.g. "2027-06-01", stored as text, no date parsing
    std::string category;
    double amount;
    std::string description;
};

class ExpenseManager {
    std::vector<Expense> expenses;

public:
    bool addExpense(const Expense& e);          // false if duplicate id or invalid
    bool deleteExpense(int id);                 // false if not found
    void listAll() const;
    void searchByCategory(const std::string& category) const;
    double total() const;
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path); // missing file -> false, no crash
    static bool isValidAmount(const std::string& input, double& out);

    // Small helpers (used by main.cpp and the tests)
    int size() const;
    int nextId() const;                         // highest id + 1 (1 if empty)
    const std::vector<Expense>& getExpenses() const;
};

#endif