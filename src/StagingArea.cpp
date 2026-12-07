#include "StagingArea.h"
#include <fstream>
#include <sstream>

StagingArea StagingArea::load(const std::string& indexPath) {
    StagingArea area;
    std::ifstream in(indexPath);
    if (!in.is_open()) {
        return area;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream iss(line);//把刚读出来的这一行字符串包装成一个“输入流” iss。这样做的好处是，后面可以用 >> 按空格自动切分单词
        char type;
        std::string file;
        iss >> type >> file;
        if (type == 'A') {
            std::string blobId;
            iss >> blobId;
            area.addition[file] = blobId;
        } else if (type == 'R') {
            area.removal.insert(file);
        }
    }
    return area;
}

void StagingArea::save(const std::string& indexPath) const {
    std::ofstream out(indexPath, std::ios::trunc); //std::ios::trunc 先把文件里原来的旧内容清空，再从头写
    for (const auto& [file, blobId] : addition) {
        out << "A " << file << " " << blobId << "\n";//写进out对应的文件里
    }
    for (const auto& file : removal) {
        out << "R " << file << "\n";
    }
}