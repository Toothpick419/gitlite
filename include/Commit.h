#ifndef COMMIT_H
#define COMMIT_H

// 建议类：抽象一次提交（消息、时间戳、父提交、文件快照），可自由设计或删除。
// tag 是指向提交的仓库引用，不属于 Commit 对象自身。

#include <string>
#include <vector>
#include <map>
#include <ctime>

class Commit {
private:
    std::string id;                            // 40 位 SHA-1 哈希值
    std::string message;                       // 提交信息
    std::time_t timestamp;                     // Unix 时间戳（初始提交为 0）
    std::vector<std::string> parents;          // 父提交 ID（0、1 或 2 个）
    std::map<std::string, std::string> blobs;  // 文件名 -> Blob SHA-1（必须用 map 保证顺序）

public:
    // 默认构造函数：给 deserialize/load 创建空对象用
    Commit() = default;//保留

    // 正常创建新提交时的构造函数（内部会自动计算 id）
    Commit(const std::string& message,
           std::time_t timestamp,
           const std::vector<std::string>& parents,
           const std::map<std::string, std::string>& blobs);

    // Getter：加 const 既保证不修改对象，又避免字符串/map 被无谓拷贝
    const std::string& getId() const { return id; }
    const std::string& getMessage() const { return message; }
    std::time_t getTimestamp() const { return timestamp; }
    const std::vector<std::string>& getParents() const { return parents; }
    const std::map<std::string, std::string>& getBlobs() const { return blobs; }

    // 序列化：把当前 Commit 对象转成字符串
    std::string serialize() const;

    // 反序列化 & 读盘：加 static 是因为调用时还没有 Commit 对象，
    // 可以直接用 Commit::load(id) 凭空造出一个 Commit 返回
    static Commit deserialize(const std::string& data);
    void save() const;
    static Commit load(const std::string& id);
};

#endif // COMMIT_H

