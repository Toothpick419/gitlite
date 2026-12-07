#include "../include/Commit.h"
#include "../include/Utils.h"
#include<sstream>

// 建议类 Commit 的实现文件，可按需使用或删除。
Commit::Commit(const std::string& message,
               std::time_t timestamp,
               const std::vector<std::string>& parents,
               const std::map<std::string, std::string>& blobs)
    : message(message), timestamp(timestamp), parents(parents), blobs(blobs) {
      this->id = Utils::sha1("commit\n" + serialize()); // 2. 调用 serialize() 拿到序列化字符串，

}

std::string Commit::serialize() const {
    std::ostringstream oss;
    // 按固定顺序往 oss 里写：
    oss << timestamp << '\n' << parents.size() << '\n'; 
    for(const auto& parent : parents){
        oss << parent <<'\n';
    }
    oss << blobs.size() << '\n'; 
    for (const auto& [filename, blobId] : blobs){
        oss << filename << '\n' << blobId << '\n';
    }
    oss << message;
    return oss.str();
}

Commit Commit::deserialize(const std::string& data) {
    std::istringstream iss(data);
    std::string line;
    Commit c;
    std::getline(iss, line);
    c.timestamp = std::stoll(line); //string to long long
    std::getline(iss, line);                  
    size_t parentCount = std::stoull(line);   
    while (parentCount--) {
        std::getline(iss, line);
        c.parents.push_back(line);
    }

    std::getline(iss, line);                  
    size_t blobCount = std::stoull(line);
    while (blobCount--) {
    std::string filename, blobId;
    std::getline(iss, filename);  
    std::getline(iss, blobId);  
    c.blobs[filename] = blobId;   
    }

    std::ostringstream msgStream;
    msgStream << iss.rdbuf();      
    c.message = msgStream.str();
    
    c.id = Utils::sha1("commit\n" + data);

    return c;
}
void Commit::save() const {
    std::string dir = Utils::join(".gitlite", "objects", "commits");
    Utils::createDirectories(dir);
    std::string filePath = Utils::join(dir, id);
    Utils::writeContents(filePath, serialize());
}

Commit Commit::load(const std::string& id) {
    std::string dir = Utils::join(".gitlite", "objects", "commits");
    std::string filePath = Utils::join(dir, id);
    std::string data = Utils::readContentsAsString(filePath);
    return deserialize(data);
}