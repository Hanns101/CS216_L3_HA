// Lab #3: Pointers Sort & Search — Full Solution
// NOTE: Read the notes at the bottom for test data and tips.

#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cctype>   // tolower
#include <cstdlib>  // std::exit

using std::cin;
using std::cout;
using std::endl;
using std::string;
using std::ifstream;
using std::setw;
using std::left;
using std::right;
using std::fixed;
using std::setprecision;

static const int MAX_ACCOUNTS = 1024; // file-scope constant allowed

// ----------------------------- Helpers ---------------------------------

static string toLowerCopy(const string& s) {
    string t = s;
    for (size_t i = 0; i < t.size(); ++i) {
        t[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(t[i])));
    }
    return t;
}

static bool ciContains(const string& hay, const string& needle) {
    string H = toLowerCopy(hay);
    string N = toLowerCopy(needle);
    return H.find(N) != string::npos;
}

static void pauseLine() {
    cout << "\nPress ENTER to continue...";
    cin.ignore(10000, '\n');
}

// --------------------------- BankAccount --------------------------------

class BankAccount {
private:
    int accountID;
    string firstName;
    string lastName;
    string email;
    string ssn;       // formatted "123-45-6789"
    double balance;   // present/available treated as one field here

public:
    BankAccount()
        : accountID(0), firstName(""), lastName(""),
          email(""), ssn(""), balance(0.0) {}

    BankAccount(int id, const string& fn, const string& ln,
                const string& em, const string& s, double bal)
        : accountID(id), firstName(fn), lastName(ln),
          email(em), ssn(s), balance(bal) {}

    // getters
    int getID() const { return accountID; }
    const string& getFirst() const { return firstName; }
    const string& getLast()  const { return lastName;  }
    const string& getEmail() const { return email; }
    const string& getSSN()   const { return ssn; }
    double getBalance() const { return balance; }

    // parsing helper from CSV line
    // expected: id,first,last,email,ssn,balance
    static bool parseLine(const string& line, BankAccount& out) {
        // very small CSV reader (no quotes in input spec)
        string fields[6];
        int idx = 0;
        string cur = "";
        for (size_t i = 0; i < line.size(); ++i) {
            char ch = line[i];
            if (ch == ',') {
                if (idx < 6) fields[idx++] = cur;
                cur.clear();
            } else {
                cur.push_back(ch);
            }
        }
        if (idx < 6) fields[idx++] = cur;
        if (idx != 6) return false;

        // trim spaces (minimal)
        for (int i = 0; i < 6; ++i) {
            while (!fields[i].empty() && (fields[i][0] == ' ' || fields[i][0] == '\t'))
                fields[i].erase(fields[i].begin());
            while (!fields[i].empty() && (fields[i].back() == ' ' || fields[i].back() == '\t'))
                fields[i].pop_back();
        }
        int id = std::atoi(fields[0].c_str());
        double bal = std::atof(fields[5].c_str());

        out = BankAccount(id, fields[1], fields[2], fields[3], fields[4], bal);
        return true;
    }
};

// ------------------------------- Bank -----------------------------------

class Bank {
private:
    BankAccount* records;           // dynamic array of records
    BankAccount** pList;            // parallel array of pointers (for sort/search/print)
    int capacity;
    int size;

    // inner bubble sort that swaps pointers only
    void bubbleSortBy(int key) {
        // 0=id, 1=first, 2=last, 3=email, 4=ssn, 5=balance
        bool swapped = true;
        int n = size;
        while (swapped) {
            swapped = false;
            for (int i = 0; i < n - 1; ++i) {
                bool shouldSwap = false;
                switch (key) {
                    case 0: shouldSwap = (pList[i]->getID()    > pList[i+1]->getID()); break;
                    case 1: shouldSwap = (toLowerCopy(pList[i]->getFirst())
                                         > toLowerCopy(pList[i+1]->getFirst())); break;
                    case 2: shouldSwap = (toLowerCopy(pList[i]->getLast())
                                         > toLowerCopy(pList[i+1]->getLast())); break;
                    case 3: shouldSwap = (toLowerCopy(pList[i]->getEmail())
                                         > toLowerCopy(pList[i+1]->getEmail())); break;
                    case 4: shouldSwap = (toLowerCopy(pList[i]->getSSN())
                                         > toLowerCopy(pList[i+1]->getSSN())); break;
                    case 5: shouldSwap = (pList[i]->getBalance() > pList[i+1]->getBalance()); break;
                    default: break;
                }
                if (shouldSwap) {
                    BankAccount* tmp = pList[i];
                    pList[i] = pList[i+1];
                    pList[i+1] = tmp;
                    swapped = true;
                }
            }
            --n; // small optimization
        }
    }

public:
    Bank()
        : records(0), pList(0), capacity(MAX_ACCOUNTS), size(0) {
        records = new BankAccount[capacity];
        pList   = new BankAccount*[capacity];
        for (int i = 0; i < capacity; ++i) pList[i] = 0;
    }

    // Rule of Three
    Bank(const Bank& other)
        : records(0), pList(0), capacity(other.capacity), size(other.size) {
        records = new BankAccount[capacity];
        pList   = new BankAccount*[capacity];
        for (int i = 0; i < size; ++i) {
            records[i] = other.records[i];
            pList[i]   = &records[i];
        }
        for (int i = size; i < capacity; ++i) pList[i] = 0;
    }

    Bank& operator=(const Bank& other) {
        if (this != &other) {
            delete [] records;
            delete [] pList;
            capacity = other.capacity;
            size = other.size;
            records = new BankAccount[capacity];
            pList   = new BankAccount*[capacity];
            for (int i = 0; i < size; ++i) {
                records[i] = other.records[i];
                pList[i]   = &records[i];
            }
            for (int i = size; i < capacity; ++i) pList[i] = 0;
        }
        return *this;
    }

    ~Bank() {
        delete [] records;
        delete [] pList;
        records = 0;
        pList = 0;
        capacity = 0;
        size = 0;
    }

    int getSize() const { return size; }

    // ----------- I/O -------------

    void loadFromFile(const string& filename) {
        ifstream fin(filename.c_str());
        if (!fin) {
            cout << "Cannot open file: " << filename << endl;
            std::exit(1);
        }
        string line;
        size = 0;
        while (std::getline(fin, line)) {
            if (line.size() == 0) continue;
            if (size >= capacity) break;
            BankAccount rec;
            if (BankAccount::parseLine(line, rec)) {
                records[size] = rec;
                pList[size] = &records[size];
                ++size;
            }
        }
        fin.close();
        cout << size << " record(s) loaded.\n";
    }

    void printHeader() const {
        cout << left  << setw(7)  << "ID"
             << left  << setw(14) << "First"
             << left  << setw(14) << "Last"
             << left  << setw(26) << "Email"
             << left  << setw(15) << "SSN"
             << right << setw(12) << "Balance" << endl;
        cout << string(88, '-') << endl;
    }

    void printAll(bool usePointers = true) const {
        printHeader();
        cout << fixed << setprecision(2);
        if (usePointers) {
            for (int i = 0; i < size; ++i) {
                const BankAccount* p = pList[i];
                cout << left  << setw(7)  << p->getID()
                     << left  << setw(14) << p->getFirst()
                     << left  << setw(14) << p->getLast()
                     << left  << setw(26) << p->getEmail()
                     << left  << setw(15) << p->getSSN()
                     << right << setw(12) << p->getBalance() << endl;
            }
        } else {
            for (int i = 0; i < size; ++i) {
                const BankAccount& r = records[i];
                cout << left  << setw(7)  << r.getID()
                     << left  << setw(14) << r.getFirst()
                     << left  << setw(14) << r.getLast()
                     << left  << setw(26) << r.getEmail()
                     << left  << setw(15) << r.getSSN()
                     << right << setw(12) << r.getBalance() << endl;
            }
        }
    }

    // ----------- Sorting -------------

    enum SortKey { BY_ID = 0, BY_FIRST = 1, BY_LAST = 2, BY_EMAIL = 3, BY_SSN = 4, BY_BAL = 5 };

    void sortMenuWrapper() {
        enum SortMenu { S_ID=1, S_FIRST, S_LAST, S_EMAIL, S_SSN, S_BAL, S_BACK };
        int choice = 0;
        do {
            cout << "\n=== Sort Submenu ===\n"
                 << "1) By ID\n"
                 << "2) By First Name\n"
                 << "3) By Last Name\n"
                 << "4) By Email\n"
                 << "5) By SSN\n"
                 << "6) By Balance\n"
                 << "7) Back to Main\n"
                 << "Enter choice: ";
            cin >> choice;
            cin.ignore(10000, '\n');

            bool didSort = false;
            switch (choice) {
                case S_ID:    bubbleSortBy(BY_ID);    didSort = true; break;
                case S_FIRST: bubbleSortBy(BY_FIRST); didSort = true; break;
                case S_LAST:  bubbleSortBy(BY_LAST);  didSort = true; break;
                case S_EMAIL: bubbleSortBy(BY_EMAIL); didSort = true; break;
                case S_SSN:   bubbleSortBy(BY_SSN);   didSort = true; break;
                case S_BAL:   bubbleSortBy(BY_BAL);   didSort = true; break;
                case S_BACK:  cout << "Returning to main menu...\n"; break;
                default:      cout << "Invalid choice. Try again.\n"; break;
            }
            if (didSort) {
                cout << "\nSorted.\n";
                printAll(true); // print via pointer order
                pauseLine();
            }
        } while (choice != S_BACK);
    }

    // ----------- Searching -------------

    // General single pass search across ID/First/Last/Email/SSN (partial, case-insensitive)
    void searchGeneral() const {
        cout << "Enter a keyword (ID/first/last/email/SSN; partial OK, case-insensitive): ";
        string q;
        std::getline(cin, q);

        bool found = false;
        printHeader();
        cout << fixed << setprecision(2);
        string qLower = toLowerCopy(q);

        for (int i = 0; i < size; ++i) {
            const BankAccount& r = records[i];
            bool match = false;

            // numeric ID exact if q is digits
            bool allDigits = true;
            for (size_t k = 0; k < q.size(); ++k) {
                if (!std::isdigit(static_cast<unsigned char>(q[k]))) { allDigits = false; break; }
            }
            if (allDigits && q.size() > 0) {
                int qid = std::atoi(q.c_str());
                if (r.getID() == qid) match = true;
            }

            if (!match) {
                if (ciContains(r.getFirst(), qLower)) match = true;
                else if (ciContains(r.getLast(), qLower)) match = true;
                else if (ciContains(r.getEmail(), qLower)) match = true;
                else if (ciContains(r.getSSN(), qLower)) match = true;
            }

            if (match) {
                found = true;
                cout << left  << setw(7)  << r.getID()
                     << left  << setw(14) << r.getFirst()
                     << left  << setw(14) << r.getLast()
                     << left  << setw(26) << r.getEmail()
                     << left  << setw(15) << r.getSSN()
                     << right << setw(12) << r.getBalance() << endl;
            }
        }
        if (!found) cout << "(no matches)\n";
    }

    // Balance search by ±percent range (default 20%)
    void searchByBalance() const {
        double target = 0.0;
        double percent = 20.0;
        cout << "Target balance: ";
        cin >> target;
        cout << "Percent range (+/-). Enter 0..100 (default 20): ";
        cin >> percent;
        cin.ignore(10000, '\n');
        if (percent < 0.0) percent = 0.0;
        double delta = target * (percent / 100.0);
        double lo = target - delta;
        double hi = target + delta;

        printHeader();
        cout << fixed << setprecision(2);
        bool found = false;
        for (int i = 0; i < size; ++i) {
            const BankAccount& r = records[i];
            if (r.getBalance() >= lo && r.getBalance() <= hi) {
                found = true;
                cout << left  << setw(7)  << r.getID()
                     << left  << setw(14) << r.getFirst()
                     << left  << setw(14) << r.getLast()
                     << left  << setw(26) << r.getEmail()
                     << left  << setw(15) << r.getSSN()
                     << right << setw(12) << r.getBalance() << endl;
            }
        }
        if (!found) {
            cout << "(no records in [" << lo << ", " << hi << "])\n";
        } else {
            cout << "Lower/Upper limits shown implicitly: [" << lo << ", " << hi << "]\n";
        }
    }
};

// ------------------------------ UI / Main --------------------------------

enum MainMenu { M_SORT = 1, M_SEARCH, M_SEARCH_BAL, M_PRINT, M_QUIT };

static void printMainMenu() {
    cout << "\n========== MAIN MENU ==========\n"
         << "1) Sort accounts (pointer Bubble Sort)\n"
         << "2) Search (ID/Name/Email/SSN — partial, case-insensitive)\n"
         << "3) Search by Balance (±percent range)\n"
         << "4) Print all (current pointer order)\n"
         << "5) Quit\n"
         << "Choose: ";
}

int main() {
    Bank bank;

    // ----- Load data -----
    string dataFile;
    cout << "Enter input file name (e.g., accounts.txt): ";
    std::getline(cin, dataFile);
    if (dataFile.size() == 0) dataFile = "accounts.txt";
    bank.loadFromFile(dataFile);

    int choice = 0;
    do {
        printMainMenu();
        cin >> choice;
        cin.ignore(10000, '\n');

        switch (choice) {
            case M_SORT:
                bank.sortMenuWrapper();
                break;
            case M_SEARCH:
                bank.searchGeneral();
                pauseLine();
                break;
            case M_SEARCH_BAL:
                bank.searchByBalance();
                pauseLine();
                break;
            case M_PRINT:
                bank.printAll(true);
                pauseLine();
                break;
            case M_QUIT:
                cout << "Goodbye!\n";
                break;
            default:
                cout << "Invalid choice. Try again.\n";
        }
    } while (choice != M_QUIT);

    return 0;
}

/*
================== Sample Test Data (put in "accounts.txt") ==================
1001,Ada,Lovelace,ada@bank.com,123-45-6789,50500.75
1002,Alan,Turing,alan@bank.com,111-22-3333,42500.10
1003,Grace,Hopper,grace@bank.com,222-33-4444,57500.00
1004,Katherine,Johnson,kj@bank.com,333-44-5555,62000.50
1005,Dennis,Ritchie,dmr@bank.com,444-55-6666,48500.00
1006,Barbara,Liskov,bl@bank.com,555-66-7777,57000.25
1007,Donald,Knuth,dek@bank.com,666-77-8888,53000.00
1008,Edsger,Dijkstra,ewd@bank.com,777-88-9999,42000.00
==============================================================================
NOTES:
- Sorting swaps *pointers* in pList only (records remain intact).
- The general Search runs through objects ONCE and matches:
  * exact numeric ID if you typed digits only
  * partial, case-insensitive on first/last/email/SSN
- Balance search asks for target and a ±percent (default 20%).
- No STL containers/algorithms are used; only basic headers.
- Menus use enums; Sort submenu includes "Back to main".
*/
