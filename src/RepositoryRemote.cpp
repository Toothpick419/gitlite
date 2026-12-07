#include "../include/Repository.h"
#include "../include/Utils.h"
#include <iostream>
#include <filesystem>

// ==========================================
// Bonus-1 命令实现：add-remote / rm-remote / push / fetch / pull
// ==========================================

namespace {

void copyObjectSubdir(const std::string& srcDir, const std::string& dstDir) {
    if (!Utils::isDirectory(srcDir)) return;
    Utils::createDirectories(dstDir);
    for (const auto& entry : std::filesystem::directory_iterator(srcDir)) {
        if (!entry.is_regular_file()) continue;
        std::string name = entry.path().filename().string();
        std::string dstPath = Utils::join(dstDir, name);
        if (!Utils::exists(dstPath)) {
            Utils::writeContents(dstPath, Utils::readContentsAsString(entry.path().string()));
        }
    }
}

void copyObjects(const std::string& srcGitliteDir, const std::string& dstGitliteDir) {
    copyObjectSubdir(Utils::join(srcGitliteDir, "objects", "commits"),
                     Utils::join(dstGitliteDir, "objects", "commits"));
    copyObjectSubdir(Utils::join(srcGitliteDir, "objects", "blobs"),
                     Utils::join(dstGitliteDir, "objects", "blobs"));
}

} // namespace

std::string Repository::getRemotesDir() {
    return Utils::join(getGitliteDir(), "remotes");
}

bool Repository::remoteExists(const std::string& name) {
    std::string p = Utils::join(getRemotesDir(), name);
    return Utils::exists(p) && !Utils::isDirectory(p);
}

void Repository::addRemote(const std::string& remoteName, const std::string& remotePath) {
    if (!isValidBranchName(remoteName)) {
        std::cout << "Incorrect operands." << std::endl;
        return;
    }
    if (remoteExists(remoteName) || branchExists(remoteName)) {
        std::cout << "A remote with that name already exists." << std::endl;
        return;
    }
    Utils::createDirectories(getRemotesDir());
    Utils::writeContents(Utils::join(getRemotesDir(), remoteName), remotePath);
}

void Repository::rmRemote(const std::string& remoteName) {
    if (!remoteExists(remoteName)) {
        std::cout << "A remote with that name does not exist." << std::endl;
        return;
    }
    std::filesystem::remove(Utils::join(getRemotesDir(), remoteName));
}

void Repository::push(const std::string& remoteName, const std::string& remoteBranch) {
    if (!isValidBranchName(remoteName) || !isValidBranchName(remoteBranch)) {
        std::cout << "Incorrect operands." << std::endl;
        return;
    }
    if (!remoteExists(remoteName)) {
        std::cout << "Remote directory not found." << std::endl;
        return;
    }

    std::string remoteDir = stripNewline(Utils::readContentsAsString(Utils::join(getRemotesDir(), remoteName)));
    if (!Utils::isDirectory(remoteDir)) {
        std::cout << "Remote directory not found." << std::endl;
        return;
    }

    std::string localHeadId = getHeadCommitId();
    std::string remoteHeadsDir = Utils::join(remoteDir, "refs", "heads");
    std::string remoteBranchPath = Utils::join(remoteHeadsDir, encodeRefName(remoteBranch));

    if (Utils::exists(remoteBranchPath) && !Utils::isDirectory(remoteBranchPath)) {
        std::string remoteHeadId = stripNewline(Utils::readContentsAsString(remoteBranchPath));
        std::unordered_set<std::string> localAncestors = collectAncestors(localHeadId);
        if (localAncestors.count(remoteHeadId) == 0) {
            std::cout << "Please pull down remote changes before pushing." << std::endl;
            return;
        }
    }

    copyObjects(getGitliteDir(), remoteDir);
    Utils::createDirectories(remoteHeadsDir);
    Utils::writeContents(remoteBranchPath, localHeadId);
}

bool Repository::fetchImpl(const std::string& remoteName, const std::string& remoteBranch) {
    if (!isValidBranchName(remoteName) || !isValidBranchName(remoteBranch)) {
        std::cout << "Incorrect operands." << std::endl;
        return false;
    }
    if (!remoteExists(remoteName)) {
        std::cout << "Remote directory not found." << std::endl;
        return false;
    }

    std::string remoteDir = stripNewline(Utils::readContentsAsString(Utils::join(getRemotesDir(), remoteName)));
    if (!Utils::isDirectory(remoteDir)) {
        std::cout << "Remote directory not found." << std::endl;
        return false;
    }

    std::string remoteBranchPath = Utils::join(Utils::join(remoteDir, "refs", "heads"), encodeRefName(remoteBranch));
    if (!Utils::exists(remoteBranchPath) || Utils::isDirectory(remoteBranchPath)) {
        std::cout << "That remote does not have that branch." << std::endl;
        return false;
    }

    std::string remoteHeadId = stripNewline(Utils::readContentsAsString(remoteBranchPath));
    copyObjects(remoteDir, getGitliteDir());
    setBranchHeadId(remoteName + "/" + remoteBranch, remoteHeadId);
    return true;
}

void Repository::fetch(const std::string& remoteName, const std::string& remoteBranch) {
    fetchImpl(remoteName, remoteBranch);
}

void Repository::pull(const std::string& remoteName, const std::string& remoteBranch) {
    if (!fetchImpl(remoteName, remoteBranch)) {
        return;
    }
    merge(remoteName + "/" + remoteBranch);
}
