#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <unordered_set>
#include "Commit.h"
// 建议类：抽象仓库的持久化状态，包括 HEAD、分支、标签、暂存区与对象库；
// 可自由扩充或重新设计。
// 注意：main.cpp 的 checkCWD 依赖 getGitliteDir()，请保留该方法。
class Repository {
public:
    // 元数据目录名，即 ".gitlite"
    static std::string getGitliteDir();
    // 初始化仓库
    static void init();
    static void add(const std::string& filename);
    static void commit(const std::string& message);
    static void rm(const std::string& filename);
    static void log();
    static void globalLog();

    static void listTags();
    static void tag(const std::string& name);
    static void tag(const std::string& name, const std::string& rev);
    
    static void status();
    static void branch(const std::string& branchName);
    static void rmBranch(const std::string& branchName);

    static void checkoutBranch(const std::string& branchName);
    static void checkoutFile(const std::string& filename);
    static void checkoutFileInCommit(const std::string& rev, const std::string& filename);
    static void reset(const std::string& rev);
    static void merge(const std::string& branchName);

    static void addRemote(const std::string& remoteName, const std::string& remotePath);
    static void rmRemote(const std::string& remoteName);
    static void push(const std::string& remoteName, const std::string& remoteBranch);
    static void fetch(const std::string& remoteName, const std::string& remoteBranch);
    static void pull(const std::string& remoteName, const std::string& remoteBranch);
private:
    // 下面 4 个是内部工具（辅助函数），只给 Repository 自己用，外面不用管
    static std::string getHeadCommitId(); //找到当前最新提交的编号
    static Commit getHeadCommit(); //把最新提交从硬盘读成对象
    static void saveBlob(const std::string& blobId, const std::string& content);
    static std::string readBlob(const std::string& blobId);
    static bool checkoutCommitSnapshot(const std::string& targetCommitId);
    static std::string findSplitPoint(const std::string& currHeadId, const std::string& givenHeadId);
    static std::unordered_set<std::string> collectAncestors(const std::string& startCommitId);
    static std::string stripNewline(std::string s);
    static std::string buildConflictContent(const std::string& currContent, const std::string& givenContent);
    static bool isIgnored(const std::string& filename);
    // log / global-log 辅助
    static std::string formatTimestamp(std::time_t timestamp);
    static void printCommit(const Commit& commit);
    //tag / revision 辅助
    static std::string getTagsDir();
    static bool isValidTagName(const std::string& name);
    static std::string resolveRevision(const std::string& rev);

    
    static std::string getHeadsDir();
    static std::string encodeRefName(const std::string& name);
    static std::string decodeRefName(const std::string& fileName);
    static bool isValidBranchName(const std::string& name);
    static std::string getCurrentBranchName();
    static bool branchExists(const std::string& name);
    static std::string getBranchHeadId(const std::string& name);
    static void setBranchHeadId(const std::string& name, const std::string& commitId);
    static std::vector<std::string> getAllBranches();

    static std::string getRemotesDir();
    static bool remoteExists(const std::string& name);
    static bool fetchImpl(const std::string& remoteName, const std::string& remoteBranch);
};

#endif // REPOSITORY_H
