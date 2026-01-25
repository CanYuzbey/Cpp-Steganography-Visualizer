#ifndef STEGO_ENGINE_H
#define STEGO_ENGINE_H

#include <string>
#include <vector>
#include <filesystem>
#include "BmpStructures.h"

class StegoEngine {
public:
    StegoEngine();
    ~StegoEngine() = default;

    bool load(const std::string& filepath);
    bool embed(const std::string& secret, const std::string& password = "");
    std::string decrypt(const std::string& password = "");
    bool saveResults(const std::string& originalFilename);

private:
    std::vector<uint8_t> m_originalData;
    std::vector<uint8_t> m_modifiedData;
    BmpHeader m_bmpHeader;
    DIBHeader m_dibHeader;
    bool m_loaded;

    void createContrastMap(const std::string& filename);
    
    // Bounding box of modified area
    int m_minX, m_minY, m_maxX, m_maxY;

    // Helper to get pixel index in the raw data vector
    size_t getPixelOffset(int x, int y) const;
};

#endif // STEGO_ENGINE_H
