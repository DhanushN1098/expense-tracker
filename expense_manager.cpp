#include "expense_manager.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

// ---------- small helpers (only visible inside this file) ----------

static bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

// '|' would break the file format, and newlines would split a record in two.
static bool containsForbiddenChar(const std::string& text) {
    return text.find_first_of("|\r\n") != std::string::npos;
}

static std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// Always shows two decimals, e.g. 250.5 -> "250.50"
static std::string formatAmount(double amount) {
    std::ostringstream out;
    out << std::fixed;
    out.precision(2);
    out << amount;
    return out.str();
}

static int findIndexById(const std::vector<Expense>& list, int id) {
    for (int i = 0; i < static_cast<int>(list.size()); i++) {
        if (list[i].id == id) {
            return i;
        }
    }
    return -1;
}

static void printExpense(const Expense& e) {
    std::cout << e.id << " | " << e.date << " | " << e.category << " | "
              << formatAmount(e.amount) << " | " << e.description << "\n";
}

// Parses a whole string as an int ("12" ok, "12abc" and "" are not).
static bool parseInt(const std::string& text, int& out) {
    std::istringstream stream(text);
    int value;
    if (!(stream >> value)) {
        return false;
    }
    stream >> std::ws;              // allow trailing spaces
    if (!stream.eof()) {
        return false;
    }
    out = value;
    return true;
}

// Splits on '|'. getline does not report an empty last field
// (a line ending in '|'), so we add that one by hand.
static std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, '|')) {
        fields.push_back(field);
    }
    if (!line.empty() && line.back() == '|') {
        fields.push_back("");
    }
    return fields;
}

// Turns one line of the file into an Expense. Returns false if malformed.
static bool parseLine(const std::string& line, Expense& out) {
    std::vector<std::string> fields = splitLine(line);
    if (fields.size() != 5) {
        return false;
    }
    Expense e;
    if (!parseInt(fields[0], e.id)) {
        return false;
    }
    if (!ExpenseManager::isValidAmount(fields[3], e.amount)) {
        return false;
    }
    e.date = fields[1];
    e.category = fields[2];
    e.description = fields[4];
    out = e;
    return true;
}

// ---------- ExpenseManager methods ----------

bool ExpenseManager::addExpense(const Expense& e) {
    if (isBlank(e.date) || isBlank(e.category)) {
        return false;
    }
    if (!(e.amount > 0)) {          // written this way so NaN is rejected too
        return false;
    }
    if (containsForbiddenChar(e.date) || containsForbiddenChar(e.category) ||
        containsForbiddenChar(e.description)) {
        return false;
    }
    if (findIndexById(expenses, e.id) != -1) {
        return false;               // duplicate id
    }
    expenses.push_back(e);
    return true;
}

bool ExpenseManager::deleteExpense(int id) {
    int index = findIndexById(expenses, id);
    if (index == -1) {
        return false;
    }
    expenses.erase(expenses.begin() + index);
    return true;
}

void ExpenseManager::listAll() const {
    if (expenses.empty()) {
        std::cout << "No expenses recorded.\n";
        return;
    }
    std::cout << "ID | Date | Category | Amount | Description\n";
    std::cout << "------------------------------------------\n";
    for (const Expense& e : expenses) {
        printExpense(e);
    }
    std::cout << "Total: " << formatAmount(total()) << "\n";
}

void ExpenseManager::searchByCategory(const std::string& category) const {
    std::string wanted = toLower(category);     // case-insensitive match
    bool foundAny = false;
    for (const Expense& e : expenses) {
        if (toLower(e.category) == wanted) {
            printExpense(e);
            foundAny = true;
        }
    }
    if (!foundAny) {
        std::cout << "No expenses found in category \"" << category << "\".\n";
    }
}

double ExpenseManager::total() const {
    double sum = 0;
    for (const Expense& e : expenses) {
        sum += e.amount;
    }
    return sum;
}

bool ExpenseManager::saveToFile(const std::string& path) const {
    std::ofstream out(path);        // overwrites any existing file
    if (!out) {
        return false;
    }
    for (const Expense& e : expenses) {
        out << e.id << '|' << e.date << '|' << e.category << '|'
            << formatAmount(e.amount) << '|' << e.description << '\n';
    }
    return out.good();
}

bool ExpenseManager::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        return false;               // missing file: not an error, just nothing to load
    }
    expenses.clear();

    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        lineNumber++;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();        // handle Windows line endings
        }
        if (isBlank(line)) {
            continue;
        }
        Expense e;
        if (!parseLine(line, e)) {
            std::cout << "Warning: skipping malformed line " << lineNumber
                      << ": " << line << "\n";
            continue;
        }
        if (!addExpense(e)) {
            std::cout << "Warning: skipping invalid or duplicate record on line "
                      << lineNumber << ": " << line << "\n";
        }
    }
    return true;
}

bool ExpenseManager::isValidAmount(const std::string& input, double& out) {
    std::istringstream stream(input);
    double value;
    if (!(stream >> value)) {
        return false;               // "abc" or ""
    }
    stream >> std::ws;              // allow trailing spaces
    if (!stream.eof()) {
        return false;               // "5abc"
    }
    if (!(value > 0)) {
        return false;               // "0" or "-5"
    }
    out = value;                    // only touch 'out' on success
    return true;
}

int ExpenseManager::size() const {
    return static_cast<int>(expenses.size());
}

int ExpenseManager::nextId() const {
    int highest = 0;
    for (const Expense& e : expenses) {
        if (e.id > highest) {
            highest = e.id;
        }
    }
    return highest + 1;
}

const std::vector<Expense>& ExpenseManager::getExpenses() const {
    return expenses;
}