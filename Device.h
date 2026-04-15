#ifndef DEVICE_H
#define DEVICE_H

#include <string>
#include <unordered_map>

using namespace std;

class Device {
private:
    int id;
    string type;
    string name;
    int lockTime;

public:
    Device(int id, const string& type, const string& name, int lockTime);

    int getId() const { return id; }
    string getType() const { return type; }
    string getName() const { return name; }
    int getLockTime() const { return lockTime; }

    static unordered_map<int, Device*> BuildDevicesFromJsonFile(const string& path);
};

#endif // DEVICE_H