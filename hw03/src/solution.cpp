#include "solve.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

enum class Verdict { OK, WA, VOID };

Verdict parseVerdict(const std::string& word) {
    if (word == "OK") return Verdict::OK;
    if (word == "WA") return Verdict::WA;
    return Verdict::VOID;
}

struct Record {
    int key = 0;
    bool isSubmission = false;
    int id = 0;
    int team = -1;
    int problem = 0;
    int minute = 0;
    Verdict verdict = Verdict::WA;
};

struct Attempt {
    int minute = 0;
    int id = 0;
    Verdict verdict = Verdict::WA;
};

struct Row {
    std::string team;
    int solved = 0;
    int penalty = 0;
    int place = 0;
};

// Одна и та же функция считает обе таблицы; меняется только граница ключа.
std::vector<Row> buildTable(const std::vector<std::string>& teams,
                            int problemCount,
                            const std::vector<Record>& records,
                            int lastKey) {
    struct Submission {
        int team = 0;
        int problem = 0;
        int minute = 0;
        int id = 0;
        Verdict verdict = Verdict::WA;
    };

    std::vector<Submission> submissions;
    std::unordered_map<int, int> byId;

    for (const Record& record : records) {
        if (record.key > lastKey) break;
        if (record.isSubmission) {
            int index = static_cast<int>(submissions.size());
            submissions.push_back(
                {record.team, record.problem, record.minute, record.id, record.verdict});
            byId[record.id] = index;
        } else {
            auto found = byId.find(record.id);
            if (found != byId.end()) {
                submissions[found->second].verdict = record.verdict;
            }
        }
    }

    const int teamCount = static_cast<int>(teams.size());
    std::vector<std::vector<std::vector<Attempt>>> attempts(
        teamCount, std::vector<std::vector<Attempt>>(problemCount));
    for (const Submission& submission : submissions) {
        attempts[submission.team][submission.problem - 1].push_back(
            {submission.minute, submission.id, submission.verdict});
    }

    std::vector<Row> rows;
    rows.reserve(teamCount);
    for (int team = 0; team < teamCount; ++team) {
        Row row;
        row.team = teams[team];
        for (int problem = 0; problem < problemCount; ++problem) {
            auto& list = attempts[team][problem];
            std::sort(list.begin(), list.end(),
                      [](const Attempt& left, const Attempt& right) {
                          if (left.minute != right.minute) {
                              return left.minute < right.minute;
                          }
                          return left.id < right.id;
                      });

            int wrongAttempts = 0;
            for (const Attempt& attempt : list) {
                if (attempt.verdict == Verdict::VOID) continue;
                if (attempt.verdict == Verdict::OK) {
                    ++row.solved;
                    row.penalty += attempt.minute + 20 * wrongAttempts;
                    break;
                }
                ++wrongAttempts;
            }
        }
        rows.push_back(row);
    }

    std::sort(rows.begin(), rows.end(), [](const Row& left, const Row& right) {
        if (left.solved != right.solved) return left.solved > right.solved;
        if (left.penalty != right.penalty) return left.penalty < right.penalty;
        return left.team < right.team;
    });

    for (Row& row : rows) {
        int better = 0;
        for (const Row& other : rows) {
            if (other.solved > row.solved ||
                (other.solved == row.solved && other.penalty < row.penalty)) {
                ++better;
            }
        }
        row.place = better + 1;
    }
    return rows;
}

void printTable(std::ostream& output, const std::vector<Row>& rows) {
    for (const Row& row : rows) {
        output << row.place << ' ' << row.team << ' ' << row.solved << ' '
               << row.penalty << '\n';
    }
}

} // namespace

void solve(std::istream& input, std::ostream& output) {
    int teamCount = 0;
    int problemCount = 0;
    int recordCount = 0;
    int freezeKey = 0;
    if (!(input >> teamCount >> problemCount >> recordCount >> freezeKey)) return;

    std::vector<std::string> teams(teamCount);
    std::unordered_map<std::string, int> teamIndex;
    for (int i = 0; i < teamCount; ++i) {
        input >> teams[i];
        teamIndex[teams[i]] = i;
    }

    std::vector<Record> records(recordCount);
    for (Record& record : records) {
        std::string type;
        input >> type;
        if (type == "SUB") {
            std::string team;
            std::string verdict;
            record.isSubmission = true;
            input >> record.key >> record.id >> team >> record.problem >>
                record.minute >> verdict;
            record.team = teamIndex.at(team);
            record.verdict = parseVerdict(verdict);
        } else {
            std::string verdict;
            input >> record.key >> record.id >> verdict;
            record.verdict = parseVerdict(verdict);
        }
    }

    std::sort(records.begin(), records.end(),
              [](const Record& left, const Record& right) {
                  return left.key < right.key;
              });

    std::vector<Row> frozen = buildTable(teams, problemCount, records, freezeKey);
    std::vector<Row> finalTable = buildTable(teams, problemCount, records,
                                              std::numeric_limits<int>::max());

    output << "FROZEN\n";
    printTable(output, frozen);
    output << "FINAL\n";
    printTable(output, finalTable);
}
