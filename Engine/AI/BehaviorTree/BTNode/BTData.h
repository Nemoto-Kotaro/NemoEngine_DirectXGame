#pragma once
#include <string>


class BTData {
    std::string filePath_;

public:
    void SetFilePath(const std::string& path) { filePath_ = path; }
    const std::string& GetFilePath() const { return filePath_; }
};