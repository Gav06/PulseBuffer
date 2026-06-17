#pragma once

#include <fstream>
#include <stdint.h>


#define WAV_HEADER_SIZE 44

// although a header is 44 bytes, this struct
// should only contain the data we care about
struct WavHeader {
    uint32_t fileSize;
    uint16_t numChannels;
    uint32_t sampleRate;
    uint32_t dataSize;
    uint16_t bitsPerSample;
    
};

WavHeader processWavHeader(std::ifstream& fileStream, bool debugPrint);

void processWavSamples(std::ifstream& fileStream, WavHeader header, bool debugPrint);
