#include "../include/Repository.h"
#include "../include/Utils.h"
#include <iostream>
#include <map>
#include <regex>
#include <filesystem>

std::string Repository::getTagsDir() {
    return Utils::join(getGitliteDir(), "refs", "tags");
}

bool Repository::isValidTagName(const std::string& name) {
    // 规则：[A-Za-z0-9][A-Za-z0-9._-]* 且不允许 / 或 '\'
    if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos) {
        return false;
    }
    static const std::regex pattern("^[A-Za-z0-9][A-Za-z0-9._-]*$");
    return std::regex_match(name, pattern);
}

std::string Repository::resolveRevision(const std::string& rev) {
    if (rev.empty()) {
        return "";
    }

    // 1. 当输入与已有标签名完全相同时，优先解析为标签
    std::string tagsDir = getTagsDir();
    if (std::filesystem::exists(tagsDir)) {
        std::string tagFile = Utils::join(tagsDir, rev);
        if (std::filesystem::exists(tagFile) && std::filesystem::is_regular_file(tagFile)) {
            return Utils::readContentsAsString(tagFile);
        }
    }

    // 2. 否则按提交 ID 前缀匹配；多个匹配时选择 ID 字典序最小者
    std::string commitsDir = Utils::join(getGitliteDir(), "objects", "commits");
    std::string bestMatchId;

    if (std::filesystem::exists(commitsDir)) {
        for (const auto& entry : std::filesystem::directory_iterator(commitsDir)) {
            if (!entry.is_regular_file()) {
                continue;
            }
            std::string commitId = entry.path().filename().string();
            if (commitId.rfind(rev, 0) == 0) {
                if (bestMatchId.empty() || commitId < bestMatchId) {
                    bestMatchId = commitId;
                }
            }
        }
    }

    return bestMatchId; // 未找到时返回空字符串 ""
}

void Repository::listTags() {
    std::string tagsDir = getTagsDir();
    if (!std::filesystem::exists(tagsDir)) {
        return;
    }

    // std::map 会自动按 key（标签名）字典序排序
    std::map<std::string, std::string> tagToCommit;
    for (const auto& entry : std::filesystem::directory_iterator(tagsDir)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        std::string tagName = entry.path().filename().string();
        std::string commitId = Utils::readContentsAsString(entry.path().string());
        tagToCommit[tagName] = commitId;
    }

    for (const auto& [tagName, commitId] : tagToCommit) {
        std::cout << tagName << " " << commitId << std::endl;
    }
}

void Repository::tag(const std::string& name) {
    tag(name, getHeadCommitId());
}

void Repository::tag(const std::string& name, const std::string& rev) {
    if (!isValidTagName(name)) {
        std::cout << "Incorrect operands." << std::endl;
        return;
    }

    std::string tagsDir = getTagsDir();
    Utils::createDirectories(tagsDir);

    std::string tagFile = Utils::join(tagsDir, name);
    if (std::filesystem::exists(tagFile)) {
        std::cout << "A tag with that name already exists." << std::endl;
        return;
    }

    std::string targetCommitId = resolveRevision(rev);
    if (targetCommitId.empty()) {
        std::cout << "No commit with that id exists." << std::endl;
        return;
    }

    Utils::writeContents(tagFile, targetCommitId);
}