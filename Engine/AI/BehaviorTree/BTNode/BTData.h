#pragma once
#include <string>


namespace NemoEngine {

class BTData {
    std::string filePath_;

public:
    void SetFilePath(const std::string& path) { filePath_ = path; }
    const std::string& GetFilePath() const { return filePath_; }
};

} // namespace NemoEngine