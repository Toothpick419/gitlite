#include "../include/Repository.h"
#include "../include/Utils.h"
#include <iostream>
#include <ctime>
#include <cstdio>
#include <filesystem>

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
    std::string commitsDir = Utils::join(getGitliteDir(), "objects", "commits");

    for (const auto& entry : std::filesystem::directory_iterator(commitsDir)) { //创建一个“文件夹扫描器”，指向 commitsDir（也就是 .gitlite/objects/commits）
        if (!entry.is_regular_file()) {
            continue;
        }
        std::string commitId = entry.path().filename().string();
        Commit commit = Commit::load(commitId);
        printCommit(commit);
    }
}