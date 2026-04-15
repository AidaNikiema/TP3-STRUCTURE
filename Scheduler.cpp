#include "Scheduler.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <queue>


//Constructeur + préparation des stats des équipes 
Scheduler::Scheduler(const unordered_map<int, Device*>& devices, const unordered_map<int, Machine*>& machines, const vector<Team*>& teams)
         : devices(devices), machines(machines), teams(teams) 
{

    for (Team* team : this->teams) 
    {
        teamStats[team->getName()] = TeamStats{};
    }
}


// Affiche les devices qui ne sont connectés à aucune machine
void Scheduler::displayNotConnectedDevices() 
{
    cout << "=== DEVICES NOT CONNECTED TO ANY MACHINE ===" << endl;

    unordered_set<int> connected;

    for (const auto& pair : machines) 
    {
        Machine* machine = pair.second;
        for (Device* device : machine->getRelatedDevices())
        {
            connected.insert(device->getId());
        }
    }

    bool found = false;
    vector<Device*> orphanDevices;

    for (const auto& pair : devices) 
    {
        Device* device = pair.second;
        if (connected.find(device->getId()) == connected.end())
        {
            orphanDevices.push_back(device);
            found = true;
        }
    }

    sort(orphanDevices.begin(), orphanDevices.end(),
        [](Device* a, Device* b) { return a->getId() < b->getId(); });

    for (Device* device : orphanDevices) 
    {
        cout << "- Device " << device->getId()
            << " ( " << device->getName() << " ) is not connected." << endl;
    }

    if (!found) 
    {
        cout << "None" << endl;
    }
}


// Affiche les équipes avec leurs capabilities et leur capacité
void Scheduler::displayTeams() 
{
    cout << "=== TEAMS ===" << endl;

    for (Team* team : teams)
    {
        cout << "- " << team->getName() << " (capacity=";

        if (team->getMaxCapacity() == -1) 
        {
            cout << "unlimited";
        }
        else
        {
            cout << team->getMaxCapacity();
        }

        cout << ") : ";

        const vector<string> capabilities = team->getCapabilities();
        for (size_t i = 0; i < capabilities.size(); ++i) 
        {
            cout << capabilities[i];
            if (i + 1 < capabilities.size()) 
            {
                cout << ", ";
            }
        }
        cout << endl;
    }
}


// Construit le graphe de dépendances à partir des champs "depends_on" des machines
void Scheduler::buildDependencyGraph() 
{
    adjacencyList.clear();
    indegree.clear();

    // Initialisation
    for (const auto& pair : machines)
    {
        const int machineId = pair.first;
        adjacencyList[machineId] = {};
        indegree[machineId] = 0;
    }

    // Si B depends_on A => A -> B
    for (const auto& pair : machines) 
    {
        Machine* machine = pair.second;
        const int machineId = machine->getId();

        for (int prereqId : machine->getDependsOn()) 
        {
            if (machines.find(prereqId) == machines.end())
            {
                continue; 
            }

            adjacencyList[prereqId].push_back(machineId);
            indegree[machineId]++;
        }
    }
}


// Détecte s'il y a un cycle dans le graphe de dépendances
bool Scheduler::hasCycle() const 
{
    unordered_map<int, int> indegreeCopy = indegree;
    queue<int> q;

    for (const auto& pair : indegreeCopy) 
    {
        if (pair.second == 0)
        {
            q.push(pair.first);
        }
    }

    int visitedCount = 0;

    while (!q.empty())
    {
        const int current = q.front();
        q.pop();
        visitedCount++;

        auto it = adjacencyList.find(current);
        if (it != adjacencyList.end())
        {
            for (int neighbor : it->second)
            {
                indegreeCopy[neighbor]--;
                if (indegreeCopy[neighbor] == 0) 
                {
                    q.push(neighbor);
                }
            }
        }
    }

    return visitedCount != static_cast<int>(machines.size());
}


// Effectue un tri topologique avec tie-breaking
vector<int> Scheduler::topologicalSort(const function<bool(const Machine*, const Machine*)>& tieBreaker)
{
    unordered_map<int, int> indegreeCopy = indegree;

    auto comparator = [&](int lhs, int rhs) 
    {
        return tieBreaker(machines.at(rhs), machines.at(lhs));
    };

    priority_queue<int, vector<int>, decltype(comparator)> ready(comparator);

    for (const auto& pair : indegreeCopy) 
    {
        if (pair.second == 0)
        {
            ready.push(pair.first);
        }
    }

    topoOrder.clear();

    while (!ready.empty()) 
    {
        int current = ready.top();
        ready.pop();

        topoOrder.push_back(current);

        for (int neighbor : adjacencyList[current])
        {
            indegreeCopy[neighbor]--;
            if (indegreeCopy[neighbor] == 0)
            {
                ready.push(neighbor);
            }
        }
    }

    return topoOrder;
}


// Retourne la charge actuelle d'une équipe (temps total de verrouillage des devices qui lui sont assignés)
int Scheduler::getTeamCurrentLoad(const Team* team) const
{
    auto it = teamStats.find(team->getName());
    if (it == teamStats.end()) 
    {
        return 0;
    }
    return it->second.totalTime;
}


// Choisit la meilleure équipe pour verrouiller un device donné, en respectant ses capacitées 
Team* Scheduler::chooseBestTeam(Device* device, unordered_map<string, int>& perMachineCount) const 
{
    Team* bestTeam = nullptr;
    int bestLoad = 0;

    for (Team* team : teams) 
    {
        if (!team->canHandle(device->getType()))
        {
            continue;
        }

        const int maxCap = team->getMaxCapacity();
        const int alreadyAssigned = perMachineCount[team->getName()];

        if (maxCap != -1 && alreadyAssigned >= maxCap)
        {
            continue;
        }

        const int currentLoad = getTeamCurrentLoad(team);

        if (bestTeam == nullptr || currentLoad < bestLoad) 
        {
            bestTeam = team;
            bestLoad = currentLoad;
        }
    }

    return bestTeam;
}

void Scheduler::schedule()
{
    lockedDevices.clear();
    machineSummaries.clear();
    totalLockedDevices = 0;
    totalSkippedDevices = 0;

    for (int machineId : topoOrder) {
        Machine* machine = machines.at(machineId);
        MachineSummary summary;

        unordered_map<string, int> perMachineCount;

        for (Device* device : machine->getRelatedDevices()) 
        {
            if (lockedDevices.find(device->getId()) != lockedDevices.end()) 
            {
                summary.skippedCount++;
                summary.skippedDevices.push_back(device);
                totalSkippedDevices++;
                continue;
            }

            Team* chosenTeam = chooseBestTeam(device, perMachineCount);

            if (chosenTeam == nullptr)
            {
                // Aucun team valide : on laisse non planifié.
                // Ici on le traite comme ignoré 
                summary.skippedCount++;
                summary.skippedDevices.push_back(device);
                totalSkippedDevices++;
                continue;
            }

            TeamStats& stats = teamStats[chosenTeam->getName()];
            const int startTime = stats.totalTime;
            const int endTime = startTime + device->getLockTime();

            stats.tasks.push_back({ device, startTime, endTime });
            stats.totalTime = endTime;
            stats.devicesHandled++;

            perMachineCount[chosenTeam->getName()]++;
            lockedDevices.insert(device->getId());

            summary.lockedCount++;
            totalLockedDevices++;
        }

        machineSummaries[machineId] = summary;
    }
}


// Calcule le makespan : le temps total nécessaire pour verrouiller toutes les machines selon le planning actuel
int Scheduler::getMakespan() const
{
    int makespan = 0;

    for (const Team* team : teams) 
    {
        auto it = teamStats.find(team->getName());
        if (it != teamStats.end()) 
        {
            makespan = max(makespan, it->second.totalTime);
        }
    }

    return makespan;
}



void Scheduler::displaySummary()
{
    cout << "=== TOPOLOGICAL ORDER ===" << endl;

    for (size_t i = 0; i < topoOrder.size(); ++i)
    {
        Machine* machine = machines.at(topoOrder[i]);

        cout << setw(2) << (i + 1) << " : " << machine->getName();

        const vector<int> deps = machine->getDependsOn();
        if (!deps.empty()) 
        {
            cout << " [after: ";
            for (size_t j = 0; j < deps.size(); ++j) 
            {
                cout << deps[j];
                if (j + 1 < deps.size()) 
                {
                    cout << ", ";
                }
            }
            cout << "]";
        }

        cout << endl;
    }

    cout << "=== LOCKOUT SUMMARY (by Machine) ===" << endl;

    for (int machineId : topoOrder) 
    {
        Machine* machine = machines.at(machineId);
        const MachineSummary& summary = machineSummaries[machineId];

        cout << "Machine " << machine->getId()
            << " : " << machine->getName()
            << " -- " << summary.lockedCount << " locked, "
            << summary.skippedCount << " skipped" << endl;

        if (!summary.skippedDevices.empty()) 
        {
            cout << " Skipped: ";
            for (size_t i = 0; i < summary.skippedDevices.size(); ++i) 
            {
                Device* d = summary.skippedDevices[i];
                cout << d->getId() << "(" << d->getName() << ")";
                if (i + 1 < summary.skippedDevices.size())
                {
                    cout << ", ";
                }
            }
            cout << endl;
        }
    }
}


// 
string Scheduler::ganttCellContent(const Team* team, int timeUnit) const 
{
    auto it = teamStats.find(team->getName());
    if (it == teamStats.end()) 
    {
        return "";
    }

    const vector<ScheduledTask>& tasks = it->second.tasks;

    for (const ScheduledTask& task : tasks) 
    {
        if (timeUnit >= task.startTime && timeUnit < task.endTime)
        {
            if (timeUnit == task.startTime)
            {
                return task.device->getName() + "(" + to_string(task.device->getId()) + ")";
            }
            return "\"";
        }
    }

    return "";
}

void Scheduler::displayGantt()
{
    cout << "=== GANTT ===" << endl;

    const int makespan = getMakespan();
    const int colWidth = 30;

    cout << setw(3) << "T" << " |";
    for (Team* team : teams)
    {
        cout << " " << left << setw(colWidth) << team->getName() << "|";
    }
    cout << endl;

    cout << "----+";
    for (size_t i = 0; i < teams.size(); ++i)
    {
        cout << string(colWidth + 1, '-') << "+";
    }
    cout << endl;

    for (int t = 0; t < makespan; ++t)
    {
        cout << right << setw(2) << t << " |";

        for (Team* team : teams)
        {
            string content = ganttCellContent(team, t);
            cout << " " << left << setw(colWidth) << content << "|";
        }

        cout << endl;
    }
}

void Scheduler::displayStats()
{
    cout << "=== STATISTICS ===" << endl;

    const int makespan = getMakespan();
    cout << "MAKESPAN : " << makespan << " time units" << endl;

    string bottleneckName;
    int bottleneckTime = -1;

    for (Team* team : teams)
    {
        const TeamStats& stats = teamStats[team->getName()];
        if (stats.totalTime > bottleneckTime) {
            bottleneckTime = stats.totalTime;
            bottleneckName = team->getName();
        }
    }

    for (Team* team : teams)
    {
        const TeamStats& stats = teamStats[team->getName()];

        cout << " Team " << team->getName()
            << " : " << stats.devicesHandled
            << " devices, total_time=" << stats.totalTime
            << ", max_capacity=";

        if (team->getMaxCapacity() == -1) 
        {
            cout << "unlimited";
        }
        else
        {
            cout << team->getMaxCapacity();
        }

        if (team->getName() == bottleneckName) 
        {
            cout << " *** BOTTLENECK ***";
        }

        cout << endl;
    }

    cout << " Devices locked : " << totalLockedDevices
        << " / " << devices.size() << endl;

    cout << " Already-locked skips : " << totalSkippedDevices << endl;

    double usefulTime = 0.0;
    for (Team* team : teams) 
    {
        usefulTime += teamStats[team->getName()].totalTime;
    }

    double efficiency = 0.0;
    if (makespan > 0 && !teams.empty()) {
        efficiency = (usefulTime / (makespan * teams.size())) * 100.0;
    }

    cout << fixed << setprecision(1);
    cout << " Efficiency : " << efficiency
        << "% (useful_time / total_available_time)" << endl;
}