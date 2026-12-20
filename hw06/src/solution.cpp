#include "solve.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

struct Node {
    std::string name;
    int duration = 0;
    std::vector<std::string> dependencyNames;
    std::vector<int> dependencies;
};

// Небольшой шаблон: отбирает вершины по переданному условию-предикату.
template <class Predicate>
std::vector<int> selectIndices(const std::vector<Node>& nodes, Predicate predicate) {
    std::vector<int> selected;
    for (int i = 0; i < static_cast<int>(nodes.size()); ++i) {
        if (predicate(i, nodes[i])) selected.push_back(i);
    }
    return selected;
}

struct Activity {
    int start = 0;
    int end = 0;
    int worker = 0;
    std::string name;
};

struct Running {
    int end = 0;
    int worker = 0;
    int node = 0;
};

} // namespace

void solve(std::istream& input, std::ostream& output) {
    int nodeCount = 0;
    int workerCount = 0;
    int changedCount = 0;
    int requestedCount = 0;
    if (!(input >> nodeCount >> workerCount >> changedCount >> requestedCount)) return;

    std::vector<Node> nodes(nodeCount);
    std::map<std::string, int> index; // поиск вершины по имени
    for (int i = 0; i < nodeCount; ++i) {
        int dependencyCount = 0;
        input >> nodes[i].name >> nodes[i].duration >> dependencyCount;
        nodes[i].dependencyNames.resize(dependencyCount);
        for (std::string& dependency : nodes[i].dependencyNames) input >> dependency;
        index[nodes[i].name] = i;
    }
    for (Node& node : nodes) {
        node.dependencies.reserve(node.dependencyNames.size());
        for (const std::string& dependency : node.dependencyNames) {
            node.dependencies.push_back(index.at(dependency));
        }
    }

    std::vector<int> changed(changedCount);
    for (int& vertex : changed) {
        std::string name;
        input >> name;
        vertex = index.at(name);
    }
    std::vector<int> requested(requestedCount);
    for (int& vertex : requested) {
        std::string name;
        input >> name;
        vertex = index.at(name);
    }

    std::vector<std::vector<int>> dependents(nodeCount);
    for (int i = 0; i < nodeCount; ++i) {
        for (int dependency : nodes[i].dependencies) {
            dependents[dependency].push_back(i);
        }
    }

    // От изменённых вершин поднимаемся к тем, кто от них зависит: это устаревшие цели.
    std::vector<char> affected(nodeCount, false);
    std::vector<int> stack;
    for (int vertex : changed) {
        if (!affected[vertex]) {
            affected[vertex] = true;
            stack.push_back(vertex);
        }
    }
    while (!stack.empty()) {
        int vertex = stack.back();
        stack.pop_back();
        for (int dependent : dependents[vertex]) {
            if (!affected[dependent]) {
                affected[dependent] = true;
                stack.push_back(dependent);
            }
        }
    }

    // Прямые и косвенные зависимости всех запрошенных целей.
    std::vector<char> reachable(nodeCount, false);
    for (int vertex : requested) {
        if (!reachable[vertex]) {
            reachable[vertex] = true;
            stack.push_back(vertex);
        }
    }
    while (!stack.empty()) {
        int vertex = stack.back();
        stack.pop_back();
        for (int dependency : nodes[vertex].dependencies) {
            if (!reachable[dependency]) {
                reachable[dependency] = true;
                stack.push_back(dependency);
            }
        }
    }

    std::vector<int> plan = selectIndices(nodes, [&](int i, const Node&) {
        return reachable[i] && affected[i] && nodes[i].duration > 0;
    });
    if (plan.empty()) {
        output << "PLAN 0 0\n";
        return;
    }

    std::vector<char> inPlan(nodeCount, false);
    for (int vertex : plan) inPlan[vertex] = true;

    std::vector<int> remaining(nodeCount, 0);
    for (int vertex : plan) {
        for (int dependency : nodes[vertex].dependencies) {
            if (inPlan[dependency]) ++remaining[vertex];
        }
    }

    std::set<std::string> ready;
    std::vector<int> initiallyReady = selectIndices(nodes, [&](int i, const Node&) {
        return inPlan[i] && remaining[i] == 0;
    });
    for (int vertex : initiallyReady) ready.insert(nodes[vertex].name);

    std::set<int> freeWorkers;
    for (int worker = 1; worker <= workerCount; ++worker) {
        freeWorkers.insert(worker);
    }

    std::vector<Activity> activities;
    std::vector<Running> running;
    int completed = 0;
    int time = 0;

    while (completed < static_cast<int>(plan.size())) {
        // Все освободившиеся исполнители уже добавлены в множество до этого цикла.
        while (!freeWorkers.empty() && !ready.empty()) {
            std::string name = *ready.begin();
            ready.erase(ready.begin());
            int worker = *freeWorkers.begin();
            freeWorkers.erase(freeWorkers.begin());
            int vertex = index.at(name);
            int end = time + nodes[vertex].duration;
            running.push_back({end, worker, vertex});
            activities.push_back({time, end, worker, name});
        }

        if (running.empty()) break;

        int nextTime = std::numeric_limits<int>::max();
        for (const Running& job : running) nextTime = std::min(nextTime, job.end);
        time = nextTime;

        std::vector<Running> stillRunning;
        for (const Running& job : running) {
            if (job.end != time) {
                stillRunning.push_back(job);
                continue;
            }
            freeWorkers.insert(job.worker);
            ++completed;
            for (int dependent : dependents[job.node]) {
                if (!inPlan[dependent]) continue;
                --remaining[dependent];
                if (remaining[dependent] == 0) ready.insert(nodes[dependent].name);
            }
        }
        running.swap(stillRunning);
    }

    std::sort(activities.begin(), activities.end(),
              [](const Activity& first, const Activity& second) {
                  if (first.start != second.start) return first.start < second.start;
                  if (first.worker != second.worker) return first.worker < second.worker;
                  return first.name < second.name;
              });

    int finish = 0;
    for (const Activity& activity : activities) finish = std::max(finish, activity.end);
    output << "PLAN " << activities.size() << ' ' << finish << '\n';
    for (const Activity& activity : activities) {
        output << activity.start << ' ' << activity.end << ' ' << activity.worker
               << ' ' << activity.name << '\n';
    }
}
