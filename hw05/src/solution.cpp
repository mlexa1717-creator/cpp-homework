#include "solve.hpp"

#include <cstddef>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

// Владелец буфера одного блока. Копировать владение нельзя, передаём перемещением.
class Block {
public:
    explicit Block(std::vector<char>&& bytes) noexcept : bytes_(std::move(bytes)) {}
    Block(const Block&) = delete;
    Block& operator=(const Block&) = delete;
    Block(Block&&) noexcept = default;
    Block& operator=(Block&&) noexcept = default;
    ~Block() = default;

    const std::vector<char>& bytes() const noexcept { return bytes_; }
    std::size_t size() const noexcept { return bytes_.size(); }

private:
    std::vector<char> bytes_;
};

using BlockPtr = std::shared_ptr<const Block>;
using File = std::vector<BlockPtr>;

class Archive {
public:
    explicit Archive(std::size_t blockSize) : blockSize_(blockSize) {}

    void put(const std::string& name, const std::string& data) {
        files_[name] = makeFile(data);
    }

    bool clone(const std::string& source, const std::string& destination) {
        auto found = files_.find(source);
        if (found == files_.end()) return false;
        File copy = found->second;
        files_[destination] = std::move(copy);
        return true;
    }

    bool append(const std::string& destination, const std::string& source) {
        auto dst = files_.find(destination);
        auto src = files_.find(source);
        if (dst == files_.end() || src == files_.end()) return false;

        std::string combined = content(dst->second);
        combined += content(src->second);
        files_[destination] = makeFile(combined);
        return true;
    }

    bool drop(const std::string& name) {
        auto found = files_.find(name);
        if (found == files_.end()) return false;
        files_.erase(found);
        return true;
    }

    long long volume() const {
        std::unordered_set<const Block*> seen;
        long long total = 0;
        for (const auto& entry : files_) {
            for (const BlockPtr& block : entry.second) {
                if (seen.insert(block.get()).second) {
                    total += static_cast<long long>(block->size());
                }
            }
        }
        return total;
    }

    void print(std::ostream& output) const {
        std::unordered_set<const Block*> seen;
        long long total = 0;
        for (const auto& entry : files_) {
            for (const BlockPtr& block : entry.second) {
                if (seen.insert(block.get()).second) {
                    total += static_cast<long long>(block->size());
                }
            }
        }

        output << "ARCHIVE " << files_.size() << ' ' << seen.size() << ' '
               << total << '\n';
        for (const auto& entry : files_) {
            output << entry.first << ' ';
            std::string data = content(entry.second);
            if (data.empty()) {
                output << '-';
            } else {
                output << data;
            }
            output << '\n';
        }
    }

private:
    // Пул хранит только слабые ссылки: блок жив, пока на него есть владелец в файлах.
    BlockPtr intern(const std::string& bytes) {
        auto found = pool_.find(bytes);
        if (found != pool_.end()) {
            if (BlockPtr alive = found->second.lock()) return alive;
            pool_.erase(found);
        }
        std::vector<char> buffer(bytes.begin(), bytes.end());
        BlockPtr block = std::make_shared<Block>(std::move(buffer));
        pool_[bytes] = block;
        return block;
    }

    File makeFile(const std::string& data) {
        File file;
        for (std::size_t start = 0; start < data.size(); start += blockSize_) {
            file.push_back(intern(data.substr(start, blockSize_)));
        }
        return file;
    }

    std::string content(const File& file) const {
        std::string result;
        for (const BlockPtr& block : file) {
            result.append(block->bytes().begin(), block->bytes().end());
        }
        return result;
    }

    std::size_t blockSize_ = 1;
    std::map<std::string, File> files_;
    std::map<std::string, std::weak_ptr<const Block>> pool_;
};

} // namespace

void solve(std::istream& input, std::ostream& output) {
    int blockSize = 0;
    int capacity = 0;
    int transactionCount = 0;
    if (!(input >> blockSize >> capacity >> transactionCount)) return;

    Archive archive(static_cast<std::size_t>(blockSize));

    for (int number = 1; number <= transactionCount; ++number) {
        int operationCount = 0;
        input >> operationCount;
        Archive backup = archive;
        bool error = false;

        for (int operation = 0; operation < operationCount; ++operation) {
            std::string command;
            input >> command;
            if (command == "PUT") {
                std::string name;
                std::string data;
                input >> name >> data;
                if (!error) {
                    if (data == "-") data.clear();
                    archive.put(name, data);
                }
            } else if (command == "CLONE") {
                std::string source;
                std::string destination;
                input >> source >> destination;
                if (!error && !archive.clone(source, destination)) error = true;
            } else if (command == "APPEND") {
                std::string destination;
                std::string source;
                input >> destination >> source;
                if (!error && !archive.append(destination, source)) error = true;
            } else if (command == "DROP") {
                std::string name;
                input >> name;
                if (!error && !archive.drop(name)) error = true;
            }
        }

        std::string decision;
        input >> decision;
        std::string status;
        if (decision == "ABORT") {
            status = "ABORT";
            archive = std::move(backup);
        } else if (error) {
            status = "ERROR";
            archive = std::move(backup);
        } else if (archive.volume() > capacity) {
            status = "FULL";
            archive = std::move(backup);
        } else {
            status = "OK";
        }
        output << "TX " << number << ' ' << status << '\n';
    }

    archive.print(output);
}
