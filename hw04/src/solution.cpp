#include "solve.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <string>
#include <vector>

namespace {

struct Edit {
    int l = 0;
    int r = 0;
    std::vector<std::string> replacement;
    bool left = false;
    bool common = false;  // одинаковую правку дали оба редактора
    bool removed = false; // правая копия общей правки
    int group = -1;
};

struct Group {
    int l = 0;
    int r = 0;
    std::vector<int> members;
    std::vector<std::string> leftVersion;
    std::vector<std::string> rightVersion;
};

void readLine(std::istream& input, std::string& line) {
    std::getline(input, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
}

std::vector<Edit> readEdits(std::istream& input,
                            const std::vector<std::string>& base,
                            int count) {
    std::vector<Edit> edits;
    edits.reserve(count);
    for (int number = 0; number < count; ++number) {
        std::string command;
        input >> command;
        Edit edit;
        if (command == "SET") {
            int p = 0;
            input >> edit.l >> edit.r >> p;
            std::string rest;
            std::getline(input, rest);
            edit.replacement.resize(p);
            for (int i = 0; i < p; ++i) readLine(input, edit.replacement[i]);
        } else if (command == "COPY") {
            int a = 0;
            int b = 0;
            input >> edit.l >> edit.r >> a >> b;
            edit.replacement.assign(base.begin() + a, base.begin() + b);
        } else { // EDIT
            int line = 0;
            int l = 0;
            int r = 0;
            int a = 0;
            int b = 0;
            input >> line >> l >> r >> a >> b;
            const std::string& source = base.at(line);
            std::string changed;
            changed.reserve(source.size() - static_cast<std::size_t>(r - l) +
                            static_cast<std::size_t>(b - a));
            changed.append(source, 0, static_cast<std::size_t>(l));
            changed.append(source, static_cast<std::size_t>(a),
                           static_cast<std::size_t>(b - a));
            changed.append(source, static_cast<std::size_t>(r), std::string::npos);
            edit.l = line;
            edit.r = line + 1;
            edit.replacement.push_back(std::move(changed));
        }
        edits.push_back(std::move(edit));
    }
    return edits;
}

bool incompatible(const Edit& first, const Edit& second) {
    const bool firstInsertion = first.l == first.r;
    const bool secondInsertion = second.l == second.r;
    if (firstInsertion && secondInsertion) return false;
    if (firstInsertion) return second.l < first.l && first.l < second.r;
    if (secondInsertion) return first.l < second.l && second.l < first.r;
    return std::max(first.l, second.l) < std::min(first.r, second.r);
}

int rootOf(std::vector<int>& parent, int vertex) {
    if (parent[vertex] != vertex) parent[vertex] = rootOf(parent, parent[vertex]);
    return parent[vertex];
}

void unite(std::vector<int>& parent, int first, int second) {
    first = rootOf(parent, first);
    second = rootOf(parent, second);
    if (first != second) parent[second] = first;
}

// Применяет к исходному фрагменту [l, r) только правки одной стороны.
std::vector<std::string> buildVersion(const std::vector<std::string>& base,
                                      const std::vector<Edit>& edits,
                                      const std::vector<int>& members,
                                      int l, int r, bool leftSide) {
    std::vector<std::string> version;
    int position = l;
    while (position <= r) {
        // Вставка в границе стоит после закончившейся здесь замены и перед начинающейся.
        for (int index : members) {
            const Edit& edit = edits[index];
            if (edit.left == leftSide && edit.l == position && edit.r == position) {
                version.insert(version.end(), edit.replacement.begin(),
                               edit.replacement.end());
            }
        }
        if (position == r) break;

        int replacement = -1;
        for (int index : members) {
            const Edit& edit = edits[index];
            if (edit.left == leftSide && edit.l == position && edit.r > position) {
                replacement = index;
                break;
            }
        }
        if (replacement != -1) {
            const Edit& edit = edits[replacement];
            version.insert(version.end(), edit.replacement.begin(),
                           edit.replacement.end());
            position = edit.r;
        } else {
            version.push_back(base[position]);
            ++position;
        }
    }
    return version;
}

} // namespace

void solve(std::istream& input, std::ostream& output) {
    int n = 0;
    if (!(input >> n)) return;
    std::string rest;
    std::getline(input, rest);

    std::vector<std::string> base(n);
    for (int i = 0; i < n; ++i) readLine(input, base[i]);

    std::string side;
    int count = 0;
    input >> side >> count; // LEFT k
    std::vector<Edit> all = readEdits(input, base, count);
    const int leftCount = static_cast<int>(all.size());
    for (Edit& edit : all) edit.left = true;

    input >> side >> count; // RIGHT m
    std::vector<Edit> right = readEdits(input, base, count);
    for (Edit& edit : right) {
        edit.left = false;
        all.push_back(std::move(edit));
    }
    const int total = static_cast<int>(all.size());

    // Одинаковые правки обоих редакторов оставляем в одном экземпляре.
    for (int i = 0; i < leftCount; ++i) {
        if (all[i].common || all[i].removed) continue;
        for (int j = leftCount; j < total; ++j) {
            if (all[j].common || all[j].removed) continue;
            if (all[i].l == all[j].l && all[i].r == all[j].r &&
                all[i].replacement == all[j].replacement) {
                all[i].common = true;
                all[j].removed = true;
                break;
            }
        }
    }

    std::vector<int> parent(total);
    std::iota(parent.begin(), parent.end(), 0);
    for (int i = 0; i < leftCount; ++i) {
        if (all[i].common || all[i].removed) continue;
        for (int j = leftCount; j < total; ++j) {
            if (all[j].common || all[j].removed) continue;
            if (incompatible(all[i], all[j])) unite(parent, i, j);
        }
    }

    std::map<int, std::vector<int>> components;
    for (int i = 0; i < total; ++i) {
        if (all[i].common || all[i].removed) continue;
        components[rootOf(parent, i)].push_back(i);
    }

    std::vector<Group> groups;
    for (const auto& entry : components) {
        const std::vector<int>& members = entry.second;
        if (members.size() < 2) continue;

        Group group;
        group.members = members;
        group.l = std::numeric_limits<int>::max();
        group.r = std::numeric_limits<int>::min();
        for (int index : members) {
            group.l = std::min(group.l, all[index].l);
            group.r = std::max(group.r, all[index].r);
        }
        int groupId = static_cast<int>(groups.size());
        for (int index : members) all[index].group = groupId;
        group.leftVersion = buildVersion(base, all, members, group.l, group.r, true);
        group.rightVersion = buildVersion(base, all, members, group.l, group.r, false);
        groups.push_back(std::move(group));
    }

    std::map<int, int> groupAt;
    for (int i = 0; i < static_cast<int>(groups.size()); ++i) {
        groupAt[groups[i].l] = i;
    }

    std::map<int, std::vector<int>> insertionsAt;
    std::map<int, int> replacementAt;
    for (int i = 0; i < total; ++i) {
        const Edit& edit = all[i];
        if (edit.removed || edit.group != -1) continue;
        if (edit.l == edit.r) {
            insertionsAt[edit.l].push_back(i);
        } else {
            replacementAt[edit.l] = i;
        }
    }
    for (auto& entry : insertionsAt) {
        auto& indices = entry.second;
        std::sort(indices.begin(), indices.end(), [&](int first, int second) {
            if (all[first].left != all[second].left) {
                return all[first].left; // LEFT раньше RIGHT
            }
            return first < second;
        });
    }

    auto printLines = [&](const std::vector<std::string>& lines) {
        for (const std::string& line : lines) output << line << '\n';
    };

    int position = 0;
    while (true) {
        auto insertions = insertionsAt.find(position);
        if (insertions != insertionsAt.end()) {
            for (int index : insertions->second) printLines(all[index].replacement);
        }

        auto conflict = groupAt.find(position);
        if (conflict != groupAt.end()) {
            const Group& group = groups[conflict->second];
            output << "<<<<<<< LEFT\n";
            printLines(group.leftVersion);
            output << "=======\n";
            printLines(group.rightVersion);
            output << ">>>>>>> RIGHT\n";
            position = group.r;
            continue;
        }

        auto replacement = replacementAt.find(position);
        if (replacement != replacementAt.end()) {
            const Edit& edit = all[replacement->second];
            printLines(edit.replacement);
            position = edit.r;
            continue;
        }

        if (position == n) break;
        output << base[position] << '\n';
        ++position;
    }
}
