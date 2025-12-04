#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <stack>
#include <sstream>
#include <iomanip>
#include <openssl/sha.h> // For SHA-256 hashing

using namespace std;

// ------------------------ Customer Class ------------------------
class Customer {
private:
    string name;
    string address;
    int age;

public:
    Customer() {}
    Customer(string n, string a, int ag) : name(n), address(a), age(ag) {}

    string getName() const { return name; }

    void display() const {
        cout << "Name: " << name << "\nAddress: " << address << "\nAge: " << age << "\n";
    }

    void saveToFile(ofstream &out) const {
        out << name << '\n' << address << '\n' << age << '\n';
    }

    static Customer readFromFile(ifstream &in) {
        string n, a;
        int ag;
        getline(in, n);
        getline(in, a);
        if (!(in >> ag)) return Customer();
        in.ignore(); // Ignore leftover newline
        return Customer(n, a, ag);
    }
};

// ------------------------ User Authentication ------------------------
struct User {
    string username;
    string hashedPassword;
    string role; // "admin" or "user"
};

string hashPassword(const string &password) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)password.c_str(), password.size(), hash);
    string hashed;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        char buf[3];
        sprintf(buf, "%02x", hash[i]);
        hashed += buf;
    }
    return hashed;
}

unordered_map<string, User> loadUsers(const string &filename) {
    unordered_map<string, User> users;
    ifstream inFile(filename);
    if (!inFile) {
        cout << "No user file found. Creating default admin user.\n";
        ofstream outFile(filename);
        string defaultAdmin = "admin";
        string defaultPass = hashPassword("admin123");
        outFile << defaultAdmin << '\n' << defaultPass << '\n' << "admin" << '\n';
        users[defaultAdmin] = {defaultAdmin, defaultPass, "admin"};
        outFile.close();
        return users;
    }

    string username, hashedPass, role;
    while (getline(inFile, username) && getline(inFile, hashedPass) && getline(inFile, role)) {
        users[username] = {username, hashedPass, role};
    }
    inFile.close();
    return users;
}

bool authenticate(unordered_map<string, User> &users, string &loggedInUser, string &role) {
    string username, password;
    cout << "Username: ";
    cin >> username;
    cout << "Password: ";
    cin >> password;

    auto it = users.find(username);
    if (it != users.end() && it->second.hashedPassword == hashPassword(password)) {
        loggedInUser = username;
        role = it->second.role;
        return true;
    } else {
        cout << "Invalid credentials!\n";
        return false;
    }
}

// ------------------------ File Handling ------------------------
void saveOrdersToFile(const vector<Customer> &orders, const string &filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cerr << "Error opening file for writing.\n";
        return;
    }
    for (const auto &c : orders) {
        c.saveToFile(outFile);
    }
    outFile.close();
}

vector<Customer> loadOrdersFromFile(const string &filename) {
    vector<Customer> orders;
    ifstream inFile(filename);
    if (!inFile) {
        cout << "No previous transactions found.\n";
        return orders;
    }
    while (!inFile.eof()) {
        Customer c = Customer::readFromFile(inFile);
        if (!inFile.fail()) orders.push_back(c);
    }
    inFile.close();
    return orders;
}

// ------------------------ Main Program ------------------------
int main() {
    vector<Customer> orders = loadOrdersFromFile("transactions.txt");
    unordered_map<string, User> users = loadUsers("users.txt");
    stack<Customer> recentOrders;

    string loggedInUser, role;
    cout << "=== Login ===\n";
    while (!authenticate(users, loggedInUser, role));

    int mainChoice;
    do {
        cout << "\n====== MAIN MENU ======\n";
        cout << "1. New Order\n2. Update Order\n3. Invoice List\n4. Order Info\n5. Exit\n";
        cout << "Enter your choice: ";
        cin >> mainChoice;
        cin.ignore();

        switch (mainChoice) {
        case 1: {
            // New Order
            string name, address;
            int age;
            cout << "Enter Name: ";
            getline(cin, name);
            cout << "Enter Address: ";
            getline(cin, address);
            do {
                cout << "Enter Age: ";
                cin >> age;
                if (age <= 0) cout << "Invalid age!\n";
            } while (age <= 0);
            cin.ignore();

            Customer c(name, address, age);
            orders.push_back(c);
            recentOrders.push(c);
            cout << "Order added successfully!\n";
            break;
        }
        case 2: {
            // Update/Delete Order
            if (role != "admin") {
                cout << "Only admin can update/delete orders!\n";
                break;
            }
            string searchName;
            cout << "Enter customer name to delete: ";
            getline(cin, searchName);
            bool found = false;
            for (auto it = orders.begin(); it != orders.end(); ++it) {
                if (it->getName() == searchName) {
                    orders.erase(it);
                    found = true;
                    cout << "Order deleted!\n";
                    break;
                }
            }
            if (!found) cout << "Order not found.\n";
            break;
        }
        case 3: {
            // Invoice List
            cout << "\n=== All Orders ===\n";
            for (const auto &c : orders) {
                c.display();
                cout << "------------------\n";
            }
            break;
        }
        case 4: {
            // Single Order Info
            string searchName;
            cout << "Enter customer name: ";
            getline(cin, searchName);
            bool found = false;
            for (const auto &c : orders) {
                if (c.getName() == searchName) {
                    c.display();
                    found = true;
                    break;
                }
            }
            if (!found) cout << "Order not found.\n";
            break;
        }
        case 5:
            saveOrdersToFile(orders, "transactions.txt");
            cout << "Data saved. Exiting...\n";
            break;
        default:
            cout << "Invalid choice!\n";
        }
    } while (mainChoice != 5);

    return 0;
}
