# Expense Tracker

A small command-line C++17 program to add, list, search, delete and save personal expenses.

## Build and run
```
g++ -std=c++17 main.cpp expense_manager.cpp -o app
./app
```

## Run tests
```
g++ -std=c++17 tests.cpp expense_manager.cpp -o tests
./tests
```

Expenses are stored in `expenses.txt`, one per line, like `1|2027-06-01|Food|250.50|Lunch`.
I chose a pipe-delimited format because it is human-readable, trivial to parse with `std::getline`, and
`|` rarely appears in normal descriptions (the program rejects it in input so the file can't be corrupted).

## Next steps
I would add an "edit expense" option and totals per category. I would also put file I/O behind a small
interface so the manager can be tested without touching the disk.