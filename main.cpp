#include <iostream>
#include <sstream>
#include <string>

#include "expense_manager.h"

static std::string trim(const std::string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

// Prints a prompt and reads one line. Returns false if input has ended (Ctrl+D / Ctrl+Z).
static bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) {
        return false;
    }
    out = trim(out);
    return true;
}

static bool parseInt(const std::string& text, int& out) {
    std::istringstream stream(text);
    int value;
    if (!(stream >> value)) {
        return false;
    }
    stream >> std::ws;
    if (!stream.eof()) {
        return false;
    }
    out = value;
    return true;
}

static void printMenu() {
    std::cout << "\n=== Expense Tracker ===\n"
              << "1. Add expense\n"
              << "2. List all\n"
              << "3. Delete by id\n"
              << "4. Search by category\n"
              << "5. Save to file\n"
              << "6. Exit (saves first)\n";
}

static void addExpenseFromInput(ExpenseManager& manager) {
    std::string date, category, amountText, description;
    double amount = 0;

    readLine("Date (e.g. 2027-06-01): ", date);
    if (date.empty()) {
        std::cout << "Date cannot be empty.\n";
        return;
    }
    readLine("Category: ", category);
    if (category.empty()) {
        std::cout << "Category cannot be empty.\n";
        return;
    }
    readLine("Amount: ", amountText);
    if (!ExpenseManager::isValidAmount(amountText, amount)) {
        std::cout << "Amount must be a number greater than 0.\n";
        return;
    }
    readLine("Description: ", description);

    Expense e{manager.nextId(), date, category, amount, description};
    if (manager.addExpense(e)) {
        std::cout << "Added expense with id " << e.id << ".\n";
    } else {
        std::cout << "Could not add expense (the '|' character is not allowed).\n";
    }
}

static void deleteExpenseFromInput(ExpenseManager& manager) {
    std::string idText;
    int id = 0;
    readLine("Id to delete: ", idText);
    if (!parseInt(idText, id)) {
        std::cout << "Please enter a whole number.\n";
        return;
    }
    if (manager.deleteExpense(id)) {
        std::cout << "Deleted expense " << id << ".\n";
    } else {
        std::cout << "No expense with id " << id << ".\n";
    }
}

static void searchFromInput(const ExpenseManager& manager) {
    std::string category;
    readLine("Category to search: ", category);
    if (category.empty()) {
        std::cout << "Category cannot be empty.\n";
        return;
    }
    manager.searchByCategory(category);
}

int main() {
    ExpenseManager manager;
    const std::string dataFile = "expenses.txt";

    if (manager.loadFromFile(dataFile)) {
        std::cout << "Loaded " << manager.size() << " expense(s) from "
                  << dataFile << ".\n";
    } else {
        std::cout << "No " << dataFile << " found - starting with an empty list.\n";
    }

    bool running = true;
    while (running) {
        printMenu();
        std::string choice;
        if (!readLine("Choose an option: ", choice)) {
            std::cout << "\n";
            break;                  // input ended; fall through to the save below
        }

        if (choice == "1") {
            addExpenseFromInput(manager);
        } else if (choice == "2") {
            manager.listAll();
        } else if (choice == "3") {
            deleteExpenseFromInput(manager);
        } else if (choice == "4") {
            searchFromInput(manager);
        } else if (choice == "5") {
            if (manager.saveToFile(dataFile)) {
                std::cout << "Saved to " << dataFile << ".\n";
            } else {
                std::cout << "Error: could not write " << dataFile << ".\n";
            }
        } else if (choice == "6") {
            running = false;
        } else {
            std::cout << "Invalid option. Please enter 1-6.\n";
        }
    }

    if (manager.saveToFile(dataFile)) {
        std::cout << "Saved to " << dataFile << ". Goodbye!\n";
    } else {
        std::cout << "Error: could not save to " << dataFile << ".\n";
    }
    return 0;
}