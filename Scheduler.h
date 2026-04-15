#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Device.h"
#include "Machine.h"
#include "Team.h"

using namespace std;

class Scheduler 
{
    private:
   
        struct ScheduledTask 
        {
            Device* device;
            int startTime;
            int endTime;
        };

        struct TeamStats 
        {
            int totalTime = 0;
            int devicesHandled = 0;
            vector<ScheduledTask> tasks;
        };

        struct MachineSummary
        {
            int lockedCount = 0;
            int skippedCount = 0;
            vector<Device*> skippedDevices;
        };

        unordered_map<int, Device*> devices;
        unordered_map<int, Machine*> machines;
        vector<Team*> teams;

        // Graphe: prereq -> dependants
        unordered_map<int, vector<int>> adjacencyList;
        unordered_map<int, int> indegree;

        // Résultats du tri topologique
        vector<int> topoOrder;

        // Scheduling
        unordered_set<int> lockedDevices;
        unordered_map<string, TeamStats> teamStats;
        unordered_map<int, MachineSummary> machineSummaries;

        int totalLockedDevices = 0;
        int totalSkippedDevices = 0;

        Team* chooseBestTeam(Device* device, unordered_map<string, int>& perMachineCount) const;

        int getTeamCurrentLoad(const Team* team) const;
        string ganttCellContent(const Team* team, int timeUnit) const;


  public:
    Scheduler(const unordered_map<int, Device*>& devices,
        const unordered_map<int, Machine*>& machines,
        const vector<Team*>& teams);

    // Analyse des données
    void displayNotConnectedDevices();
    void displayTeams();

    // Graphe + tri topologique
    void buildDependencyGraph();
    bool hasCycle() const;
    vector<int> topologicalSort(const function<bool(const Machine*, const Machine*)>& tieBreaker);

    // Scheduling
    void schedule();
    int getMakespan() const;

    // Affichage
    void displaySummary();
    void displayGantt();
    void displayStats();
};

#endif // SCHEDULER_H



