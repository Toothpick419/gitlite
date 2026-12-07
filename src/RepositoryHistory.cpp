#include "../include/Repository.h"
#include "../include/Utils.h"
#include <iostream>
#include <ctime>
#include <cstdio>
#include <filesystem>
#include <algorithm>
#include <queue>
#include <unordered_set>
#include <vector>

std::string Repository::formatTimestamp(std::time_t timestamp) {
    static const char* weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

    std::tm* timeInfo = std::localtime(&timestamp);

    char timeBuf[32];
    std::snprintf(timeBuf, sizeof(timeBuf), "%02d %02d:%02d:%02d",
                  timeInfo->tm_mday, timeInfo->tm_hour, timeInfo->tm_min, timeInfo->tm_sec);

    char tzBuf[16];
    std::strftime(tzBuf, sizeof(tzBuf), "%z", timeInfo);

    return std::string(weekdays[timeInfo->tm_wday]) + " " +
           months[timeInfo->tm_mon] + " " +
           timeBuf + " " +
           std::to_string(timeInfo->tm_year + 1900) + " " +
           tzBuf;
}

void Repository::printCommit(const Commit& commit) {
    std::cout << "===" << std::endl;
    std::cout << "commit " << commit.getId() << std::endl;

    const auto& parents = commit.getParents();
    if (parents.size() == 2) {
        std::cout << "Merge: "
                  << parents[0].substr(0, 7) << " "
                  << parents[1].substr(0, 7) << std::endl;
    }

    std::cout << "Date: " << formatTimestamp(commit.getTimestamp()) << std::endl;
    std::cout << commit.getMessage() << std::endl;
    std::cout << std::endl;
} //套模板打印单条提交

void Repository::log() {
    std::string currentId = getHeadCommitId();

    while (!currentId.empty()) {
        Commit currentCommit = Commit::load(currentId);
        printCommit(currentCommit);

        const auto& parents = currentCommit.getParents();
        if (parents.empty()) {
            break;
        }
        currentId = parents[0];
    }
}

void Repository::globalLog() {
    std::unordered_set<std::string> visited;
    std::queue<std::string> q;

    auto enqueueStart = [&](const std::string& id) {
        if (!id.empty() && visited.insert(id).second) {
            q.push(id);
        }
    };

    // 1. 收集所有本地分支与远程跟踪分支指向的提交
    for (const auto& b : getAllBranches()) {
        enqueueStart(getBranchHeadId(b));
    }

    // 2. 收集所有标签指向的提交
    std::string tagsDir = getTagsDir();
    if (std::filesystem::exists(tagsDir)) {
        for (const auto& entry : std::filesystem::directory_iterator(tagsDir)) {
            if (entry.is_regular_file()) {
                enqueueStart(stripNewline(Utils::readContentsAsString(entry.path().string())));
            }
        }
    }

    // 3. 沿全部父引用 BFS 遍历所有可达提交
    std::vector<Commit> commits;
    while (!q.empty()) {
        std::string cur = q.front();
        q.pop();
        Commit c = Commit::load(cur);
        commits.push_back(c);
        for (const auto& parentId : c.getParents()) {
            if (visited.insert(parentId).second) {
                q.push(parentId);
            }
        }
    }

    // 4. 按时间戳从新到旧排序；时间戳相同时按完整 Commit ID 字典序从小到大排序
    std::sort(commits.begin(), commits.end(), [](const Commit& a, const Commit& b) {
        if (a.getTimestamp() != b.getTimestamp()) {
            return a.getTimestamp() > b.getTimestamp();
        }
        return a.getId() < b.getId();
    });

    for (const auto& c : commits) {
        printCommit(c);
    }
}