#pragma once
#include <map>
#include <set>
#include <string>
class StagingArea {
public:
    std::map<std::string, std::string> addition;
    std::set<std::string> removal;
    static StagingArea load(const std::string& indexPath);
    void save(const std::string& indexPath) const;
    bool isEmpty() const { return addition.empty() && removal.empty(); }
    bool isStagedForAdd(const std::string& file) const { return addition.count(file) > 0; }
    bool isStagedForRemove(const std::string& file) const { return removal.count(file) > 0; }
    void clear() {
        addition.clear();
        removal.clear();
    }
};