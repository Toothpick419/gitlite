#include "../include/SomeObj.h"
#include "../include/Repository.h"
#include "../include/Utils.h"
#include <iostream>
SomeObj::SomeObj() {}

// ---------------- Subtask 1：init / add / commit / rm ----------------

void SomeObj::init() {
    Repository::init();// TODO: 创建 .gitlite 目录、initial commit 与 master 分支
}

void SomeObj::add(const std::string& f) {
    Repository::add(f);
}

void SomeObj::commit(const std::string& m) {
    Repository::commit(m);
}

void SomeObj::rm(const std::string& f) {
    Repository::rm(f);
}

// ---------------- Subtask 2：log / global-log / tag ----------------
void SomeObj::log() {
    Repository::log();
}

void SomeObj::globalLog() {
    Repository::globalLog();
}

void SomeObj::listTags() {
    Repository::listTags();
}

void SomeObj::tag(const std::string& n) {
    Repository::tag(n);
}

void SomeObj::tag(const std::string& n, const std::string& rev) {
    Repository::tag(n, rev);
}

// ---------------- Subtask 3：status / branch / rm-branch ----------------

void SomeObj::status() {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::status();
}

void SomeObj::branch(const std::string& branchName) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::branch(branchName);
}

void SomeObj::rmBranch(const std::string& branchName) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::rmBranch(branchName);
}

// ---------------- Subtask 4：checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string& branchName) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::checkoutBranch(branchName);
}

void SomeObj::checkoutFile(const std::string& filename) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::checkoutFile(filename);
}

void SomeObj::checkoutFileInCommit(const std::string& rev, const std::string& filename) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::checkoutFileInCommit(rev, filename);
}

void SomeObj::reset(const std::string& rev) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::reset(rev);
}

// ---------------- Subtask 5：merge ----------------

void SomeObj::merge(const std::string& branchName) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::merge(branchName);
}

// ---------------- Bonus-1：add-remote / rm-remote / push / fetch / pull ----------------

void SomeObj::addRemote(const std::string& remoteName, const std::string& remotePath) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::addRemote(remoteName, remotePath);
}

void SomeObj::rmRemote(const std::string& remoteName) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::rmRemote(remoteName);
}

void SomeObj::push(const std::string& remoteName, const std::string& remoteBranch) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::push(remoteName, remoteBranch);
}

void SomeObj::fetch(const std::string& remoteName, const std::string& remoteBranch) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::fetch(remoteName, remoteBranch);
}

void SomeObj::pull(const std::string& remoteName, const std::string& remoteBranch) {
    if (!Utils::exists(Repository::getGitliteDir())) {
        std::cout << "Not in an initialized Gitlite directory." << std::endl;
        return;
    }
    Repository::pull(remoteName, remoteBranch);
}

// ---------------- Bonus-2：diff / show ----------------

void SomeObj::diff() {
    // TODO: 比较当前提交与工作目录并输出差异，无差异时不输出
}

void SomeObj::diffWithCommit(const std::string&) {
    // TODO: 解析 revision，比较指定提交与工作目录，无差异时不输出
}

void SomeObj::diffBetween(const std::string&, const std::string&) {
    // TODO: 解析两个 revision 并比较对应提交，无差异时不输出
}

void SomeObj::show() {
    // TODO: 显示当前提交及其相对第一父提交的差异
}

void SomeObj::show(const std::string&) {
    // TODO: 显示指定提交或标签及其相对第一父提交的差异
}
