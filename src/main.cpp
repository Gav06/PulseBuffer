#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>
#include <memory>
#include <vector>
#include <cstring>

#include "wav.h"

int main(int argc, char** argv) {

    // let's start by being able to open a WAV file.
    if (argc < 2) {
        std::cerr << "Please specify a .wav file to target.\n";
        return 1;
    }

    std::string targetFile = std::string(argv[1]);
    if (!targetFile.ends_with(".wav")) {
        std::cerr << "Target file MUST be .wav format\n";
        return 1;
    }
    
    if (!std::filesystem::exists(targetFile)) {
        std::cerr << "Target file does not exist.\n";
        return 1;
    }

    std::cout << "Target file: " << targetFile << "\n";

    auto filePtr = std::make_unique<std::ifstream>(targetFile, std::ios::binary);

    if (!filePtr->is_open()) {
        std::cerr << "Failed to open target file.\n";
        return 1;
    }

    auto header = processWavHeader(*filePtr, true);
    processWavSamples(*filePtr, header, true);

    return 0;
}
