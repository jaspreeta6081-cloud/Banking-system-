#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <limits>
using namespace std;

// ===============================
// XOR ENCRYPTION (FIXED)
// ===============================
string xorEncrypt(const string &data, char key = 'K') {
    string result = data;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] ^= key;
    }
    return result;
}

// ===============================
// SIMPLE HASH (DJB2)
// ===============================
string simpleHash(const string &input) {
    unsigned long hash = 5381;
    for (char c : input)
        hash = ((hash << 5) + hash) + c;
    return to_string(hash);
}

// ===============================
// TRANSACTION CLASS
// ===============================
class Transaction {
private:
    int id;
    string type;
    double amount;
    string date;

public:
    Transaction(int i, string t, double a, string d)
        : id(i), type(t), amount(a), date(d) {}

    int getID() const { return id; }
    string getType() const { return type; }
    double getAmount() const { return amount; }
    string getDate() const { return date; }

    void display() const {
        cout << "ID: " << id
             << " | Type: " << type
             << " | Amount: $" << amount
             << " | Date: " << date << "\n";
    }

    void saveToFile(ofstream &out) const {
        out << xorEncrypt(to_string(id)) << "\n";
        out << xorEncrypt(type) << "\n";
        out << xorEncrypt(to_string(amount)) << "\n";
        out << xorEncrypt(date) << "\n";
    }

    static Transaction loadFromFile(ifstream &in) {
        string idStr, typeStr, amtStr, dateStr;

        getline(in, idStr);
        getline(in, typeStr);
        getline(in, amtStr);
        getline(in, dateStr);

        return Transaction(
            stoi(xorEncrypt(idStr)),
            xorEncrypt(typeStr),
            stod(xorEncrypt(amtStr)),
            xorEncrypt(dateStr)
        );
    }
};

// ===============================
// USER STRUCT
// ===============================
struct User {
    string username;
    string passHash;
    string role;
};

// ===============================
// USER LOADING
// ===============================
void loadUsers(vector<User> &users) {
    ifstream in("users.txt");

    if (!in) {
        cout << "User file not found. Creating default admin.\n";
        ofstream out("users.txt");
        out << "admin\n" << simpleHash("admin123") << "\nadmin\n";
        out.close();
        users.push_back({"admin", simpleHash("admin123"), "admin"});
        return;
    }

    while (true) {
        string u, p, r;
        if (!getline(in, u)) break;
        getline(in, p);
        getline(in, r);

        if (u.empty()) break;
        users.push_back({u, p, r});
    }
}

// ===============================
// LOGIN
// ===============================
int login(const vector<User> &users) {
    string u, p;
    cout << "\n===== LOGIN =====\n";
    cout << "Username: ";
    cin >> u;
    cout << "Password: ";
    cin >> p;

    string hash = simpleHash(p);

    for (size_t i = 0; i < users.size(); i++) {
        if (users[i].username == u && users[i].passHash == hash) {
            cout << "Login successful (" << users[i].role << ")\n";
            return i;
        }
    }

    cout << "Invalid login.\n";
    return -1;
}

// ===============================
// INPUT VALIDATION FOR AMOUNT
// ===============================
double getValidAmount() {
    double amount;
    while (true) {
        cin >> amount;
        if (cin.fail() || amount <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid amount. Enter positive number: ";
        } else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return amount;
        }
    }
}

// ===============================
// MENU
// ===============================
void menu() {
    cout << "\nBanking Menu:\n";
    cout << "1. Deposit\n";
    cout << "2. Withdraw\n";
    cout << "3. Check Balance\n";
    cout << "4. Show All Transactions\n";
    cout << "5. Delete Transaction (Admin Only)\n";
    cout << "6. Search Transaction by ID\n";
    cout << "7. Save Transactions\n";
    cout << "8. Load Transactions\n";
    cout << "9. Exit\n";
    cout << "Enter choice: ";
}

// ===============================
// SAVE & LOAD TRANSACTIONS
// ===============================
void saveTransactions(const vector<Transaction> &tx, const string &file) {
    ofstream out(file);
    if (!out) {
        cout << "Error writing file.\n";
        return;
    }
    for (const auto &t : tx) t.saveToFile(out);
    out.close();
    cout << "Transactions saved.\n";
}

void loadTransactions(vector<Transaction> &tx, const string &file, double &balance, int &idCounter) {
    ifstream in(file);
    if (!in) {
        cout << "Transaction file not found.\n";
        return;
    }

    tx.clear();
    balance = 0;

    while (true) {
        if (in.peek() == EOF) break;
        Transaction t = Transaction::loadFromFile(in);
        tx.push_back(t);

        if (t.getType() == "Deposit") balance += t.getAmount();
        if (t.getType() == "Withdraw") balance -= t.getAmount();

        if (t.getID() >= idCounter) idCounter = t.getID() + 1;
    }

    cout << "Transactions loaded.\n";
}

// ===============================
// MAIN
// ===============================
int main() {
    vector<User> users;
    loadUsers(users);

    int logged;
    do {
        logged = login(users);
    } while (logged == -1);

    string role = users[logged].role;

    vector<Transaction> transactions;
    string file = "transactions.txt";

    double balance = 0.0;
    int idCounter = 1;

    loadTransactions(transactions, file, balance, idCounter);

    int choice;

    do {
        menu();
        cin >> choice;
        cin.ignore();

        if (choice == 1) {
            double amount;
            string date;

            cout << "Amount: $";
            amount = getValidAmount();
            cout << "Date (YYYY-MM-DD): ";
            cin >> date;

            balance += amount;
            transactions.emplace_back(idCounter++, "Deposit", amount, date);

        } else if (choice == 2) {
            double amount;
            string date;

            cout << "Amount: $";
            amount = getValidAmount();

            if (amount > balance) {
                cout << "Insufficient funds.\n";
                continue;
            }

            cout << "Date (YYYY-MM-DD): ";
            cin >> date;

            balance -= amount;
            transactions.emplace_back(idCounter++, "Withdraw", amount, date);

        } else if (choice == 3) {
            cout << "Balance: $" << balance << "\n";

        } else if (choice == 4) {
            if (transactions.empty()) cout << "No transactions.\n";
            else for (const auto &t : transactions) t.display();

        } else if (choice == 5) {
            if (role != "admin") {
                cout << "Admin only.\n";
                continue;
            }
            int id;
            cout << "Enter ID: ";
            cin >> id;

            bool removed = false;
            for (auto it = transactions.begin(); it != transactions.end(); ++it) {
                if (it->getID() == id) {
                    transactions.erase(it);
                    cout << "Transaction deleted.\n";
                    removed = true;
                    break;
                }
            }
            if (!removed) cout << "Not found.\n";

        } else if (choice == 6) {
            int id;
            cout << "Enter ID: ";
            cin >> id;

            bool found = false;
            for (const auto &t : transactions) {
                if (t.getID() == id) {
                    t.display();
                    found = true;
                    break;
                }
            }
            if (!found) cout << "Not found.\n";

        } else if (choice == 7) {
            saveTransactions(transactions, file);

        } else if (choice == 8) {
            loadTransactions(transactions, file, balance, idCounter);

        } else if (choice == 9) {
            cout << "Goodbye!\n";
        }

    } while (choice != 9);

    return 0;
}
