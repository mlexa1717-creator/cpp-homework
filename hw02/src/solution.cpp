#include "solve.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

using Seats = std::vector<std::vector<int>>; // [segment][seat], 1 means occupied

struct Ticket {
    enum Kind { NONE, SEATED, MOVED };

    Kind kind = NONE;
    int first = 0;
    int station = 0;
    int second = 0;
};

bool freeBlock(const Seats& occupied, int from, int to, int first, int size) {
    for (int segment = from; segment < to; ++segment) {
        for (int seat = first; seat < first + size; ++seat) {
            if (occupied[segment][seat] != 0) return false;
        }
    }
    return true;
}

// Схема занятых мест только читается: поиск возвращает описание билета по значению.
Ticket findTicket(const Seats& occupied, int a, int b, int groupSize) {
    const int seatCount = static_cast<int>(occupied[0].size()) - 1;

    // Сначала ищем единый блок, начиная с места с наименьшим номером.
    for (int first = 1; first + groupSize - 1 <= seatCount; ++first) {
        if (freeBlock(occupied, a, b, first, groupSize)) {
            Ticket result;
            result.kind = Ticket::SEATED;
            result.first = first;
            return result;
        }
    }

    // Единого блока нет. Берём самую позднюю подходящую станцию смены.
    for (int station = b - 1; station >= a + 1; --station) {
        int firstStart = 0;
        for (int first = 1; first + groupSize - 1 <= seatCount; ++first) {
            if (freeBlock(occupied, a, station, first, groupSize)) {
                firstStart = first;
                break;
            }
        }
        if (firstStart == 0) continue;

        int secondStart = 0;
        for (int first = 1; first + groupSize - 1 <= seatCount; ++first) {
            if (freeBlock(occupied, station, b, first, groupSize)) {
                secondStart = first;
                break;
            }
        }
        if (secondStart == 0) continue;

        Ticket result;
        result.kind = Ticket::MOVED;
        result.first = firstStart;
        result.station = station;
        result.second = secondStart;
        return result;
    }

    return Ticket{};
}

// Изменяет схему только после того, как все места билета уже известны.
void paintSeats(Seats& occupied, int a, int b, int groupSize,
                const Ticket& ticket, int value) {
    for (int segment = a; segment < b; ++segment) {
        int first = ticket.first;
        if (ticket.kind == Ticket::MOVED && segment >= ticket.station) {
            first = ticket.second;
        }
        for (int seat = first; seat < first + groupSize; ++seat) {
            occupied[segment][seat] = value;
        }
    }
}

struct Request {
    enum Status { WAITING, ACTIVE, CANCELLED };

    int id = 0;
    int a = 0;
    int b = 0;
    int groupSize = 0;
    Status status = WAITING;
    Ticket ticket;
};

} // namespace

void solve(std::istream& input, std::ostream& output) {
    int stationCount = 0;
    int seatCount = 0;
    int operationCount = 0;
    if (!(input >> stationCount >> seatCount >> operationCount)) return;

    Seats occupied(stationCount, std::vector<int>(seatCount + 1, 0));
    std::vector<Request> requests;
    requests.reserve(operationCount);
    std::unordered_map<int, std::size_t> byId;
    std::vector<std::size_t> waiting;

    auto processWaiting = [&]() {
        std::vector<std::size_t> candidates;
        candidates.swap(waiting);
        for (std::size_t index : candidates) {
            Request& request = requests[index];
            Ticket ticket = findTicket(occupied, request.a, request.b, request.groupSize);
            if (ticket.kind == Ticket::NONE) {
                waiting.push_back(index);
            } else {
                request.ticket = ticket;
                request.status = Request::ACTIVE;
                paintSeats(occupied, request.a, request.b, request.groupSize,
                           request.ticket, 1);
            }
        }
    };

    for (int operation = 0; operation < operationCount; ++operation) {
        std::string type;
        input >> type;
        if (type == "BOOK") {
            Request request;
            input >> request.id >> request.a >> request.b >> request.groupSize;
            std::size_t index = requests.size();
            requests.push_back(request);
            byId[request.id] = index;

            Ticket ticket = findTicket(occupied, request.a, request.b, request.groupSize);
            if (ticket.kind == Ticket::NONE) {
                waiting.push_back(index);
            } else {
                requests[index].ticket = ticket;
                requests[index].status = Request::ACTIVE;
                paintSeats(occupied, request.a, request.b, request.groupSize,
                           requests[index].ticket, 1);
            }
        } else { // CANCEL
            int id = 0;
            input >> id;
            std::size_t index = byId.at(id);
            Request& request = requests[index];
            if (request.status == Request::WAITING) {
                waiting.erase(std::remove(waiting.begin(), waiting.end(), index),
                              waiting.end());
            } else if (request.status == Request::ACTIVE) {
                paintSeats(occupied, request.a, request.b, request.groupSize,
                           request.ticket, 0);
                request.status = Request::CANCELLED;
                processWaiting();
                continue;
            }
            request.status = Request::CANCELLED;
        }
    }

    std::size_t activeCount = 0;
    for (const Request& request : requests) {
        if (request.status != Request::CANCELLED) ++activeCount;
    }

    output << "ACTIVE " << activeCount << '\n';
    for (const Request& request : requests) {
        if (request.status == Request::CANCELLED) continue;
        if (request.status == Request::WAITING) {
            output << "WAIT " << request.id << '\n';
        } else if (request.ticket.kind == Ticket::SEATED) {
            output << "SEATED " << request.id << ' ' << request.ticket.first << '\n';
        } else {
            output << "MOVE " << request.id << ' ' << request.ticket.station << ' '
                   << request.ticket.first << ' ' << request.ticket.second << '\n';
        }
    }
}
