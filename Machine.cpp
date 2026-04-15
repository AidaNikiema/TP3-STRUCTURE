#include "Machine.h"
#include "json.hpp"

#include <fstream>
#include <stdexcept>

using nlohmann::json;


//Constructeur
Machine::Machine(int id, const string& name)
    : id(id), name(name) {
}


// Ouvre le fichier JSON, lit les données, et construit toutes les Machines en mémoire.
unordered_map<int, Machine*> Machine::BuildMachinesFromJsonFile( const string& path, const unordered_map<int, Device*>& devices)
{
    ifstream file(path);
    if (!file.is_open()) {
        throw runtime_error("Impossible d'ouvrir le fichier machines: " + path);
    }

    json root;
    file >> root;   // met les données de file dans root 

	const json items = root.contains("machines") ? root["machines"] : root;  // si devices dans root alors items = root["machines"] sinon items = root

    unordered_map<int, Machine*> machines;

    for (const auto& item : items) 
    {
        const int id = item.at("id").get<int>();
        const string name = item.at("name").get<string>();

        Machine* machine = new Machine(id, name);

        // related_devices -> Device*
        if (item.contains("related_devices")) 
        {
            for (const auto& devIdJson : item["related_devices"]) 
            {
                const int devId = devIdJson.get<int>();

                auto it = devices.find(devId);
                if (it == devices.end())
                {
                    throw runtime_error
                    (
                        "Machine " + to_string(id) +
                        " reference un device inexistant: " + to_string(devId)
                    );
                }

                machine->relatedDevices.push_back(it->second);
            }
        }

        // depends_on 
        if (item.contains("depends_on")) 
        {
            for (const auto& depJson : item["depends_on"]) 
            {
                machine->dependsOn.push_back(depJson.get<int>());
            }
        }

        machines[id] = machine;
    }

    return machines;
}