#ifndef ARG_PARSER_H
#define ARG_PARSER_H

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <iostream>

class ArgParser {
public:
    struct Options {
        std::string inputFile;
        std::string message;
        std::string password;
        bool help = false;
        bool decrypt = false;
        bool valid = false;
        bool legacyUsed = false;
    };

    static Options parse(int argc, char* argv[]) {
        Options opts;
        std::vector<std::string> args;
        for (int i = 1; i < argc; ++i) {
            args.emplace_back(argv[i]);
        }

        // Quick check for help
        if (args.empty() || hasFlag(args, "--help") || hasFlag(args, "-h")) {
            opts.help = true;
            return opts;
        }

        // Check for flags
        if (hasFlag(args, "--decrypt") || hasFlag(args, "-d")) {
            opts.decrypt = true;
        }

        opts.inputFile = getVal(args, "--input");
        if (opts.inputFile.empty()) opts.inputFile = getVal(args, "-i");

        opts.message = getVal(args, "--message");
        if (opts.message.empty()) opts.message = getVal(args, "-m");

        opts.password = getVal(args, "--password");
        if (opts.password.empty()) opts.password = getVal(args, "-p");

        // If flags are present, validate them
        if (!opts.inputFile.empty() || opts.decrypt || !opts.message.empty()) {
            if (opts.inputFile.empty()) {
                std::cerr << "Error: Missing input file. Use --input <path>\n";
                return opts;
            }
            // Message is required ONLY if NOT decrypting
            if (!opts.decrypt && opts.message.empty()) {
                std::cerr << "Error: Missing message. Use --message \"<text>\"\n";
                return opts;
            }
            opts.valid = true;
            return opts;
        }

        // Fallback: Legacy Positional Arguments
        // Usage: ./tool <input> <message>
        if (args.size() >= 2) {
            // Check if looks like a flag
            if (args[0][0] == '-') {
                std::cerr << "Error: Invalid flags usage. Use --help for details.\n";
                return opts;
            }
            opts.inputFile = args[0];
            opts.message = args[1]; // And potentially combine remainder?
            // Actually, message might have spaces and be split by shell if not quoted, 
            // but standard argv handles quoted strings as single arg.
            // If user forgot quotes, message is split. We only take arg 2.
            
            opts.valid = true;
            opts.legacyUsed = true;
            return opts;
        }

        return opts;
    }

    static void printUsage(const char* progName) {
        std::cout << "Steganography Visualizer\n";
        std::cout << "Usage:\n";
        std::cout << "  " << progName << " --input <file> --message \"<text>\"\n";
        std::cout << "  " << progName << " -i <file> -m \"<text>\"\n";
        std::cout << "  " << progName << " --decrypt --input <file>\n";
        std::cout << "\nLegacy Usage:\n";
        std::cout << "  " << progName << " <file> \"<text>\"\n";
        std::cout << "\nOptions:\n";
        std::cout << "  -i, --input    Path to 24-bit BMP image\n";
        std::cout << "  -m, --message  Text to hide (surround with quotes)\n";
        std::cout << "  -d, --decrypt  Read hidden message from image\n";
        std::cout << "  -p, --password Scramble the message with XOR (optional, not secure)\n";
        std::cout << "  -h, --help     Show this help message\n";
    }

private:
    static bool hasFlag(const std::vector<std::string>& args, const std::string& flag) {
        return std::find(args.begin(), args.end(), flag) != args.end();
    }

    static std::string getVal(const std::vector<std::string>& args, const std::string& flag) {
        auto it = std::find(args.begin(), args.end(), flag);
        if (it != args.end() && ++it != args.end()) {
            return *it;
        }
        return "";
    }
};

#endif // ARG_PARSER_H
