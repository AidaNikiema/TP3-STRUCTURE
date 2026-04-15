#ifndef MACHINE_H
#define MACHINE_H

#include <string>
#include <vector>
#include <unordered_map>

#include "Device.h"

using namespace std;

class Machine {
private:
    int id;
    string name;
    vector<Device*> relatedDevices;
    vector<int> dependsOn;

public:
    Machine(int id, const string& name);

    int getId() const { return id; }
    string getName() const { return name; }
    vector<Device*> getRelatedDevices() const { return relatedDevices; }
    vector<int> getDependsOn() const { return dependsOn; }

    static unordered_map<int, Machine*> BuildMachinesFromJsonFile(
        const string& path,
        const unordered_map<int, Device*>& devices);
};

#endif // MACHINE_H