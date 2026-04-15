#ifndef TEAM_H
#define TEAM_H

#include <fstream>
#include <string>
#include <vector>

#include "json.hpp"

using nlohmann::json;
using namespace std;

class Team {
private:
    string name;
    vector<string> capabilities;
    int maxCapacity;

public:
    Team(const string& name, const vector<string>& capabilities, int maxCapacity);

    string getName() const { return name; }
    vector<string> getCapabilities() const { return capabilities; }
    int getMaxCapacity() const { return maxCapacity; }

    bool canHandle(const string& deviceType) const;

    static vector<Team*> BuildTeamsFromJsonFile(const string& filename);
};

#endif // TEAM_H