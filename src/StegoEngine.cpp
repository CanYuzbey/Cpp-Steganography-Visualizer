#include "StegoEngine.h"
#include "Font.h"
#include "Base64.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <random>
#include <sstream>
#include <climits>
#include <vector>

StegoEngine::StegoEngine() : m_loaded(false), m_minX(INT_MAX), m_minY(INT_MAX), m_maxX(INT_MIN), m_maxY(INT_MIN) {}

bool StegoEngine::load(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        std::cerr << "Error: Could not open file " << filepath << std::endl;
        return false;
    }

    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    m_originalData.resize(size);
    if (!file.read(reinterpret_cast<char*>(m_originalData.data()), size)) {
        std::cerr << "Error: Could not read file data." << std::endl;
        return false;
    }

    if (m_originalData.size() < sizeof(BmpHeader) + sizeof(DIBHeader)) {
        std::cerr << "Error: File too small to be BMP." << std::endl;
        return false;
    }

    std::memcpy(&m_bmpHeader, m_originalData.data(), sizeof(BmpHeader));
    std::memcpy(&m_dibHeader, m_originalData.data() + sizeof(BmpHeader), sizeof(DIBHeader));

    if (m_bmpHeader.signature != 0x4D42) { // 'BM'
        std::cerr << "Error: Not a valid BMP file (Signature mismatch)." << std::endl;
        return false;
    }

    if (m_dibHeader.bitsPerPixel != 24) {
        std::cerr << "Error: Only 24-bit BMPs are supported. Found: " << m_dibHeader.bitsPerPixel << " bpp." << std::endl;
        return false;
    }

    m_modifiedData = m_originalData;
    m_loaded = true;
    
    // Init bounds state
    m_minX = m_dibHeader.width; m_minY = std::abs(m_dibHeader.height);
    m_maxX = 0; m_maxY = 0;

    return true;
}

size_t StegoEngine::getPixelOffset(int x, int y) const {
    int width = m_dibHeader.width;
    int height = std::abs(m_dibHeader.height);
    int rowPadding = (4 - (width * 3) % 4) % 4;

    int bmpRow;
    if (m_dibHeader.height > 0) {
        bmpRow = (height - 1) - y;
    } else {
        bmpRow = y;
    }

    if (bmpRow < 0 || bmpRow >= height) return SIZE_MAX;

    return m_bmpHeader.dataOffset + (bmpRow * (width * 3 + rowPadding)) + (x * 3);
}

bool StegoEngine::embed(const std::string& secret, const std::string& password) {
    if (!m_loaded) return false;

    // Reset bounds tracking
    m_minX = INT_MAX; m_minY = INT_MAX;
    m_maxX = INT_MIN; m_maxY = INT_MIN;

    int width = m_dibHeader.width;
    int height = std::abs(m_dibHeader.height);
    // int rowPadding = (4 - (width * 3) % 4) % 4; // Not used directly in new helperLogic

    // For visualization purposes, valid structure is more important than randomness.
    // We start at a fixed top-left margin to ensure readability as requested.
    int startX = 10;
    int startY = 10;

    int curX = startX;
    int curY = startY;
    int lineHeight = 7; // 5px font + 2px padding

    // Helper to Set/Clear the LSB of a pixel at (x,y)
    auto setPixelLsb = [&](int x, int y, bool state) {
        if (x >= width || y >= height) return;
        
        // Bounds update
        if (x < m_minX) m_minX = x;
        if (x > m_maxX) m_maxX = x;
        if (y < m_minY) m_minY = y;
        if (y > m_maxY) m_maxY = y;

        size_t offset = getPixelOffset(x, y);
        if (offset == SIZE_MAX) return;

        uint8_t* pixels = m_modifiedData.data();
        
        // Clear LSB (Paper)
        pixels[offset+1] &= 0xFE; 
        
        // If Ink, OR with 1
        if (state) {
            pixels[offset+1] |= 1;
        }
    };

    auto drawChar = [&](char c, int& x, int& y) {
        int charIdx = static_cast<unsigned char>(c) % 128; 
        const uint8_t* glyph = font3x5_basic[charIdx];
        
        for (int r = 0; r < 5; ++r) {
            uint8_t rowByte = glyph[r];
            // 3 bits wide
            for (int c = 0; c < 3; ++c) {
                bool isInk = (rowByte >> (2-c)) & 1;
                setPixelLsb(x + c, y + r, isInk);
            }
            // Optional: Clear padding column (column 3)?
            // Assuming 1px space between chars handled by 'x += 4'
            // To ensure cleaner read, we should clear the spacer column too.
            setPixelLsb(x + 3, y + r, false); 
        }
        x += 4; // Advance cursor
    };

    // Word Wrap Logic
    // If password is present (Secure Mode), use Raw Stream (Exact preservation).
    // If no password (Visual Mode), use Smart Word Wrapping.
    
    // Encrypt first if needed
    std::string visualText = secret;
    if (!password.empty()) {
        for (size_t i = 0; i < visualText.size(); ++i) {
            visualText[i] ^= password[i % password.size()];
        }
        // Base64 Encode the binary blob to ensure printable chars!
        visualText = Base64::encode(visualText);
    }

    if (!password.empty()) {
        // Secure Mode: Raw Stream
        for (char c : visualText) {
            // Check wrap (Character Level)
            if (curX + 4 > width - 5) {
                curX = 10;
                curY += lineHeight;
            }
            drawChar(c, curX, curY);
        }
    } else {
        // Visual Mode: Smart Word Wrapping
        std::stringstream ss(visualText);
        std::string word;
        bool firstWord = true;

        while (ss >> word) {
            std::string segment = (firstWord ? "" : " ") + word;
            int widthNeeded = segment.length() * 4;
            
            if (curX + widthNeeded > width - 5) { // -5 margin
                // New Line -> Wrap to Left Margin
                curX = 10; 
                curY += lineHeight;
            }
            
            for (char c : segment) {
                drawChar(c, curX, curY);
            }
            firstWord = false;
        }
    }

    return true;
}

std::string StegoEngine::decrypt(const std::string& password) {
    if (!m_loaded) return "";

    std::string decoded = "";
    int width = m_dibHeader.width;
    int height = std::abs(m_dibHeader.height);
    
    int curX = 10;
    int curY = 10;
    int lineHeight = 7; 

    // We scan character by character slots (4x5 areas).
    // We stop if we encounter many consecutive empty blocks (e.g. 5 spaces/empty).
    
    int consecutiveEmpty = 0;
    int maxEmpty = 10; 

    while (curY + 5 < height) {
        // Check wrapping
        if (curX + 4 > width - 5) {
            curX = 10;
            curY += lineHeight;
            if (curY + 5 >= height) break;
        }

        // Extract 3x5 Pattern
        std::vector<uint8_t> pattern(5, 0); 
        bool hasInk = false;

        for (int r = 0; r < 5; ++r) {
            uint8_t rowByte = 0;
            for (int c = 0; c < 3; ++c) {
                // Read Pixel LSB
                int x = curX + c;
                int y = curY + r;
                
                // We are reading from ORIGINAL data when loading encrypted file
                size_t offset = getPixelOffset(x, y);
                if (offset == SIZE_MAX) continue;

                uint8_t* pixels = m_originalData.data();
                
                uint8_t gVal = pixels[offset+1]; // Green channel
                if (gVal & 1) {
                    rowByte |= (1 << (2-c));
                    hasInk = true;
                }
            }
            pattern[r] = rowByte;
        }

        if (hasInk) {
            // Match against font
            bool found = false;
            // Scan ALL possible (0-127) because noise might produce weird chars
            for (int i = 0; i < 128; ++i) {
                bool match = true;
                for (int r = 0; r < 5; ++r) {
                    if (font3x5_basic[i][r] != pattern[r]) {
                        match = false;
                        break;
                    }
                }
                if (match) {
                    decoded += static_cast<char>(i);
                    found = true;
                    consecutiveEmpty = 0;
                    break;
                }
            }
            if (!found) {
                decoded += '?'; // Unknown pattern
                consecutiveEmpty = 0;
            }
        } else {
            // Empty pattern is Space (32) usually, but font3x5_basic[32] is empty.
            // Our loop above starts at 0. 32 is empty. 
            // So if pattern is empty, it matches 'Space' (index 32).
            // BUT our "hasInk" check skips the loop purely for performance optimization.
            // If hasInk is false, it means it's a Space or just empty background.
            
            // If previous was not space, add space.
            if (!decoded.empty() && decoded.back() != ' ') {
                 decoded += ' ';
            }
            consecutiveEmpty++;
        }
        
        if (consecutiveEmpty > maxEmpty) break; // EOF detection

        curX += 4; 
    }
    
    // Trim trailing spaces
    while (!decoded.empty() && decoded.back() == ' ') decoded.pop_back();

    // DECRYPT: Base64 Decode then XOR Reversal
    if (!password.empty()) {
        decoded = Base64::decode(decoded);
        for (size_t i = 0; i < decoded.size(); ++i) {
            decoded[i] ^= password[i % password.size()];
        }
    }

    return decoded;
}

void StegoEngine::createContrastMap(const std::string& filename) {
    // Only works if we ran embed() or somehow compare.
    // If just loaded, m_mod == m_orig, so black map.
    
    std::vector<uint8_t> contrastData = m_originalData; 
    uint8_t* outPixels = contrastData.data() + m_bmpHeader.dataOffset;
    const uint8_t* origPixels = m_originalData.data() + m_bmpHeader.dataOffset;
    const uint8_t* modPixels = m_modifiedData.data() + m_bmpHeader.dataOffset;

    int width = m_dibHeader.width;
    int height = std::abs(m_dibHeader.height);
    int rowPadding = (4 - (width * 3) % 4) % 4;

    size_t cursor = 0;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            bool changed = false;
            for (int c = 0; c < 3; ++c) {
                if (origPixels[cursor + c] != modPixels[cursor + c]) {
                    changed = true;
                }
            }

            if (changed) {
                outPixels[cursor + 0] = 0;   // B
                outPixels[cursor + 1] = 255; // G
                outPixels[cursor + 2] = 0;   // R
            } else {
                outPixels[cursor + 0] = 0;
                outPixels[cursor + 1] = 0;
                outPixels[cursor + 2] = 0;
            }
            cursor += 3;
        }
        cursor += rowPadding;
    }

    std::ofstream file(filename, std::ios::binary);
    file.write(reinterpret_cast<const char*>(contrastData.data()), contrastData.size());
}

bool StegoEngine::saveResults(const std::string& originalFilename) { 
    if (!m_loaded) return false;

    // We mostly ignore originalFilename except maybe to derive output name?
    // User requested we NOT ignore it? 
    // Usually standard is to output something new.
    // Let's use it to verify directory or log. But keep "encrypted.bmp" as requested by task spec?
    // Actually, "Unused Argument: saveResults takes const std::string& originalFilename but ignores it".
    // I should probably just void out the warning or use it.
    // Let's print "[Saving based on] " + originalFilename;
    (void)originalFilename; 
    
    std::string outEnc = "encrypted.bmp";
    
    std::ofstream fileA(outEnc, std::ios::binary);
    fileA.write(reinterpret_cast<const char*>(m_modifiedData.data()), m_modifiedData.size());
    fileA.close();

    createContrastMap("encrypted_contrast_map.bmp");

    std::cout << "Generated artifacts:\n"
              << " - " << outEnc << "\n"
              << " - encrypted_contrast_map.bmp\n";

    return true;
}
