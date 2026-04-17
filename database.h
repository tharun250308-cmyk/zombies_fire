#ifndef DATABASE_H
#define DATABASE_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <algorithm>

using namespace std;

struct PlayerData {
    string username;
    int coins = 0;
    int unlockedLevels = 3;
    int eqChar = 1;
    int eqGun = 1;
    string unlockedChars = "1"; // Comma separated IDs
    string unlockedGuns = "1";  // Comma separated IDs
};

class GameDatabase {
private:
    string filename;
    map<string, PlayerData> users;
    mutex db_mutex;

    void load() {
        ifstream file(filename);
        if (!file.is_open()) return;

        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string user, coins, levels, eqC, eqG, uC, uG;
            
            if (getline(ss, user, '|') &&
                getline(ss, coins, '|') &&
                getline(ss, levels, '|') &&
                getline(ss, eqC, '|') &&
                getline(ss, eqG, '|') &&
                getline(ss, uC, '|') &&
                getline(ss, uG, '|')) {
                
                PlayerData pd;
                pd.username = user;
                pd.coins = stoi(coins);
                pd.unlockedLevels = stoi(levels);
                pd.eqChar = stoi(eqC);
                pd.eqGun = stoi(eqG);
                pd.unlockedChars = uC;
                pd.unlockedGuns = uG;
                users[user] = pd;
            }
        }
        file.close();
    }

    void save() {
        ofstream file(filename, ios::trunc);
        if (!file.is_open()) return;

        for (auto const& [name, pd] : users) {
            file << pd.username << "|"
                 << pd.coins << "|"
                 << pd.unlockedLevels << "|"
                 << pd.eqChar << "|"
                 << pd.eqGun << "|"
                 << pd.unlockedChars << "|"
                 << pd.unlockedGuns << "|" << endl;
        }
        file.close();
    }

public:
    GameDatabase(string db_file = "game_data.db") : filename(db_file) {
        load();
    }

    PlayerData get_or_create_user(string username) {
        lock_guard<mutex> lock(db_mutex);
        if (users.find(username) == users.end()) {
            PlayerData pd;
            pd.username = username;
            users[username] = pd;
            save();
            return pd;
        }
        return users[username];
    }

    void update_progress(string username, int coins, int levels) {
        lock_guard<mutex> lock(db_mutex);
        if (users.find(username) != users.end()) {
            users[username].coins = coins;
            if (levels > users[username].unlockedLevels) {
                users[username].unlockedLevels = levels;
            }
            save();
        }
    }

    void update_equipment(string username, int eqChar, int eqGun, string uChars, string uGuns) {
        lock_guard<mutex> lock(db_mutex);
        if (users.find(username) != users.end()) {
            users[username].eqChar = eqChar;
            users[username].eqGun = eqGun;
            users[username].unlockedChars = uChars;
            users[username].unlockedGuns = uGuns;
            save();
        }
    }
    
    string get_json_stats(string username) {
        lock_guard<mutex> lock(db_mutex);
        if (users.find(username) == users.end()) return "{}";
        
        PlayerData pd = users[username];
        stringstream ss;
        ss << "{"
           << "\"username\":\"" << pd.username << "\","
           << "\"coins\":" << pd.coins << ","
           << "\"unlockedLevels\":" << pd.unlockedLevels << ","
           << "\"eqChar\":" << pd.eqChar << ","
           << "\"eqGun\":" << pd.eqGun << ","
           << "\"unlockedChars\":[" << pd.unlockedChars << "],"
           << "\"unlockedGuns\":[" << pd.unlockedGuns << "]"
           << "}";
        return ss.str();
    }
};

#endif
