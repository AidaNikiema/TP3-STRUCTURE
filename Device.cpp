#include "Device.h"
#include "json.hpp"

#include <fstream>
#include <stdexcept>

using nlohmann::json;

Device::Device(int id, const string& type, const string& name, int lockTime)
    : id(id), type(type), name(name), lockTime(lockTime) {
}


// Ouvre le fichier JSON, lit les données, et construit tous les Device en mémoire.
unordered_map<int, Device*> Device::BuildDevicesFromJsonFile(const string& path)
{
    ifstream file(path);
    if (!file.is_open()) 
    {
        throw runtime_error("Impossible d'ouvrir le fichier devices: " + path);
    }

    json root;
    file >> root;

    const json items = root.contains("devices") ? root["devices"] : root;

    unordered_map<int, Device*> devices;

    for (const auto& item : items)
    {
        const int id = item.at("id").get<int>();
        const string type = item.at("type").get<string>();
        const string name = item.at("name").get<string>();
		const int lockTime = item.value("lock_time", 1);     // 1 par défaut si "lock_time" est absent

        devices[id] = new Device(id, type, name, lockTime);
    }

    return devices;
}