#include <iostream>
#include <string>
#include <filesystem>
#include "StegoEngine.h"
#include "ArgParser.h"

int main(int argc, char* argv[]) {
    ArgParser::Options opts = ArgParser::parse(argc, argv);

    if (opts.help || !opts.valid) {
        ArgParser::printUsage(argv[0]);
        return opts.help ? 0 : 1;
    }

    if (opts.legacyUsed) {
        std::cout << "[Info] Using Legacy Input Mode (Positional Arguments). Consider using flags (-i, -m) for safety.\n";
    } else {
        std::cout << "[Info] Mode: " << "Visual Steganography" << "\n";
        std::cout << "[Info] Input: " << opts.inputFile << "\n";
        std::cout << "[Info] Message Length: " << opts.message.length() << " chars\n";
    }

    // Validation
    if (!std::filesystem::exists(opts.inputFile)) {
        std::cerr << "Error: File not found: " << opts.inputFile << std::endl;
        return 1;
    }

    StegoEngine engine;
    
    std::cout << "Reading " << opts.inputFile << "..." << std::endl;
    if (!engine.load(opts.inputFile)) {
        std::cerr << "Failed to load image." << std::endl;
        return 1;
    }

    if (opts.decrypt) {
        std::cout << "Decrypting..." << std::endl;
        if (!opts.password.empty()) std::cout << "Using Password: " << std::string(opts.password.length(), '*') << std::endl;
        
        std::string secret = engine.decrypt(opts.password);
        
        std::cout << "\n========================================\n";
        std::cout << "HIDDEN MESSAGE FOUND:\n";
        std::cout << secret << "\n";
        std::cout << "========================================\n\n";
        return 0;
    }

    std::cout << "Embedding " << opts.message.length() << " chars..." << std::endl;
    if (!opts.password.empty()) std::cout << "Encryption Enabled (XOR)." << std::endl;
    
    if (!engine.embed(opts.message, opts.password)) {
        std::cerr << "Failed to embed secret." << std::endl;
        return 1;
    }

    std::cout << "Saving results..." << std::endl;
    if (!engine.saveResults(opts.inputFile)) { // Filename arg is mostly unused by saveResults logic now but we keep interface
        std::cerr << "Failed to save results." << std::endl;
        return 1;
    }

    std::cout << "Done!" << std::endl;
    return 0;
}
