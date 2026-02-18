#include <iostream>
#include <unordered_map>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <fstream>
#include <sstream>
#include <chrono>
#include <atomic>

using namespace std;

/* ---------- Database ---------- */
unordered_map<string, string> database;
shared_mutex dbMutex;        // Reader–Writer lock
mutex fileMutex;
atomic<bool> running(true);

/* ---------- Load from Disk ---------- */
void loadDatabase() {
    ifstream file("database.txt");
    string key, value;

    while (file >> key >> value) {
        database[key] = value;
    }
}

/* ---------- Save to Disk ---------- */
void saveDatabase() {
    lock_guard<mutex> fileLock(fileMutex);
    ofstream file("database.txt");

    for (auto &entry : database) {
        file << entry.first << " " << entry.second << endl;
    }
}

/* ---------- Auto Save Thread ---------- */
void autoSave() {
    while (running) {
        this_thread::sleep_for(chrono::seconds(5));
        {
            shared_lock<shared_mutex> lock(dbMutex);
            saveDatabase();
        }
    }
}

/* ---------- INSERT ---------- */
void insertRecord(const string &key, const string &value) {
    unique_lock<shared_mutex> lock(dbMutex);
    database[key] = value;
    cout << "Inserted\n";
}

/* ---------- READ ---------- */
void readRecord(const string &key) {
    shared_lock<shared_mutex> lock(dbMutex);
    if (database.count(key)) {
        cout << "Value: " << database[key] << endl;
    } else {
        cout << "Key not found\n";
    }
}

/* ---------- UPDATE ---------- */
void updateRecord(const string &key, const string &value) {
    unique_lock<shared_mutex> lock(dbMutex);
    if (database.count(key)) {
        database[key] = value;
        cout << "Updated\n";
    } else {
        cout << "Key not found\n";
    }
}

/* ---------- DELETE ---------- */
void deleteRecord(const string &key) {
    unique_lock<shared_mutex> lock(dbMutex);
    database.erase(key);
    cout << "Deleted\n";
}

/* ---------- Command Handler ---------- */
void processCommand(const string &line) {
    string cmd, key, value;
    stringstream ss(line);
    ss >> cmd;

    if (cmd == "INSERT") {
        ss >> key >> value;
        thread(insertRecord, key, value).join();
    }
    else if (cmd == "READ") {
        ss >> key;
        thread(readRecord, key).join();
    }
    else if (cmd == "UPDATE") {
        ss >> key >> value;
        thread(updateRecord, key, value).join();
    }
    else if (cmd == "DELETE") {
        ss >> key;
        thread(deleteRecord, key).join();
    }
    else {
        cout << "Invalid command\n";
    }
}

/* ---------- Main ---------- */
int main() {
    loadDatabase();

    thread saver(autoSave);

    cout << "Thread-Safe In-Memory Database\n";
    cout << "Commands:\n";
    cout << "INSERT key value\nREAD key\nUPDATE key value\nDELETE key\nEXIT\n";

    string input;
    while (true) {
        cout << ">> ";
        getline(cin, input);

        if (input == "EXIT") {
            running = false;
            saver.join();
            saveDatabase();
            break;
        }
        processCommand(input);
    }

    return 0;
}
