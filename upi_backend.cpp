#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <fstream>
#include <sstream>
#include <random>
#include <iomanip>
#include <algorithm>
using namespace std;
// For Windows-specific entry point
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#include <shellapi.h>
#endif

// --- Data Structures ---
struct Transaction {
    string transaction_id;
    string type; // "credit" or "debit"
    double amount;
    string description;
};

struct User {
    string username;
    string password;
    double balance;
    vector<Transaction> history;
};

// --- Utility Functions ---
string generate_transaction_id() {
    stringstream ss;
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> distrib(0, 15);
    ss << "TXN";
    for (int i = 0; i < 10; ++i) {
        ss << hex << distrib(gen);
    }
    return ss.str();
}

string escape_json(const string& s) {
    stringstream ss;
    for (char c : s) {
        switch (c) {
            case '"': ss << "\\\""; break;
            case '\\': ss << "\\\\"; break;
            case '\b': ss << "\\b"; break;
            case '\f': ss << "\\f"; break;
            case '\n': ss << "\\n"; break;
            case '\r': ss << "\\r"; break;
            case '\t': ss << "\\t"; break;
            default:
                if ('\x00' <= c && c <= '\x1f') {
                    ss << "\\u" << hex << setw(4) << setfill('0') << static_cast<int>(c);
                } else {
                    ss << c;
                }
        }
    }
    return ss.str();
}

// --- File I/O & State Management ---
map<string, User> users;

void save_user_data(const User& user) {
    ofstream user_file(user.username + ".txt");
    user_file << user.password << endl;
    user_file << fixed << setprecision(2) << user.balance << endl;

    ofstream history_file(user.username + "_history.txt");
    for (const auto& tx : user.history) {
        history_file << tx.transaction_id << "," << tx.type << "," << tx.amount << "," << tx.description << endl;
    }
}

void load_user_data(const string& username) {
    if (users.find(username) == users.end()) return;

    User user;
    user.username = username;

    ifstream user_file(username + ".txt");
    if (user_file.is_open()) {
        user_file >> user.password;
        user_file >> user.balance;
    }

    ifstream history_file(username + "_history.txt");
    if (history_file.is_open()) {
        string line;
        while (getline(history_file, line)) {
            stringstream ss(line);
            string part;
            Transaction tx;
            getline(ss, tx.transaction_id, ',');
            getline(ss, tx.type, ',');
            getline(ss, part, ',');
            try {
                tx.amount = stod(part);
            } catch (const invalid_argument&) {
                tx.amount = 0.0; // Default value on error
            }
            getline(ss, tx.description, ','); // Reads the rest of the line
            user.history.push_back(tx);
        }
    }
    users[username] = user;
}


void initialize_users() {
    vector<pair<string, string>> initial_data = {
        {"john.doe", "password123"},
        {"jane.smith", "pass321"},
        {"alice.eve", "secret1"},
        {"bob.builder", "canwefixit"},
        {"charlie.b", "goodgrief"},
        {"sahibjot.singh", "ss34521"},
        {"HarveySpecter", "mike123"}
    };

    for (const auto& pair : initial_data) {
        string username = pair.first;
        ifstream user_file(username + ".txt");
        if (!user_file.good()) {
            User new_user;
            new_user.username = username;
            new_user.password = pair.second;
            new_user.balance = 5000.00; // Starting balance
            Transaction tx = {generate_transaction_id(), "credit", 5000.00, "Initial account funding"};
            new_user.history.push_back(tx);
            save_user_data(new_user);
        }
        // Add to in-memory map for quick lookup
        users[username] = {};
    }

    // Pre-load all user data
    // *FIXED*: Replaced C++17 structured binding with a C++11/14 compatible loop.
    for (const auto& pair : users) {
        load_user_data(pair.first);
    }
}


// --- API Logic Functions ---
void handle_login(const vector<string>& args) {
    if (args.size() < 2) {
        cout << "{\"status\": \"error\", \"message\": \"Username or password missing.\"}";
        return;
    }
    string username = args[0];
    string password = args[1];
    
    if (users.find(username) != users.end() && users[username].password == password) {
        cout << "{\"status\": \"success\"}";
    } else {
        cout << "{\"status\": \"error\", \"message\": \"Invalid credentials\"}";
    }
}

void handle_balance(const vector<string>& args) {
    if (args.empty()) {
        cout << "{\"status\": \"error\", \"message\": \"User not specified.\"}";
        return;
    }
    string username = args[0];
    if (users.find(username) != users.end()) {
        cout << "{\"status\": \"success\", \"balance\": " << fixed << setprecision(2) << users[username].balance << "}";
    } else {
        cout << "{\"status\": \"error\", \"message\": \"User not found.\"}";
    }
}

void handle_history(const vector<string>& args) {
    if (args.empty()) {
         cout << "{\"status\": \"error\", \"message\": \"User not specified.\"}";
        return;
    }
    string username = args[0];
    if (users.find(username) != users.end()) {
        cout << "{\"status\": \"success\", \"history\": [";
        for (size_t i = 0; i < users[username].history.size(); ++i) {
            const auto& tx = users[username].history[i];
            cout << "{\"transaction_id\": \"" << escape_json(tx.transaction_id) << "\", "
                      << "\"type\": \"" << escape_json(tx.type) << "\", "
                      << "\"amount\": " << fixed << setprecision(2) << tx.amount << ", "
                      << "\"description\": \"" << escape_json(tx.description) << "\"}";
            if (i < users[username].history.size() - 1) {
                cout << ",";
            }
        }
        cout << "]}";
    } else {
         cout << "{\"status\": \"error\", \"message\": \"User not found.\"}";
    }
}

void handle_add_money(const vector<string>& args) {
   if (args.size() < 2) {
        cout << "{\"status\": \"error\", \"message\": \"Invalid arguments for add money.\"}";
        return;
    }
    string username = args[0];
    double amount = 0.0;
    try {
        amount = stod(args[1]);
    } catch(const exception& e) {
        cout << "{\"status\": \"error\", \"message\": \"Invalid amount format.\"}";
        return;
    }

    if (users.find(username) != users.end() && amount > 0) {
        users[username].balance += amount;
        Transaction tx = {generate_transaction_id(), "credit", amount, "Added money to wallet"};
        users[username].history.push_back(tx);
        save_user_data(users[username]);
        cout << "{\"status\": \"success\", \"message\": \"Money added successfully.\"}";
    } else {
        cout << "{\"status\": \"error\", \"message\": \"Invalid user or amount.\"}";
    }
}

void handle_transfer(const vector<string>& args) {
    if (args.size() < 3) {
        cout << "{\"status\": \"error\", \"message\": \"Invalid arguments for transfer.\"}";
        return;
    }
    string sender_name = args[0];
    string receiver_name = args[1];
    double amount = 0.0;
    try {
        amount = stod(args[2]);
    } catch(const exception& e) {
        cout << "{\"status\": \"error\", \"message\": \"Invalid amount format.\"}";
        return;
    }

    if (sender_name == receiver_name) {
         cout << "{\"status\": \"error\", \"message\": \"Cannot send money to yourself.\"}";
        return;
    }

    if (users.find(sender_name) == users.end() || users.find(receiver_name) == users.end() || amount <= 0) {
        cout << "{\"status\": \"error\", \"message\": \"Invalid user or amount.\"}";
        return;
    }

    if (users[sender_name].balance < amount) {
        cout << "{\"status\": \"error\", \"message\": \"Insufficient funds.\"}";
        return;
    }

    // Perform transaction
    users[sender_name].balance -= amount;
    users[receiver_name].balance += amount;

    // Record history for sender
    Transaction sender_tx = {generate_transaction_id(), "debit", amount, "Sent to " + receiver_name};
    users[sender_name].history.push_back(sender_tx);

    // Record history for receiver
    Transaction receiver_tx = {sender_tx.transaction_id, "credit", amount, "Received from " + sender_name};
    users[receiver_name].history.push_back(receiver_tx);

    // Save data
    save_user_data(users[sender_name]);
    save_user_data(users[receiver_name]);

    cout << "{\"status\": \"success\", \"message\": \"Transfer successful.\"}";
}

// --- Main Application Logic ---
void run_app(const vector<string>& args) {
    if (args.empty()) {
        cout << "{\"status\": \"error\", \"message\": \"No command provided.\"}";
        return;
    }

    initialize_users();

    string command = args[0];
    vector<string> command_args(args.begin() + 1, args.end());

    if (command == "login") handle_login(command_args);
    else if (command == "balance") handle_balance(command_args);
    else if (command == "history") handle_history(command_args);
    else if (command == "add") handle_add_money(command_args);
    else if (command == "transfer") handle_transfer(command_args);
    else {
        cout << "{\"status\": \"error\", \"message\": \"Unknown command: " << escape_json(command) << "\"}";
    }
}


#if defined(_WIN32) || defined(_WIN64)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    int argc = 0;
    LPWSTR* argvW = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argvW == NULL) { return 1; }
    
    vector<string> argv;
    for (int i = 0; i < argc; ++i) {
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, argvW[i], -1, NULL, 0, NULL, NULL);
        string arg(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, argvW[i], -1, &arg[0], size_needed, NULL, NULL);
        argv.push_back(arg.substr(0, arg.find('\0'))); // Remove null terminator
    }
    LocalFree(argvW);

    if (argc < 2) {
        return 0; 
    }

    vector<string> app_args(argv.begin() + 1, argv.end());
    run_app(app_args);

    return 0;
}
#else
int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "{\"status\": \"error\", \"message\": \"No command provided.\"}";
        return 1;
    }
    vector<string> args(argv + 1, argv + argc);
    run_app(args);
    return 0;
}
#endif

