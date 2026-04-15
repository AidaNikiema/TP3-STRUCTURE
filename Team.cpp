#include "Team.h"
#include <stdexcept>


// Constructeur
Team::Team(const string& name, const vector<string>& capabilities, int maxCapacity)
    : name(name), capabilities(capabilities), maxCapacity(maxCapacity) {
}


// Vérifie si l'équipe est qualifiée pour verrouiller un type de device donné.
bool Team::canHandle(const string& deviceType) const {
    for (const string& capability : capabilities) {
        if (capability == deviceType) {
            return true;
        }
    }
    return false;
}


// Ouvre le fichier JSON, lit les données, et construit tous les Team en mémoire.
vector<Team*> Team::BuildTeamsFromJsonFile(const string& filename)
{
    ifstream file(filename);
    if (!file.is_open()) {
        throw runtime_error("Impossible d'ouvrir le fichier teams: " + filename);
    }

    json root;
    file >> root;

	const json items = root.contains("teams") ? root["teams"] : root; // si teams est dans root alors items = root["teams"] sinon items = root

    vector<Team*> teams;

    for (const auto& item : items) {
        const string name = item.at("name").get<string>();
        const vector<string> capabilities = item.at("capabilities").get<vector<string>>();
		const int maxCapacity = item.value("max_capacity", -1);                            // -1 par défaut si "max_capacity" est absent

        teams.push_back(new Team(name, capabilities, maxCapacity));          
    }

    return teams;
}