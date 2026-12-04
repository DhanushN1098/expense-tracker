#include <cassert>
#include <cstdio>      // std::remove, to delete the temporary test file
#include <fstream>
#include <iostream>

#include "expense_manager.h"

static Expense makeExpense(int id, const std::string& date, const std::string& category,
                           double amount, const std::string& description) {
    return Expense{id, date, category, amount, description};
}

static bool nearlyEqual(double a, double b) {
    double diff = a - b;
    return diff < 0.001 && diff > -0.001;
}

// Tests use their own temporary file, never the real expenses.txt.
static const char* TEMP_FILE = "test_expenses_tmp.txt";

static void testAddAndDuplicate() {
    ExpenseManager manager;
    assert(manager.size() == 0);
    assert(manager.addExpense(makeExpense(1, "2027-06-01", "Food", 250.50, "Lunch")));
    assert(manager.size() == 1);
    assert(manager.addExpense(makeExpense(2, "2027-06-02", "Travel", 80.00, "Bus")));
    assert(manager.size() == 2);

    assert(!manager.addExpense(makeExpense(1, "2027-06-03", "Food", 10.00, "Duplicate id")));
    assert(manager.size() == 2);
}

static void testDelete() {
    ExpenseManager manager;
    manager.addExpense(makeExpense(1, "2027-06-01", "Food", 10.00, "A"));
    manager.addExpense(makeExpense(2, "2027-06-02", "Food", 20.00, "B"));
    manager.addExpense(makeExpense(3, "2027-06-03", "Food", 30.00, "C"));

    assert(manager.deleteExpense(2));
    assert(manager.size() == 2);
    assert(manager.getExpenses()[0].id == 1);
    assert(manager.getExpenses()[1].id == 3);

    assert(!manager.deleteExpense(99));
    assert(manager.size() == 2);
}

static void testIsValidAmount() {
    double value = 0;
    assert(!ExpenseManager::isValidAmount("-5", value));
    assert(!ExpenseManager::isValidAmount("0", value));
    assert(!ExpenseManager::isValidAmount("abc", value));
    assert(!ExpenseManager::isValidAmount("", value));
    assert(!ExpenseManager::isValidAmount("12abc", value));

    assert(ExpenseManager::isValidAmount("250.50", value));
    assert(nearlyEqual(value, 250.50));
}

static void testSaveAndLoadRoundTrip() {
    ExpenseManager original;
    original.addExpense(makeExpense(1, "2027-06-01", "Food", 250.50, "Lunch"));
    original.addExpense(makeExpense(7, "2027-06-09", "Travel", 1200.00, "Train to Pune"));
    assert(original.saveToFile(TEMP_FILE));

    ExpenseManager loaded;
    assert(loaded.loadFromFile(TEMP_FILE));
    assert(loaded.size() == 2);

    for (int i = 0; i < 2; i++) {
        const Expense& a = original.getExpenses()[i];
        const Expense& b = loaded.getExpenses()[i];
        assert(a.id == b.id);
        assert(a.date == b.date);
        assert(a.category == b.category);
        assert(nearlyEqual(a.amount, b.amount));
        assert(a.description == b.description);
    }
    std::remove(TEMP_FILE);
}

static void testLoadMissingFile() {
    ExpenseManager manager;
    assert(!manager.loadFromFile("this_file_does_not_exist.txt"));
    assert(manager.size() == 0);
}

// Extra test: validation rules in addExpense
static void testAddRejectsInvalid() {
    ExpenseManager manager;
    assert(!manager.addExpense(makeExpense(1, "", "Food", 10.00, "no date")));
    assert(!manager.addExpense(makeExpense(2, "2027-06-01", "", 10.00, "no category")));
    assert(!manager.addExpense(makeExpense(3, "2027-06-01", "Food", 0.0, "zero")));
    assert(!manager.addExpense(makeExpense(4, "2027-06-01", "Food", -5.0, "negative")));
    assert(!manager.addExpense(makeExpense(5, "2027-06-01", "Food", 5.0, "has|pipe")));
    assert(manager.size() == 0);
}

// Extra test: malformed lines are skipped, good lines (even with an empty description) load
static void testMalformedLinesAreSkipped() {
    {
        std::ofstream out(TEMP_FILE);
        out << "1|2027-06-01|Food|250.50|Lunch\n";
        out << "this is not a valid record\n";
        out << "2|2027-06-02|Travel|abc|Bus\n";
        out << "3|2027-06-03|Books|99.00|Novel\n";
        out << "4|2027-06-04|Misc|5.00|\n";
    }
    ExpenseManager manager;
    assert(manager.loadFromFile(TEMP_FILE));
    assert(manager.size() == 3);
    assert(manager.getExpenses()[0].id == 1);
    assert(manager.getExpenses()[1].id == 3);
    assert(manager.getExpenses()[2].id == 4);
    assert(manager.getExpenses()[2].description == "");
    std::remove(TEMP_FILE);
}

int main() {
    testAddAndDuplicate();
    testDelete();
    testIsValidAmount();
    testSaveAndLoadRoundTrip();
    testLoadMissingFile();
    testAddRejectsInvalid();
    testMalformedLinesAreSkipped();

    std::cout << "All tests passed\n";
    return 0;
}