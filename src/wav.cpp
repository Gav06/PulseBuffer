#include "wav.h"

#include <cstring>
#include <vector>
#include <iostream>
#include <stdexcept>

WavHeader processWavHeader(std::ifstream& fileStream, bool debugPrint) {
    std::cout << "Processing header...\n";

    // jump to start of file
    fileStream.seekg(0);

    // init constructor on stack
    auto header = WavHeader();

    std::streamsize bufSize = WAV_HEADER_SIZE;
    std::vector<char> buffer(bufSize);

    // validate if file is actual WAV/RIFF file
    char validationBuffer[12];
    if (!fileStream.read(validationBuffer, 12)) {
        throw std::ios_base::failure("Failed to read magic file numbers");
    }

    if (std::string_view(validationBuffer, 4) != "RIFF" 
        || std::string_view(validationBuffer + 8, 4) != "WAVE") {
        throw std::runtime_error("Invalid file format: Not a known WAVE/RIFF file");
    }

    std::memcpy(&header.fileSize, &validationBuffer[4], sizeof(uint32_t));

    // scan chunks sequentially
    char chunkId[4];
    uint32_t chunkSize;
    bool fmtFound = false;
    bool dataFound = false;

    while (fileStream.read(chunkId, 4) 
        && fileStream.read(reinterpret_cast<char*>(&chunkSize), 4)) {
        std::string_view id(chunkId, 4);

        if (id == "fmt ") {
            // read chunksize bytes for fmt data
            std::vector<char> fmtBuffer(chunkSize);
            fileStream.read(fmtBuffer.data(), chunkSize);

            // AudioFormat would be at offset 0 of fmt data
            uint16_t audioFormat;
            std::memcpy(&audioFormat, &fmtBuffer[0], sizeof(uint16_t));
            if (audioFormat != 1) { // 1 = PCM uncompressed
                throw std::runtime_error("Unsupported WAV format: Only uncompressed PCM is supported");
            }

            std::memcpy(&header.numChannels, &fmtBuffer[2], sizeof(uint16_t));
            std::memcpy(&header.sampleRate, &fmtBuffer[4], sizeof(uint32_t));
            std::memcpy(&header.bitsPerSample, &fmtBuffer[14], sizeof(uint16_t));

            fmtFound = true;
        } else if (id == "data") {
            header.dataSize = chunkSize;
            dataFound = true;
            break;
        } else {
            // skip unknown chunks safely
            fileStream.seekg(chunkSize, std::ios::cur);
        }
    }


    if (!fmtFound || !dataFound) {
        throw std::runtime_error("Missing essential WAV chunks (fmt or data missing)");
    }

    // structure size & sample calculations
    uint16_t bytesPerSample = header.bitsPerSample / 8;

    if (bytesPerSample == 0 || header.numChannels == 0) {
        throw std::runtime_error("Invalid audio properties calculated from header");
    }

    uint32_t totalSamples = header.dataSize / bytesPerSample;
    uint32_t samplesPerChannel = totalSamples / header.numChannels;

    if (debugPrint) {
        std::cout << "File size (bytes): " << header.fileSize << "\n";
        std::cout << "Number of channels: " << header.numChannels << "\n";
        std::cout << "Sample rate (hz): " << header.sampleRate << "\n";
        std::cout << "Bits per sample: " << header.bitsPerSample << "\n";
        std::cout << "Data size (bytes): " << header.dataSize << "\n";
        std::cout << "Total Samples (interleaved): " << totalSamples << "\n";
        std::cout << "Samples per channel: " << samplesPerChannel << "\n"; 
    }
    
    return header;
}

void processWavSamples(std::ifstream& fileStream, WavHeader header, bool debugPrint) {
    uint16_t bytesPerSample = header.bitsPerSample / 8;
    uint32_t totalSamples = header.dataSize / bytesPerSample;

    if (debugPrint) {
        std::cout << "Allocating heap buffer for " << totalSamples << " samples...\n";
    }

    // process 16 bit audio
    if (header.bitsPerSample == 16) {
        std::vector<int16_t> audioBuffer16(totalSamples);

        // read ALL raw data into vector in 1 block
        fileStream.read(reinterpret_cast<char*>(audioBuffer16.data()), header.dataSize);
        if (debugPrint) {
            std::cout << "Sucessfully read " << fileStream.gcount() << " bytes of audio data.\n";

            std::cout << "First 10 audio samples: \n";
            for (size_t i = 0; i < std::min<size_t>(10, audioBuffer16.size()); ++i) {
                std::cout << "Sample [" << i << "] " << audioBuffer16[i] << "\n"; 
            }
        }

    } else if (header.bitsPerSample == 8) {
        // process 8-bit audio
        std::vector<uint8_t> audioBuffer8(totalSamples);

        fileStream.read(reinterpret_cast<char*>(audioBuffer8.data()), header.dataSize);
        if (debugPrint) {
            std::cout << "Sucessfully read " << fileStream.gcount() << " bytes of audio data.\n";

            // std::cout << "First 10 audio samples: \n";
            // for (size_t i = 0; i < std::min<size_t>(10, audioBuffer8.size()); ++i) {
            //     std::cout << "Sample [" << i << "] " << (static_cast<int>(audioBuffer8[i]) - 128) << "\n"; 
            // }

            std::vector<float> normalizedSamples(totalSamples);

            float peak = -1.0f;
            float min = 1.0f;
            for (size_t i = 0; i < totalSamples; ++i) {
                float centered = static_cast<float>(audioBuffer8[i] - 128.0f);
                normalizedSamples[i] = centered / 128.0f;
                peak = std::max(peak, normalizedSamples[i]);
                min = std::min(min, normalizedSamples[i]);
            }

            std::cout << "Peak/Min " << peak << " " << min << "\n";
        }

    } else if (header.bitsPerSample == 24) {
        // TODO: implement 24 bit audio (tricky because we don't have 24 bit wide ints)
    } else {
        throw std::runtime_error("Unsupported bit depth");
    }
}
