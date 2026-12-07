#include "../include/Repository.h"
#include "../include/Commit.h"
#include "../include/Utils.h"
#include "../include/StagingArea.h"
#include <iostream>
#include <ctime> 
#include <filesystem>
#include <queue>
#include <set>
#include <unordered_set>

std::string Repository::getGitliteDir() {
    return ".gitlite";
}

void Repository::init() {
    std::string gitliteDir = getGitliteDir();

    // 1. 检查是否已经初始化
    if (Utils::exists(gitliteDir)) {
        std::cout << "A Gitlite version-control system already exists in the current directory." << std::endl;
        return;
    }

    // 2. 创建仓库目录结构
    Utils::createDirectories(Utils::join(gitliteDir, "objects", "commits"));//装所有的提交记录（Commit 对象）
    Utils::createDirectories(Utils::join(gitliteDir, "objects", "blobs"));//装所有文件的具体内容（Blob）
    Utils::createDirectories(Utils::join(gitliteDir, "refs", "heads"));//装所有的分支指针

    // 3. 创建并保存初始提交（注意核对你 Commit 构造函数的参数顺序）
    Commit initial("initial commit", 0, {}, {});
    initial.save();

    // 4. 设置 master 分支指向初始提交，HEAD 指向 master
    Utils::writeContents(Utils::join(Utils::join(gitliteDir, "refs", "heads"), "master"), initial.getId());
    Utils::writeContents(Utils::join(gitliteDir, "HEAD"), "master");
}

std::string Repository::getHeadCommitId() {
    return getBranchHeadId(getCurrentBranchName());
}
Commit Repository::getHeadCommit() {
    std::string headId = getHeadCommitId();
    return Commit::load(headId);
}

void Repository::saveBlob(const std::string& blobId, const std::string& content) {
    // 拼出存放路径：.gitlite/objects/blobs/<blobId>
    std::string blobPath = Utils::join(Utils::join(getGitliteDir(), "objects", "blobs"), blobId);

    // 如果硬盘里已经有同 ID 的文件，说明内容一模一样，不用重复写
    if (!Utils::exists(blobPath)) {
        Utils::writeContents(blobPath, content);
    }
}

std::string Repository::readBlob(const std::string& blobId) {
    std::string blobPath = Utils::join(Utils::join(getGitliteDir(), "objects", "blobs"), blobId);
    return Utils::readContentsAsString(blobPath);
}

void Repository::add(const std::string& filename) {
    // 第 1 步：检查文件名合法性（不能包含 / 或 \）
    if (filename.find('/') != std::string::npos || filename.find('\\') != std::string::npos) {
        std::cout << "Incorrect operands." << std::endl;
        return;
    }

    // 第 2 步：检查工作目录里有没有这个文件（且不能是文件夹）
    if (!Utils::exists(filename) || Utils::isDirectory(filename)) {
        std::cout << "File does not exist." << std::endl;
        return;
    }

    // 第 3 步：把当前的 HEAD 提交和暂存区从硬盘读出来
    std::string indexPath = Utils::join(getGitliteDir(), "index");
    Commit headCommit = getHeadCommit();
    StagingArea staging = StagingArea::load(indexPath);

    // 查一下：这个文件在 HEAD 里吗？在暂存区的“待添加表”里吗？
    const auto& headBlobs = headCommit.getBlobs();
    bool trackedInHead = headBlobs.count(filename) > 0;
    bool stagedForAdd = staging.isStagedForAdd(filename);

    // 第 4 步：如果没被跟踪、没被暂存、且被 .gitliteignore 忽略 -> 静默退出
    if (!trackedInHead && !stagedForAdd && isIgnored(filename)) {
        return;
    }

    // 第 5 步：读取工作文件的全部内容，算出 SHA-1 指纹（Blob ID）
    std::string content = Utils::readContentsAsString(filename);
    std::string blobId = Utils::sha1(content);

    // 第 6 步：拿当前文件和 HEAD 里的版本对比
    if (trackedInHead && headBlobs.at(filename) == blobId) {
        // 情况 A：跟 HEAD 一模一样 -> 清除所有暂存状态（既不待添加，也不待删除）
        staging.addition.erase(filename);
        staging.removal.erase(filename);
    } else {
        // 情况 B：是新文件，或者内容改过了
        staging.removal.erase(filename);     // 如果之前标记了待删除，取消掉
        saveBlob(blobId, content);           // 把文件内容存进 .gitlite/objects/blobs/
        staging.addition[filename] = blobId; // 在暂存区记一笔：文件名 -> Blob ID
    }

    // 第 7 步：把改好的暂存区存回硬盘（.gitlite/index）
    staging.save(indexPath);
}

void Repository::commit(const std::string& message) {
    // 第 1 步：检查提交信息是否为空
    if (message.empty()) {
        std::cout << "Please enter a commit message." << std::endl;
        return;
    }

    // 第 2 步：读取暂存区，如果既没待添加也没待删除的文件，直接报错
    std::string indexPath = Utils::join(getGitliteDir(), "index");
    StagingArea staging = StagingArea::load(indexPath);
    if (staging.addition.empty() && staging.removal.empty()) {
        std::cout << "No changes added to the commit." << std::endl;
        return;
    }

    // 第 3 步：复制当前 HEAD 提交的文件清单作为底稿
    std::string headId = getHeadCommitId();
    Commit headCommit = Commit::load(headId);
    std::map<std::string, std::string> newBlobs = headCommit.getBlobs();

    // 第 4 步：把暂存区的增删改动合并进新清单
    for (const auto& [filename, blobId] : staging.addition) {
        newBlobs[filename] = blobId; // 新增或覆盖成新版本
    }
    for (const auto& filename : staging.removal) {
        newBlobs.erase(filename);    // 从新提交里剔除
    }

    // 第 5 步：生成新 Commit 并保存到 .gitlite/objects/commits/
    Commit newCommit(message, std::time(nullptr), {headId}, newBlobs);
    newCommit.save();

    // 第 6 步：把当前分支（比如 master）的书签更新为新 Commit ID
    setBranchHeadId(getCurrentBranchName(), newCommit.getId());

    // 第 7 步：清空暂存区并写回硬盘
    staging.clear();
    staging.save(indexPath);
}
void Repository::rm(const std::string& filename) {
    // 第 1 步：加载暂存区和 HEAD 提交
    std::string indexPath = Utils::join(getGitliteDir(), "index");
    StagingArea staging = StagingArea::load(indexPath);
    Commit headCommit = getHeadCommit();

    bool stagedForAdd = staging.isStagedForAdd(filename);
    bool trackedInHead = headCommit.getBlobs().count(filename) > 0;

    // 第 2 步：既没暂存，也没被 HEAD 跟踪 -> 报错退出
    if (!stagedForAdd && !trackedInHead) {
        std::cout << "No reason to remove the file." << std::endl;
        return;
    }

    // 第 3 步：如果之前 add 过，先从“待添加表”里撤回
    if (stagedForAdd) {
        staging.addition.erase(filename);
    }

    // 第 4 步：只有当文件在 HEAD 里有记录时，才记入“待删除表”并删掉硬盘上的工作文件
    if (trackedInHead) {
        staging.removal.insert(filename);
        if (Utils::exists(filename) && !Utils::isDirectory(filename)) {
            std::filesystem::remove(filename);
        }
    }

    // 第 5 步：保存暂存区
    staging.save(indexPath);
}


#include <set>
#include <map>
#include <sstream>
#include <algorithm>

namespace {

// 解析单条 .gitliteignore 模式：支持 *、? 和 \ 转义
bool matchWildcard(const std::string& pat, const std::string& str) {
    size_t p = 0, s = 0;
    size_t starIdx = std::string::npos;
    size_t matchIdx = 0;

    while (s < str.size()) {
        if (p < pat.size() && pat[p] == '\\' && p + 1 < pat.size()) {
            // 转义字符按普通字面值匹配
            if (pat[p + 1] == str[s]) {
                p += 2;
                ++s;
            } else if (starIdx != std::string::npos) {
                p = starIdx + 1;
                s = ++matchIdx;
            } else {
                return false;
            }
        } else if (p < pat.size() && (pat[p] == '?' || pat[p] == str[s])) {
            ++p;
            ++s;
        } else if (p < pat.size() && pat[p] == '*') {
            starIdx = p++;
            matchIdx = s;
        } else if (starIdx != std::string::npos) {
            p = starIdx + 1;
            s = ++matchIdx;
        } else {
            return false;
        }
    }

    while (p < pat.size() && pat[p] == '*') {
        ++p;
    }
    return p == pat.size();
}

} // namespace

// ==========================================
// 分支引用底层辅助函数
// ==========================================

std::string Repository::stripNewline(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) {
        s.pop_back();
    }
    return s;
}

std::string Repository::getHeadsDir() {
    return Utils::join(getGitliteDir(), "refs", "heads");
}

std::string Repository::encodeRefName(const std::string& name) {
    std::string res;
    for (char c : name) {
        if (c == '/') res += "__slash__";
        else res += c;
    }
    return res;
}

std::string Repository::decodeRefName(const std::string& fileName) {
    std::string res = fileName;
    const std::string token = "__slash__";
    size_t pos = 0;
    while ((pos = res.find(token, pos)) != std::string::npos) {
        res.replace(pos, token.size(), "/");
        pos += 1;
    }
    return res;
}

bool Repository::isValidBranchName(const std::string& name) {
    if (name.empty()) return false;
    auto isAlphaNum = [](unsigned char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    };
    if (!isAlphaNum(static_cast<unsigned char>(name[0]))) return false;
    for (size_t i = 1; i < name.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (!isAlphaNum(c) && c != '.' && c != '_' && c != '-') {
            return false;
        }
    }
    return true;
}

std::string Repository::getCurrentBranchName() {
    std::string headPath = Utils::join(getGitliteDir(), "HEAD");
    return stripNewline(Utils::readContentsAsString(headPath));
}

bool Repository::branchExists(const std::string& name) {
    std::string p = Utils::join(getHeadsDir(), encodeRefName(name));
    return Utils::exists(p) && !Utils::isDirectory(p);
}

std::string Repository::getBranchHeadId(const std::string& name) {
    std::string p = Utils::join(getHeadsDir(), encodeRefName(name));
    return stripNewline(Utils::readContentsAsString(p));
}

void Repository::setBranchHeadId(const std::string& name, const std::string& commitId) {
    Utils::createDirectories(getHeadsDir());
    std::string p = Utils::join(getHeadsDir(), encodeRefName(name));
    Utils::writeContents(p, commitId);
}

std::vector<std::string> Repository::getAllBranches() {
    std::vector<std::string> branches;
    std::string headsDir = getHeadsDir();
    if (!Utils::exists(headsDir)) return branches;

    for (const auto& entry : std::filesystem::directory_iterator(headsDir)) {
        if (entry.is_regular_file()) {
            branches.push_back(decodeRefName(entry.path().filename().string()));
        }
    }
    std::sort(branches.begin(), branches.end());
    return branches;
}

// ==========================================
// .gitliteignore 匹配逻辑
// ==========================================

bool Repository::isIgnored(const std::string& filename) {
    if (!Utils::exists(".gitliteignore") || Utils::isDirectory(".gitliteignore")) {
        return false;
    }

    std::string content = Utils::readContentsAsString(".gitliteignore");
    std::istringstream iss(content);
    std::string line;
    bool ignored = false;

    while (std::getline(iss, line)) {
        // 仅去除 Windows 换行符末尾可能存在的 \r，保留空格
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // 空行或未转义的 # 注释行跳过
        if (line.empty() || line[0] == '#') {
            continue;
        }

        bool negate = false;
        size_t start = 0;
        if (line[0] == '!') {
            negate = true;
            start = 1;
        }

        // 前导 '/' 表示工作目录根目录，Gitlite 只处理根目录文件，等价去掉
        if (start < line.size() && line[start] == '/') {
            ++start;
        }

        std::string pattern = line.substr(start);
        if (matchWildcard(pattern, filename)) {
            ignored = !negate;
        }
    }

    return ignored;
}

// ==========================================
// Subtask 3 命令实现：branch / rm-branch / status
// ==========================================

void Repository::branch(const std::string& branchName) {
    if (!isValidBranchName(branchName)) {
        std::cout << "Incorrect operands." << std::endl;
        return;
    }
    if (branchExists(branchName) || remoteExists(branchName)) {
        std::cout << "A branch with that name already exists." << std::endl;
        return;
    }
    setBranchHeadId(branchName, getHeadCommitId());
}

void Repository::rmBranch(const std::string& branchName) {
    if (!branchExists(branchName)) {
        std::cout << "A branch with that name does not exist." << std::endl;
        return;
    }
    if (branchName == getCurrentBranchName()) {
        std::cout << "Cannot remove the current branch." << std::endl;
        return;
    }
    std::string p = Utils::join(getHeadsDir(), encodeRefName(branchName));
    std::filesystem::remove(p);
}

void Repository::status() {
    std::string currBranch = getCurrentBranchName();
    Commit headCommit = getHeadCommit();
    const auto& tracked = headCommit.getBlobs();

    std::string indexPath = Utils::join(getGitliteDir(), "index");
    StagingArea staging = StagingArea::load(indexPath);

    // 1. 扫描工作目录根目录下的所有普通文件
    std::map<std::string, std::string> cwdBlobs;
    for (const auto& entry : std::filesystem::directory_iterator(".")) {
        if (!entry.is_regular_file()) continue;
        std::string fname = entry.path().filename().string();
        if (fname == getGitliteDir()) continue;
        cwdBlobs[fname] = Utils::sha1(Utils::readContentsAsString(fname));
    }

    // 2. 收集 Branches
    std::vector<std::string> branches = getAllBranches();

    // 3. 收集 Staged Files 与 Removed Files（std::map / std::set 自带字典序）
    std::set<std::string> stagedFiles;
    for (const auto& [fname, blobId] : staging.addition) {
        stagedFiles.insert(fname);
    }
    const std::set<std::string>& removedFiles = staging.removal;

    // 4. 收集 Modifications Not Staged For Commit（4 种情况，不受 ignore 影响）
    std::map<std::string, std::string> unstagedMods;
    for (const auto& [fname, headBlob] : tracked) {
        if (staging.addition.count(fname) == 0 && staging.removal.count(fname) == 0) {
            auto it = cwdBlobs.find(fname);
            if (it != cwdBlobs.end() && it->second != headBlob) {
                unstagedMods[fname] = " (modified)";
            } else if (it == cwdBlobs.end()) {
                unstagedMods[fname] = " (deleted)";
            }
        }
    }
    for (const auto& [fname, stagedBlob] : staging.addition) {
        auto it = cwdBlobs.find(fname);
        if (it != cwdBlobs.end() && it->second != stagedBlob) {
            unstagedMods[fname] = " (modified)";
        } else if (it == cwdBlobs.end()) {
            unstagedMods[fname] = " (deleted)";
        }
    }

    // 5. 收集 Untracked Files
    std::set<std::string> untrackedFiles;
    for (const auto& [fname, blobId] : cwdBlobs) {
        bool isTracked = tracked.count(fname) > 0;
        bool isStagedAdd = staging.addition.count(fname) > 0;
        bool isStagedRm = staging.removal.count(fname) > 0;

        if (isTracked && isStagedRm) {
            // 特殊边界：曾被跟踪且已暂存删除，又在工作区新建同名文件 -> 即使被 ignore 也必须显示
            untrackedFiles.insert(fname);
        } else if (!isTracked && !isStagedAdd) {
            if (!isIgnored(fname)) {
                untrackedFiles.insert(fname);
            }
        }
    }

    // 6. 严格按规范格式输出
    std::cout << "=== Branches ===\n";
    for (const auto& b : branches) {
        if (b == currBranch) std::cout << "*";
        std::cout << b << "\n";
    }
    std::cout << "\n";

    std::cout << "=== Staged Files ===\n";
    for (const auto& f : stagedFiles) {
        std::cout << f << "\n";
    }
    std::cout << "\n";

    std::cout << "=== Removed Files ===\n";
    for (const auto& f : removedFiles) {
        std::cout << f << "\n";
    }
    std::cout << "\n";

    std::cout << "=== Modifications Not Staged For Commit ===\n";
    for (const auto& [f, suffix] : unstagedMods) {
        std::cout << f << suffix << "\n";
    }
    std::cout << "\n";

    std::cout << "=== Untracked Files ===\n";
    for (const auto& f : untrackedFiles) {
        std::cout << f << "\n";
    }
}

// ==========================================
// Subtask 4 命令实现：checkout / reset
// ==========================================

bool Repository::checkoutCommitSnapshot(const std::string& targetCommitId) {
    Commit currCommit = getHeadCommit();
    Commit targetCommit = Commit::load(targetCommitId);
    const auto& currBlobs = currCommit.getBlobs();
    const auto& targetBlobs = targetCommit.getBlobs();

    std::string indexPath = Utils::join(getGitliteDir(), "index");
    StagingArea staging = StagingArea::load(indexPath);

    // 1. 检查工作区是否有未被跟踪、未暂存且未被 ignore 的文件将被目标提交覆盖
    for (const auto& [fname, blobId] : targetBlobs) {
        if (Utils::exists(fname) && !Utils::isDirectory(fname)) {
            bool isTracked = currBlobs.count(fname) > 0;
            bool isStagedAdd = staging.isStagedForAdd(fname);
            if (!isTracked && !isStagedAdd && !isIgnored(fname)) {
                std::cout << "There is an untracked file in the way; delete it, or add and commit it first." << std::endl;
                return false;
            }
        }
    }

    // 2. 用目标提交中的文件版本覆盖/创建工作文件
    for (const auto& [fname, blobId] : targetBlobs) {
        Utils::writeContents(fname, readBlob(blobId));
    }

    // 3. 删除当前提交跟踪、但目标提交不跟踪的工作文件
    for (const auto& [fname, blobId] : currBlobs) {
        if (targetBlobs.count(fname) == 0 && Utils::exists(fname) && !Utils::isDirectory(fname)) {
            std::filesystem::remove(fname);
        }
    }

    // 4. 清空暂存区
    staging.clear();
    staging.save(indexPath);
    return true;
}

void Repository::checkoutFileInCommit(const std::string& rev, const std::string& filename) {
    std::string commitId = resolveRevision(rev);
    if (commitId.empty()) {
        std::cout << "No commit with that id exists." << std::endl;
        return;
    }

    Commit targetCommit = Commit::load(commitId);
    const auto& blobs = targetCommit.getBlobs();
    auto it = blobs.find(filename);
    if (it == blobs.end()) {
        std::cout << "File does not exist in that commit." << std::endl;
        return;
    }

    Utils::writeContents(filename, readBlob(it->second));
}

void Repository::checkoutFile(const std::string& filename) {
    checkoutFileInCommit(getHeadCommitId(), filename);
}

void Repository::checkoutBranch(const std::string& branchName) {
    if (!branchExists(branchName)) {
        std::cout << "No such branch exists." << std::endl;
        return;
    }
    if (branchName == getCurrentBranchName()) {
        std::cout << "No need to checkout the current branch." << std::endl;
        return;
    }

    std::string targetCommitId = getBranchHeadId(branchName);
    if (!checkoutCommitSnapshot(targetCommitId)) {
        return;
    }

    // 切换 HEAD 指向目标分支（不移动分支自身的头指针）
    Utils::writeContents(Utils::join(getGitliteDir(), "HEAD"), branchName);
}

void Repository::reset(const std::string& rev) {
    std::string targetCommitId = resolveRevision(rev);
    if (targetCommitId.empty()) {
        std::cout << "No commit with that id exists." << std::endl;
        return;
    }

    if (!checkoutCommitSnapshot(targetCommitId)) {
        return;
    }

    // 移动当前分支的头指针到目标提交（不切换当前分支）
    setBranchHeadId(getCurrentBranchName(), targetCommitId);
}

// ==========================================
// Subtask 5 命令实现：merge
// ==========================================

namespace {

std::string getBlobOrEmpty(const std::map<std::string, std::string>& blobs, const std::string& fname) {
    auto it = blobs.find(fname);
    return it == blobs.end() ? "" : it->second;
}

} // namespace

std::unordered_set<std::string> Repository::collectAncestors(const std::string& startCommitId) {
    std::unordered_set<std::string> ancestors;
    std::queue<std::string> q;
    ancestors.insert(startCommitId);
    q.push(startCommitId);

    while (!q.empty()) {
        std::string cur = q.front();
        q.pop();
        Commit c = Commit::load(cur);
        for (const auto& parentId : c.getParents()) {
            if (ancestors.insert(parentId).second) {
                q.push(parentId);
            }
        }
    }
    return ancestors;
}

std::string Repository::findSplitPoint(const std::string& currHeadId, const std::string& givenHeadId) {
    std::unordered_set<std::string> currAncestors = collectAncestors(currHeadId);
    std::unordered_set<std::string> visited;
    std::queue<std::string> q;

    visited.insert(givenHeadId);
    q.push(givenHeadId);

    while (!q.empty()) {
        std::string cur = q.front();
        q.pop();
        if (currAncestors.count(cur) > 0) {
            return cur;
        }
        Commit c = Commit::load(cur);
        for (const auto& parentId : c.getParents()) {
            if (visited.insert(parentId).second) {
                q.push(parentId);
            }
        }
    }
    return "";
}

std::string Repository::buildConflictContent(const std::string& currContent, const std::string& givenContent) {
    std::string res = "<<<<<<< HEAD\n";
    if (!currContent.empty()) {
        res += currContent;
        if (currContent.back() != '\n') {
            res += '\n';
        }
    }
    res += "=======\n";
    if (!givenContent.empty()) {
        res += givenContent;
        if (givenContent.back() != '\n') {
            res += '\n';
        }
    }
    res += ">>>>>>>\n";
    return res;
}

void Repository::merge(const std::string& branchName) {
    // 1. 前置失败检查（严格按规范顺序）
    std::string indexPath = Utils::join(getGitliteDir(), "index");
    StagingArea staging = StagingArea::load(indexPath);
    if (!staging.addition.empty() || !staging.removal.empty()) {
        std::cout << "You have uncommitted changes." << std::endl;
        return;
    }
    if (!branchExists(branchName)) {
        std::cout << "A branch with that name does not exist." << std::endl;
        return;
    }
    std::string currBranch = getCurrentBranchName();
    if (branchName == currBranch) {
        std::cout << "Cannot merge a branch with itself." << std::endl;
        return;
    }

    std::string currHeadId = getHeadCommitId();
    std::string givenHeadId = getBranchHeadId(branchName);
    std::string splitId = findSplitPoint(currHeadId, givenHeadId);

    // 2. 特殊历史关系
    if (splitId == givenHeadId) {
        std::cout << "Given branch is an ancestor of the current branch." << std::endl;
        return;
    }
    if (splitId == currHeadId) {
        if (!checkoutCommitSnapshot(givenHeadId)) {
            return;
        }
        setBranchHeadId(currBranch, givenHeadId);
        std::cout << "Current branch fast-forwarded." << std::endl;
        return;
    }

    // 3. 普通合并：先计算需要写入和删除的路径，不直接修改硬盘
    Commit splitCommit = Commit::load(splitId);
    Commit currCommit = Commit::load(currHeadId);
    Commit givenCommit = Commit::load(givenHeadId);

    const auto& splitBlobs = splitCommit.getBlobs();
    const auto& currBlobs = currCommit.getBlobs();
    const auto& givenBlobs = givenCommit.getBlobs();

    std::set<std::string> allFiles;
    for (const auto& [fname, _] : splitBlobs) allFiles.insert(fname);
    for (const auto& [fname, _] : currBlobs) allFiles.insert(fname);
    for (const auto& [fname, _] : givenBlobs) allFiles.insert(fname);

    std::map<std::string, std::string> newBlobs = currBlobs;
    std::map<std::string, std::string> toWrite; // fname -> 新文件内容
    std::vector<std::string> toDelete;          // 要从工作区删除的文件
    bool hasConflict = false;

    for (const auto& fname : allFiles) {
        std::string s = getBlobOrEmpty(splitBlobs, fname);
        std::string c = getBlobOrEmpty(currBlobs, fname);
        std::string g = getBlobOrEmpty(givenBlobs, fname);

        if (c == s && g != s && !g.empty()) {
            // 规则 1：给定分支修改，当前分支未修改 -> 写入给定版本
            toWrite[fname] = readBlob(g);
            newBlobs[fname] = g;
        } else if (c == s && !s.empty() && g.empty()) {
            // 规则 6：分割点存在、当前未修改、给定已删除 -> 删除
            toDelete.push_back(fname);
            newBlobs.erase(fname);
        } else if (s.empty() && c.empty() && !g.empty()) {
            // 规则 5：仅存在于给定分支 -> 写入给定版本
            toWrite[fname] = readBlob(g);
            newBlobs[fname] = g;
        } else if (g == s || c == g) {
            // 规则 2 / 3 / 4 / 7：保持当前分支原样（不写入也不删除）
            continue;
        } else {
            // 规则 8：两边以不同方式修改 -> 冲突
            std::string currContent = c.empty() ? "" : readBlob(c);
            std::string givenContent = g.empty() ? "" : readBlob(g);
            std::string conflictContent = buildConflictContent(currContent, givenContent);
            std::string conflictBlobId = Utils::sha1(conflictContent);

            toWrite[fname] = conflictContent;
            newBlobs[fname] = conflictBlobId;
            hasConflict = true;
        }
    }

    // 4. 未跟踪文件安全检查（仅针对本次合并实际会写入或删除的路径）
    auto checkUntrackedInWay = [&](const std::string& fname) -> bool {
        if (Utils::exists(fname) && !Utils::isDirectory(fname)) {
            bool isTracked = currBlobs.count(fname) > 0;
            bool isStagedAdd = staging.isStagedForAdd(fname);
            if (!isTracked && !isStagedAdd && !isIgnored(fname)) {
                std::cout << "There is an untracked file in the way; delete it, or add and commit it first." << std::endl;
                return true;
            }
        }
        return false;
    };

    for (const auto& [fname, _] : toWrite) {
        if (checkUntrackedInWay(fname)) return;
    }
    for (const auto& fname : toDelete) {
        if (checkUntrackedInWay(fname)) return;
    }

    // 5. 正式落盘写入/删除，并创建双亲合并提交
    for (const auto& [fname, content] : toWrite) {
        Utils::writeContents(fname, content);
        saveBlob(newBlobs[fname], content);
    }
    for (const auto& fname : toDelete) {
        if (Utils::exists(fname) && !Utils::isDirectory(fname)) {
            std::filesystem::remove(fname);
        }
    }

    std::string msg = "Merged " + branchName + " into " + currBranch + ".";
    Commit mergeCommit(msg, std::time(nullptr), {currHeadId, givenHeadId}, newBlobs);
    mergeCommit.save();

    setBranchHeadId(currBranch, mergeCommit.getId());
    staging.clear();
    staging.save(indexPath);

    if (hasConflict) {
        std::cout << "Encountered a merge conflict." << std::endl;
    }
}

