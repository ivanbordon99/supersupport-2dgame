#include "MapEngine.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>

#if defined(__has_include) && !defined(PIXEL_DESK_NO_ZLIB)
#if __has_include(<zlib.h>)
#include <zlib.h>
#define PIXEL_DESK_HAS_ZLIB 1
#endif
#endif

#ifndef PIXEL_DESK_HAS_ZLIB
#include <span>
#endif

namespace PixelDesk {

namespace {

constexpr std::array<std::uint8_t, 8> kPngSignature = {
    137U, 80U, 78U, 71U, 13U, 10U, 26U, 10U
};

[[nodiscard]] std::uint32_t ReadBigEndianU32(const std::uint8_t* bytePtr) noexcept {
    return (static_cast<std::uint32_t>(bytePtr[0]) << 24U) |
           (static_cast<std::uint32_t>(bytePtr[1]) << 16U) |
           (static_cast<std::uint32_t>(bytePtr[2]) << 8U) |
           static_cast<std::uint32_t>(bytePtr[3]);
}

[[nodiscard]] std::uint8_t PaethPredictor(const int leftVal,
                                          const int upVal,
                                          const int upLeftVal) noexcept {
    const int baseEstimate = leftVal + upVal - upLeftVal;
    const int distLeft = std::abs(baseEstimate - leftVal);
    const int distUp = std::abs(baseEstimate - upVal);
    const int distUpLeft = std::abs(baseEstimate - upLeftVal);
    if (distLeft <= distUp && distLeft <= distUpLeft) {
        return static_cast<std::uint8_t>(leftVal);
    }
    if (distUp <= distUpLeft) {
        return static_cast<std::uint8_t>(upVal);
    }
    return static_cast<std::uint8_t>(upLeftVal);
}

#ifndef PIXEL_DESK_HAS_ZLIB
// EN: Minimal self-contained RFC 1950 + RFC 1951 (zlib/DEFLATE) decompressor for Windows builds without zlib
// ES: Descompresor RFC 1950 + RFC 1951 (zlib/DEFLATE) autocontenido para compilar en Windows sin zlib
struct BitReaderState {
    const std::uint8_t* sourceBytes{nullptr};
    std::size_t totalBytes{0};
    std::size_t byteCursor{0};
    std::uint32_t bitBuffer{0};
    int bitCount{0};

    [[nodiscard]] bool EnsureBits(const int neededBits) noexcept {
        while (bitCount < neededBits) {
            if (byteCursor >= totalBytes) {
                return false;
            }
            bitBuffer |= static_cast<std::uint32_t>(sourceBytes[byteCursor++]) << bitCount;
            bitCount += 8;
        }
        return true;
    }

    [[nodiscard]] bool ReadBits(const int bitLength, std::uint32_t& outValue) noexcept {
        if (bitLength == 0) {
            outValue = 0;
            return true;
        }
        if (!EnsureBits(bitLength)) {
            return false;
        }
        outValue = bitBuffer & ((1U << bitLength) - 1U);
        bitBuffer >>= bitLength;
        bitCount -= bitLength;
        return true;
    }

    void AlignToByte() noexcept {
        const int discardBits = bitCount & 7;
        bitBuffer >>= discardBits;
        bitCount -= discardBits;
    }
};

struct HuffmanTreeTable {
    static constexpr int kMaxCodeBits = 15;
    static constexpr int kMaxSymbols = 288;
    std::array<int, kMaxCodeBits + 1> lengthCounts{};
    std::array<int, kMaxSymbols> sortedSymbols{};

    [[nodiscard]] bool Build(std::span<const int> codeLengths) noexcept {
        lengthCounts.fill(0);
        for (const int codeLen : codeLengths) {
            if (codeLen < 0 || codeLen > kMaxCodeBits) {
                return false;
            }
            if (codeLen > 0) {
                ++lengthCounts[static_cast<std::size_t>(codeLen)];
            }
        }
        std::array<int, kMaxCodeBits + 1> nextOffsets{};
        int runningOffset = 0;
        for (int bitLen = 1; bitLen <= kMaxCodeBits; ++bitLen) {
            nextOffsets[static_cast<std::size_t>(bitLen)] = runningOffset;
            runningOffset += lengthCounts[static_cast<std::size_t>(bitLen)];
        }
        for (std::size_t symIdx = 0; symIdx < codeLengths.size(); ++symIdx) {
            const int codeLen = codeLengths[symIdx];
            if (codeLen > 0) {
                const int slotIdx = nextOffsets[static_cast<std::size_t>(codeLen)]++;
                sortedSymbols[static_cast<std::size_t>(slotIdx)] = static_cast<int>(symIdx);
            }
        }
        return true;
    }

    [[nodiscard]] bool DecodeSymbol(BitReaderState& bitReader, int& outSymbol) const noexcept {
        int codeValue = 0;
        int firstCode = 0;
        int symbolIndex = 0;
        for (int bitLen = 1; bitLen <= kMaxCodeBits; ++bitLen) {
            std::uint32_t singleBit = 0;
            if (!bitReader.ReadBits(1, singleBit)) {
                return false;
            }
            codeValue |= static_cast<int>(singleBit);
            const int countAtLen = lengthCounts[static_cast<std::size_t>(bitLen)];
            if (codeValue - countAtLen < firstCode) {
                outSymbol = sortedSymbols[static_cast<std::size_t>(symbolIndex + (codeValue - firstCode))];
                return true;
            }
            symbolIndex += countAtLen;
            firstCode += countAtLen;
            firstCode <<= 1;
            codeValue <<= 1;
        }
        return false;
    }
};

[[nodiscard]] bool DecodeHuffmanBlock(BitReaderState& bitReader,
                                      const HuffmanTreeTable& litLenTree,
                                      const HuffmanTreeTable& distTree,
                                      std::vector<std::uint8_t>& outputBytes) {
    static constexpr std::array<int, 29> kLengthBases = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
    };
    static constexpr std::array<int, 29> kLengthExtraBits = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
    };
    static constexpr std::array<int, 30> kDistBases = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
    };
    static constexpr std::array<int, 30> kDistExtraBits = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
    };

    while (true) {
        int decodedSym = 0;
        if (!litLenTree.DecodeSymbol(bitReader, decodedSym)) {
            return false;
        }
        if (decodedSym < 256) {
            outputBytes.push_back(static_cast<std::uint8_t>(decodedSym));
        } else if (decodedSym == 256) {
            return true;
        } else {
            const int lenIndex = decodedSym - 257;
            if (lenIndex < 0 || lenIndex >= 29) {
                return false;
            }
            std::uint32_t extraVal = 0;
            if (!bitReader.ReadBits(kLengthExtraBits[static_cast<std::size_t>(lenIndex)], extraVal)) {
                return false;
            }
            const std::size_t matchLength = static_cast<std::size_t>(
                kLengthBases[static_cast<std::size_t>(lenIndex)] + static_cast<int>(extraVal));

            int distSym = 0;
            if (!distTree.DecodeSymbol(bitReader, distSym) || distSym < 0 || distSym >= 30) {
                return false;
            }
            std::uint32_t distExtra = 0;
            if (!bitReader.ReadBits(kDistExtraBits[static_cast<std::size_t>(distSym)], distExtra)) {
                return false;
            }
            const std::size_t matchDistance = static_cast<std::size_t>(
                kDistBases[static_cast<std::size_t>(distSym)] + static_cast<int>(distExtra));
            if (matchDistance == 0 || matchDistance > outputBytes.size()) {
                return false;
            }
            for (std::size_t copyIdx = 0; copyIdx < matchLength; ++copyIdx) {
                const std::uint8_t prevByte = outputBytes[outputBytes.size() - matchDistance];
                outputBytes.push_back(prevByte);
            }
        }
    }
}

[[nodiscard]] bool DecompressZlibFallback(const std::vector<std::uint8_t>& compressedBytes,
                                          const std::size_t expectedSize,
                                          std::vector<std::uint8_t>& outBytes) {
    if (compressedBytes.size() < 6U) {
        return false;
    }
    const std::uint8_t cmfByte = compressedBytes[0];
    const std::uint8_t flgByte = compressedBytes[1];
    if ((cmfByte & 0x0FU) != 8U || ((static_cast<std::uint16_t>(cmfByte) << 8U | flgByte) % 31U) != 0U) {
        return false;
    }
    std::size_t streamStart = 2U;
    if ((flgByte & 0x20U) != 0U) {
        streamStart += 4U;
    }
    if (streamStart >= compressedBytes.size()) {
        return false;
    }

    BitReaderState bitReader{compressedBytes.data() + streamStart, compressedBytes.size() - streamStart};
    outBytes.clear();
    outBytes.reserve(expectedSize);

    std::uint32_t isFinalBlock = 0;
    do {
        std::uint32_t blockType = 0;
        if (!bitReader.ReadBits(1, isFinalBlock) || !bitReader.ReadBits(2, blockType)) {
            return false;
        }
        if (blockType == 0U) {
            bitReader.AlignToByte();
            if (bitReader.byteCursor + 4U > bitReader.totalBytes) {
                return false;
            }
            const std::uint16_t blockLen = static_cast<std::uint16_t>(bitReader.sourceBytes[bitReader.byteCursor]) |
                                           (static_cast<std::uint16_t>(bitReader.sourceBytes[bitReader.byteCursor + 1U]) << 8U);
            bitReader.byteCursor += 4U;
            if (bitReader.byteCursor + blockLen > bitReader.totalBytes) {
                return false;
            }
            outBytes.insert(outBytes.end(),
                            bitReader.sourceBytes + bitReader.byteCursor,
                            bitReader.sourceBytes + bitReader.byteCursor + blockLen);
            bitReader.byteCursor += blockLen;
        } else if (blockType == 1U || blockType == 2U) {
            HuffmanTreeTable litLenTree{};
            HuffmanTreeTable distTree{};
            if (blockType == 1U) {
                std::array<int, 288> fixedLitLengths{};
                for (int idx = 0; idx <= 143; ++idx) { fixedLitLengths[static_cast<std::size_t>(idx)] = 8; }
                for (int idx = 144; idx <= 255; ++idx) { fixedLitLengths[static_cast<std::size_t>(idx)] = 9; }
                for (int idx = 256; idx <= 279; ++idx) { fixedLitLengths[static_cast<std::size_t>(idx)] = 7; }
                for (int idx = 280; idx <= 287; ++idx) { fixedLitLengths[static_cast<std::size_t>(idx)] = 8; }
                std::array<int, 32> fixedDistLengths{};
                fixedDistLengths.fill(5);
                if (!litLenTree.Build(fixedLitLengths) || !distTree.Build(fixedDistLengths)) {
                    return false;
                }
            } else {
                static constexpr std::array<int, 19> kCodeLenOrder = {
                    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
                };
                std::uint32_t numLitCodes = 0;
                std::uint32_t numDistCodes = 0;
                std::uint32_t numLenCodes = 0;
                if (!bitReader.ReadBits(5, numLitCodes) ||
                    !bitReader.ReadBits(5, numDistCodes) ||
                    !bitReader.ReadBits(4, numLenCodes)) {
                    return false;
                }
                const int hlitCount = static_cast<int>(numLitCodes) + 257;
                const int hdistCount = static_cast<int>(numDistCodes) + 1;
                const int hclenCount = static_cast<int>(numLenCodes) + 4;
                if (hlitCount > 286 || hdistCount > 30) {
                    return false;
                }
                std::array<int, 19> codeLenAlphabet{};
                for (int idx = 0; idx < hclenCount; ++idx) {
                    std::uint32_t val = 0;
                    if (!bitReader.ReadBits(3, val)) {
                        return false;
                    }
                    codeLenAlphabet[static_cast<std::size_t>(kCodeLenOrder[static_cast<std::size_t>(idx)])] =
                        static_cast<int>(val);
                }
                HuffmanTreeTable codeLenTree{};
                if (!codeLenTree.Build(codeLenAlphabet)) {
                    return false;
                }
                std::vector<int> combinedLengths(static_cast<std::size_t>(hlitCount + hdistCount), 0);
                int lengthCursor = 0;
                while (lengthCursor < hlitCount + hdistCount) {
                    int symVal = 0;
                    if (!codeLenTree.DecodeSymbol(bitReader, symVal)) {
                        return false;
                    }
                    if (symVal < 16) {
                        combinedLengths[static_cast<std::size_t>(lengthCursor++)] = symVal;
                    } else {
                        int repeatLen = 0;
                        int repeatVal = 0;
                        std::uint32_t extraBits = 0;
                        if (symVal == 16) {
                            if (lengthCursor == 0 || !bitReader.ReadBits(2, extraBits)) {
                                return false;
                            }
                            repeatVal = combinedLengths[static_cast<std::size_t>(lengthCursor - 1)];
                            repeatLen = 3 + static_cast<int>(extraBits);
                        } else if (symVal == 17) {
                            if (!bitReader.ReadBits(3, extraBits)) {
                                return false;
                            }
                            repeatLen = 3 + static_cast<int>(extraBits);
                        } else {
                            if (!bitReader.ReadBits(7, extraBits)) {
                                return false;
                            }
                            repeatLen = 11 + static_cast<int>(extraBits);
                        }
                        if (lengthCursor + repeatLen > hlitCount + hdistCount) {
                            return false;
                        }
                        for (int repIdx = 0; repIdx < repeatLen; ++repIdx) {
                            combinedLengths[static_cast<std::size_t>(lengthCursor++)] = repeatVal;
                        }
                    }
                }
                if (!litLenTree.Build(std::span<const int>(combinedLengths.data(), static_cast<std::size_t>(hlitCount))) ||
                    !distTree.Build(std::span<const int>(combinedLengths.data() + hlitCount, static_cast<std::size_t>(hdistCount)))) {
                    return false;
                }
            }
            if (!DecodeHuffmanBlock(bitReader, litLenTree, distTree, outBytes)) {
                return false;
            }
        } else {
            return false;
        }
    } while (isFinalBlock == 0U);

    return outBytes.size() == expectedSize;
}
#endif

[[nodiscard]] bool DecompressZlibBuffer(const std::vector<std::uint8_t>& compressedBytes,
                                        const std::size_t expectedSize,
                                        std::vector<std::uint8_t>& outBytes) {
#ifdef PIXEL_DESK_HAS_ZLIB
    outBytes.resize(expectedSize);
    uLongf destLen = static_cast<uLongf>(expectedSize);
    return uncompress(outBytes.data(), &destLen, compressedBytes.data(),
                      static_cast<uLong>(compressedBytes.size())) == Z_OK &&
           destLen == expectedSize;
#else
    return DecompressZlibFallback(compressedBytes, expectedSize, outBytes);
#endif
}

// EN: Decode uncompressed/zlib-compressed 8-bit PNG into tight RGBA8 pixel buffer
// ES: Decodifica un PNG de 8 bits comprimido con zlib a un buffer compacto RGBA8
[[nodiscard]] bool DecodePngToRgba(std::string_view filePath,
                                   int& outWidth,
                                   int& outHeight,
                                   std::vector<std::uint8_t>& outRgba) {
    std::ifstream inputFile(std::string(filePath), std::ios::binary | std::ios::ate);
    if (!inputFile.is_open()) {
        return false;
    }
    const std::streamsize fileSize = inputFile.tellg();
    if (fileSize < 33) {
        return false;
    }
    inputFile.seekg(0, std::ios::beg);
    std::vector<std::uint8_t> rawBytes(static_cast<std::size_t>(fileSize));
    if (!inputFile.read(reinterpret_cast<char*>(rawBytes.data()), fileSize)) {
        return false;
    }
    if (std::memcmp(rawBytes.data(), kPngSignature.data(), kPngSignature.size()) != 0) {
        return false;
    }

    std::uint32_t imgWidth = 0;
    std::uint32_t imgHeight = 0;
    std::uint8_t bitDepth = 0;
    std::uint8_t colorType = 0;
    bool hasHeader = false;
    std::vector<std::uint8_t> idatBuffer;

    std::size_t cursorPos = kPngSignature.size();
    while (cursorPos + 12 <= rawBytes.size()) {
        const std::uint32_t chunkLen = ReadBigEndianU32(&rawBytes[cursorPos]);
        const char* chunkTag = reinterpret_cast<const char*>(&rawBytes[cursorPos + 4]);
        cursorPos += 8;
        if (cursorPos + chunkLen + 4 > rawBytes.size()) {
            return false;
        }
        if (std::memcmp(chunkTag, "IHDR", 4) == 0 && chunkLen >= 13) {
            imgWidth = ReadBigEndianU32(&rawBytes[cursorPos]);
            imgHeight = ReadBigEndianU32(&rawBytes[cursorPos + 4]);
            bitDepth = rawBytes[cursorPos + 8];
            colorType = rawBytes[cursorPos + 9];
            hasHeader = true;
        } else if (std::memcmp(chunkTag, "IDAT", 4) == 0) {
            idatBuffer.insert(idatBuffer.end(),
                              rawBytes.begin() + static_cast<std::ptrdiff_t>(cursorPos),
                              rawBytes.begin() + static_cast<std::ptrdiff_t>(cursorPos + chunkLen));
        } else if (std::memcmp(chunkTag, "IEND", 4) == 0) {
            break;
        }
        cursorPos += chunkLen + 4; // Skip data + CRC32
    }

    if (!hasHeader || imgWidth == 0 || imgHeight == 0 || bitDepth != 8 || idatBuffer.empty()) {
        return false;
    }

    int bytesPerPixel = 0;
    switch (colorType) {
        case 0: bytesPerPixel = 1; break; // Grayscale
        case 2: bytesPerPixel = 3; break; // RGB
        case 4: bytesPerPixel = 2; break; // Grayscale + Alpha
        case 6: bytesPerPixel = 4; break; // RGBA
        default: return false;
    }

    const std::size_t rowBytes = static_cast<std::size_t>(imgWidth) * static_cast<std::size_t>(bytesPerPixel);
    const std::size_t expectedRawSize = static_cast<std::size_t>(imgHeight) * (rowBytes + 1U);
    std::vector<std::uint8_t> inflatedRows;
    if (!DecompressZlibBuffer(idatBuffer, expectedRawSize, inflatedRows)) {
        return false;
    }

    // EN: Reconstruct filtered PNG scanlines in-place row by row
    // ES: Reconstruye las líneas escaneadas con filtro PNG fila por fila
    std::vector<std::uint8_t> unfilteredData(static_cast<std::size_t>(imgHeight) * rowBytes);
    for (std::uint32_t rowIdx = 0; rowIdx < imgHeight; ++rowIdx) {
        const std::size_t srcRowOffset = static_cast<std::size_t>(rowIdx) * (rowBytes + 1U);
        const std::size_t dstRowOffset = static_cast<std::size_t>(rowIdx) * rowBytes;
        const std::uint8_t filterType = inflatedRows[srcRowOffset];
        const std::uint8_t* srcPixels = &inflatedRows[srcRowOffset + 1U];
        std::uint8_t* dstPixels = &unfilteredData[dstRowOffset];

        for (std::size_t byteIdx = 0; byteIdx < rowBytes; ++byteIdx) {
            const int leftByte = (byteIdx >= static_cast<std::size_t>(bytesPerPixel))
                ? dstPixels[byteIdx - static_cast<std::size_t>(bytesPerPixel)]
                : 0;
            const int upByte = (rowIdx > 0)
                ? unfilteredData[dstRowOffset - rowBytes + byteIdx]
                : 0;
            const int upLeftByte = (rowIdx > 0 && byteIdx >= static_cast<std::size_t>(bytesPerPixel))
                ? unfilteredData[dstRowOffset - rowBytes + byteIdx - static_cast<std::size_t>(bytesPerPixel)]
                : 0;

            int reconstructed = srcPixels[byteIdx];
            switch (filterType) {
                case 0: break;
                case 1: reconstructed += leftByte; break;
                case 2: reconstructed += upByte; break;
                case 3: reconstructed += (leftByte + upByte) / 2; break;
                case 4: reconstructed += PaethPredictor(leftByte, upByte, upLeftByte); break;
                default: return false;
            }
            dstPixels[byteIdx] = static_cast<std::uint8_t>(reconstructed & 0xFF);
        }
    }

    outWidth = static_cast<int>(imgWidth);
    outHeight = static_cast<int>(imgHeight);
    outRgba.resize(static_cast<std::size_t>(imgWidth) * static_cast<std::size_t>(imgHeight) * 4U);

    for (std::size_t pixelIdx = 0; pixelIdx < static_cast<std::size_t>(imgWidth) * imgHeight; ++pixelIdx) {
        const std::size_t srcIdx = pixelIdx * static_cast<std::size_t>(bytesPerPixel);
        const std::size_t dstIdx = pixelIdx * 4U;
        if (colorType == 0) {
            const std::uint8_t gray = unfilteredData[srcIdx];
            outRgba[dstIdx] = gray;
            outRgba[dstIdx + 1U] = gray;
            outRgba[dstIdx + 2U] = gray;
            outRgba[dstIdx + 3U] = 255U;
        } else if (colorType == 2) {
            outRgba[dstIdx] = unfilteredData[srcIdx];
            outRgba[dstIdx + 1U] = unfilteredData[srcIdx + 1U];
            outRgba[dstIdx + 2U] = unfilteredData[srcIdx + 2U];
            outRgba[dstIdx + 3U] = 255U;
        } else if (colorType == 4) {
            const std::uint8_t gray = unfilteredData[srcIdx];
            outRgba[dstIdx] = gray;
            outRgba[dstIdx + 1U] = gray;
            outRgba[dstIdx + 2U] = gray;
            outRgba[dstIdx + 3U] = unfilteredData[srcIdx + 1U];
        } else {
            outRgba[dstIdx] = unfilteredData[srcIdx];
            outRgba[dstIdx + 1U] = unfilteredData[srcIdx + 1U];
            outRgba[dstIdx + 2U] = unfilteredData[srcIdx + 2U];
            outRgba[dstIdx + 3U] = unfilteredData[srcIdx + 3U];
        }
    }
    return true;
}

} // namespace

MapEngine::MapEngine()
    : logicalGrid_(static_cast<std::size_t>(kMapGridWidth) * kMapGridHeight) {}

bool MapEngine::IsValidTileCoord(const int tilePosX, const int tilePosY) noexcept {
    return tilePosX >= 0 && tilePosX < kMapGridWidth &&
           tilePosY >= 0 && tilePosY < kMapGridHeight;
}

MapTileData MapEngine::ClassifyLuminanceToTile(const std::uint8_t luminanceValue) noexcept {
    // EN: Map grayscale luminance bands (calibrated for 1024x1024 urban map) to terrain classes
    // ES: Mapea bandas de luminancia (calibradas al mapa urbano 1024x1024) a clases de terreno
    if (luminanceValue < 88U) {
        return MapTileData{MapTileKind::Water, false, kBlockedMoveCost, luminanceValue};
    }
    if (luminanceValue < 104U) {
        return MapTileData{MapTileKind::Building, false, kBlockedMoveCost, luminanceValue};
    }
    if (luminanceValue < 118U) {
        return MapTileData{MapTileKind::Park, true, 3U, luminanceValue};
    }
    if (luminanceValue < 136U) {
        return MapTileData{MapTileKind::Street, true, 2U, luminanceValue};
    }
    return MapTileData{MapTileKind::Avenue, true, 1U, luminanceValue};
}

bool MapEngine::DecodePngFileRgba(const std::string_view pngFilePath,
                                  int& outWidth,
                                  int& outHeight,
                                  std::vector<std::uint8_t>& outPixels) {
    return DecodePngToRgba(pngFilePath, outWidth, outHeight, outPixels);
}

bool MapEngine::LoadFromPng(const std::string_view pngFilePath) {
    int loadedWidth = 0;
    int loadedHeight = 0;
    std::vector<std::uint8_t> loadedPixels;
    if (!DecodePngToRgba(pngFilePath, loadedWidth, loadedHeight, loadedPixels)) {
        return false;
    }
    imageWidth_ = loadedWidth;
    imageHeight_ = loadedHeight;
    rgbaPixels_ = std::move(loadedPixels);
    imageLoaded_ = true;
    ++textureVersion_;

    BuildLogicalGridFromImage();
    return true;
}

void MapEngine::BuildLogicalGridFromImage() {
    if (!imageLoaded_ || imageWidth_ <= 0 || imageHeight_ <= 0) {
        return;
    }

    for (int tilePosY = 0; tilePosY < kMapGridHeight; ++tilePosY) {
        const int yStart = (tilePosY * imageHeight_) / kMapGridHeight;
        const int yEnd = std::max(yStart + 1, ((tilePosY + 1) * imageHeight_) / kMapGridHeight);
        for (int tilePosX = 0; tilePosX < kMapGridWidth; ++tilePosX) {
            const int xStart = (tilePosX * imageWidth_) / kMapGridWidth;
            const int xEnd = std::max(xStart + 1, ((tilePosX + 1) * imageWidth_) / kMapGridWidth);

            // EN: Average pixel block per cell to smooth out 1px reference grid lines
            // ES: Promedia el bloque de píxeles por celda para filtrar líneas finas de grilla
            long lumaSum = 0;
            long sampleCount = 0;
            for (int py = yStart; py < yEnd && py < imageHeight_; ++py) {
                for (int px = xStart; px < xEnd && px < imageWidth_; ++px) {
                    const std::size_t pixelOffset =
                        (static_cast<std::size_t>(py) * static_cast<std::size_t>(imageWidth_) +
                         static_cast<std::size_t>(px)) * 4U;
                    const float redChan = static_cast<float>(rgbaPixels_[pixelOffset]);
                    const float greenChan = static_cast<float>(rgbaPixels_[pixelOffset + 1U]);
                    const float blueChan = static_cast<float>(rgbaPixels_[pixelOffset + 2U]);
                    lumaSum += std::lround(0.299F * redChan + 0.587F * greenChan + 0.114F * blueChan);
                    ++sampleCount;
                }
            }
            const std::uint8_t luma = static_cast<std::uint8_t>(std::clamp(
                (sampleCount > 0) ? (lumaSum / sampleCount) : 0L, 0L, 255L));

            const std::size_t gridIndex =
                static_cast<std::size_t>(tilePosY) * kMapGridWidth +
                static_cast<std::size_t>(tilePosX);
            logicalGrid_[gridIndex] = ClassifyLuminanceToTile(luma);
        }
    }
    ++logicalGridVersion_;
}

bool MapEngine::SaveLogicalGridCsv(const std::string_view csvFilePath) const {
    std::ofstream outputFile{std::string(csvFilePath)};
    if (!outputFile.is_open()) {
        return false;
    }
    outputFile << "x,y,kind,walkable,cost,luma\n";
    for (int tilePosY = 0; tilePosY < kMapGridHeight; ++tilePosY) {
        for (int tilePosX = 0; tilePosX < kMapGridWidth; ++tilePosX) {
            const MapTileData& tile = logicalGrid_[
                static_cast<std::size_t>(tilePosY) * kMapGridWidth +
                static_cast<std::size_t>(tilePosX)];
            outputFile << tilePosX << ',' << tilePosY << ','
                       << static_cast<int>(tile.tileKind) << ','
                       << (tile.walkable ? 1 : 0) << ','
                       << static_cast<int>(tile.moveCost) << ','
                       << static_cast<int>(tile.rawLuminance) << '\n';
        }
    }
    return outputFile.good();
}

bool MapEngine::LoadLogicalGridCsv(const std::string_view csvFilePath) {
    std::ifstream inputFile{std::string(csvFilePath)};
    if (!inputFile.is_open()) {
        return false;
    }
    std::string lineBuffer;
    int loadedCount = 0;
    while (std::getline(inputFile, lineBuffer)) {
        if (lineBuffer.empty() || lineBuffer[0] == 'x' || lineBuffer[0] == '#') {
            continue;
        }
        std::stringstream rowStream(lineBuffer);
        std::string fieldToken;
        std::array<int, 6> parsedCols{};
        int colIdx = 0;
        while (colIdx < 6 && std::getline(rowStream, fieldToken, ',')) {
            try {
                parsedCols[static_cast<std::size_t>(colIdx)] = std::stoi(fieldToken);
            } catch (...) {
                break;
            }
            ++colIdx;
        }
        if (colIdx < 5 || !IsValidTileCoord(parsedCols[0], parsedCols[1])) {
            continue;
        }
        MapTileData tileData{};
        tileData.tileKind = static_cast<MapTileKind>(std::clamp(parsedCols[2], 0, 6));
        tileData.walkable = (parsedCols[3] != 0);
        tileData.moveCost = static_cast<std::uint8_t>(std::clamp(parsedCols[4], 1, 255));
        tileData.rawLuminance = (colIdx >= 6)
            ? static_cast<std::uint8_t>(std::clamp(parsedCols[5], 0, 255))
            : 0U;
        logicalGrid_[static_cast<std::size_t>(parsedCols[1]) * kMapGridWidth +
                     static_cast<std::size_t>(parsedCols[0])] = tileData;
        ++loadedCount;
    }
    if (loadedCount == 0) {
        return false;
    }
    ++logicalGridVersion_;
    return true;
}

MapTileData MapEngine::GetTile(const int tilePosX, const int tilePosY) const noexcept {
    if (!IsValidTileCoord(tilePosX, tilePosY)) {
        return MapTileData{};
    }
    return logicalGrid_[static_cast<std::size_t>(tilePosY) * kMapGridWidth +
                        static_cast<std::size_t>(tilePosX)];
}

bool MapEngine::SetTile(const int tilePosX,
                        const int tilePosY,
                        const MapTileData tileData) noexcept {
    if (!IsValidTileCoord(tilePosX, tilePosY)) {
        return false;
    }
    logicalGrid_[static_cast<std::size_t>(tilePosY) * kMapGridWidth +
                 static_cast<std::size_t>(tilePosX)] = tileData;
    ++logicalGridVersion_;
    return true;
}

bool MapEngine::IsWalkable(const int tilePosX, const int tilePosY) const noexcept {
    if (!IsValidTileCoord(tilePosX, tilePosY)) {
        return false;
    }
    return logicalGrid_[static_cast<std::size_t>(tilePosY) * kMapGridWidth +
                        static_cast<std::size_t>(tilePosX)].walkable;
}

std::uint8_t MapEngine::GetMoveCost(const int tilePosX, const int tilePosY) const noexcept {
    if (!IsValidTileCoord(tilePosX, tilePosY)) {
        return kBlockedMoveCost;
    }
    return logicalGrid_[static_cast<std::size_t>(tilePosY) * kMapGridWidth +
                        static_cast<std::size_t>(tilePosX)].moveCost;
}

std::vector<std::uint8_t> MapEngine::BuildLogicalDebugRgba() const {
    std::vector<std::uint8_t> debugRgba(
        static_cast<std::size_t>(kMapGridWidth) * kMapGridHeight * 4U, 0U);
    for (std::size_t cellIdx = 0; cellIdx < logicalGrid_.size(); ++cellIdx) {
        const MapTileData& tile = logicalGrid_[cellIdx];
        std::uint8_t redCol = 255U;
        std::uint8_t greenCol = 0U;
        std::uint8_t blueCol = 0U;
        std::uint8_t alphaCol = 110U;

        switch (tile.tileKind) {
            case MapTileKind::Water:
                redCol = 30U; greenCol = 144U; blueCol = 255U; alphaCol = 135U;
                break;
            case MapTileKind::Building:
            case MapTileKind::Blocked:
                redCol = 220U; greenCol = 38U; blueCol = 38U; alphaCol = 115U;
                break;
            case MapTileKind::Park:
                redCol = 74U; greenCol = 222U; blueCol = 128U; alphaCol = 95U;
                break;
            case MapTileKind::Street:
                redCol = 34U; greenCol = 197U; blueCol = 94U; alphaCol = 90U;
                break;
            case MapTileKind::Avenue:
            case MapTileKind::Bridge:
                redCol = 250U; greenCol = 204U; blueCol = 21U; alphaCol = 95U;
                break;
        }
        const std::size_t dstOffset = cellIdx * 4U;
        debugRgba[dstOffset] = redCol;
        debugRgba[dstOffset + 1U] = greenCol;
        debugRgba[dstOffset + 2U] = blueCol;
        debugRgba[dstOffset + 3U] = alphaCol;
    }
    return debugRgba;
}

PointInt MapEngine::FindNearestWalkableTile(const PointInt originTile,
                                            const int maxRadius) const noexcept {
    const int clampedX = std::clamp(originTile.posX, 0, kMapGridWidth - 1);
    const int clampedY = std::clamp(originTile.posY, 0, kMapGridHeight - 1);
    if (IsWalkable(clampedX, clampedY)) {
        return PointInt{clampedX, clampedY};
    }

    for (int radius = 1; radius <= maxRadius; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (std::abs(dx) != radius && std::abs(dy) != radius) {
                    continue;
                }
                const int testX = clampedX + dx;
                const int testY = clampedY + dy;
                if (IsValidTileCoord(testX, testY) && IsWalkable(testX, testY)) {
                    return PointInt{testX, testY};
                }
            }
        }
    }
    return PointInt{clampedX, clampedY};
}

MapRouteResult MapEngine::ComputeRoute(const PointInt startTile,
                                       const PointInt goalTile,
                                       const bool allowParkShortcut) const {
    MapRouteResult result{};
    if (!IsValidTileCoord(startTile.posX, startTile.posY) ||
        !IsValidTileCoord(goalTile.posX, goalTile.posY)) {
        return result;
    }

    const PointInt safeStart = FindNearestWalkableTile(startTile);
    const PointInt safeGoal = FindNearestWalkableTile(goalTile);
    const float deltaX = static_cast<float>(safeGoal.posX - safeStart.posX);
    const float deltaY = static_cast<float>(safeGoal.posY - safeStart.posY);
    result.euclideanDistance = std::sqrt(deltaX * deltaX + deltaY * deltaY);

    if (!IsWalkable(safeStart.posX, safeStart.posY) || !IsWalkable(safeGoal.posX, safeGoal.posY)) {
        return result;
    }

    constexpr std::size_t kTotalCells =
        static_cast<std::size_t>(kMapGridWidth) * kMapGridHeight;
    constexpr int kInfCost = std::numeric_limits<int>::max() / 4;

    // EN: Reuse scratch buffers across FindPath calls to avoid per-query heap allocations
    // ES: Reutiliza buffers temporales entre llamadas a FindPath para evitar asignaciones en el heap
    pathGScore_.assign(kTotalCells, kInfCost);
    pathParentIdx_.assign(kTotalCells, -1);
    pathClosedSet_.assign(kTotalCells, 0U);
    auto& gScore = pathGScore_;
    auto& parentIdx = pathParentIdx_;
    auto& closedSet = pathClosedSet_;

    auto toIndex = [](const int posX, const int posY) noexcept -> int {
        return posY * kMapGridWidth + posX;
    };
    const int startIdx = toIndex(safeStart.posX, safeStart.posY);
    const int goalIdx = toIndex(safeGoal.posX, safeGoal.posY);

    struct OpenNode {
        int fScore;
        int cellIndex;
        bool operator>(const OpenNode& other) const noexcept {
            return fScore > other.fScore;
        }
    };
    std::priority_queue<OpenNode, std::vector<OpenNode>, std::greater<OpenNode>> openHeap;
    gScore[static_cast<std::size_t>(startIdx)] = 0;
    openHeap.push(OpenNode{
        std::abs(safeGoal.posX - safeStart.posX) + std::abs(safeGoal.posY - safeStart.posY),
        startIdx});

    static constexpr std::array<PointInt, 4> kDirs = {{
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}
    }};

    while (!openHeap.empty()) {
        const OpenNode topNode = openHeap.top();
        openHeap.pop();
        const int currIdx = topNode.cellIndex;
        if (closedSet[static_cast<std::size_t>(currIdx)] != 0U) {
            continue;
        }
        closedSet[static_cast<std::size_t>(currIdx)] = 1U;
        if (currIdx == goalIdx) {
            break;
        }

        const int currX = currIdx % kMapGridWidth;
        const int currY = currIdx / kMapGridWidth;
        const int currG = gScore[static_cast<std::size_t>(currIdx)];

        for (const PointInt& dir : kDirs) {
            const int nextX = currX + dir.posX;
            const int nextY = currY + dir.posY;
            if (!IsValidTileCoord(nextX, nextY)) {
                continue;
            }
            const int nextIdx = toIndex(nextX, nextY);
            if (closedSet[static_cast<std::size_t>(nextIdx)] != 0U) {
                continue;
            }
            const MapTileData& nextTile = logicalGrid_[static_cast<std::size_t>(nextIdx)];
            if (!nextTile.walkable) {
                continue;
            }
            // EN: Alternate route prefers shortest path (flat cost 1); primary prefers avenues (penalizing parks)
            // ES: Ruta alterna prioriza distancia corta; primaria prioriza avenidas rápidas (penalizando parques)
            const int stepCost = allowParkShortcut
                ? 1
                : ((nextTile.tileKind == MapTileKind::Park) ? 8 : static_cast<int>(nextTile.moveCost));
            const int candidateG = currG + stepCost;
            if (candidateG < gScore[static_cast<std::size_t>(nextIdx)]) {
                gScore[static_cast<std::size_t>(nextIdx)] = candidateG;
                parentIdx[static_cast<std::size_t>(nextIdx)] = currIdx;
                const int heuristic = std::abs(safeGoal.posX - nextX) + std::abs(safeGoal.posY - nextY);
                openHeap.push(OpenNode{candidateG + heuristic, nextIdx});
            }
        }
    }

    if (gScore[static_cast<std::size_t>(goalIdx)] >= kInfCost) {
        return result;
    }

    for (int traceIdx = goalIdx; traceIdx != -1; traceIdx = parentIdx[static_cast<std::size_t>(traceIdx)]) {
        result.pathTiles.push_back(PointInt{traceIdx % kMapGridWidth, traceIdx / kMapGridWidth});
    }
    std::reverse(result.pathTiles.begin(), result.pathTiles.end());
    result.found = true;
    result.totalSteps = static_cast<int>(result.pathTiles.size());
    result.totalMoveCost = gScore[static_cast<std::size_t>(goalIdx)];
    return result;
}

void MapEngine::SetRouteDisplayState(const PointInt unitTile,
                                     const PointInt markedPinTile,
                                     MapRouteResult primaryRoute,
                                     MapRouteResult alternateRoute,
                                     const bool showRoutes,
                                     const bool compareRoutes) {
    unitTile_ = unitTile;
    markedPinTile_ = markedPinTile;
    primaryRoute_ = std::move(primaryRoute);
    alternateRoute_ = std::move(alternateRoute);
    showRoutes_ = showRoutes;
    compareRoutes_ = compareRoutes;
    ++routeOverlayVersion_;
}

std::vector<std::uint8_t> MapEngine::BuildRouteOverlayRgba() const {
    std::vector<std::uint8_t> overlay(
        static_cast<std::size_t>(kMapGridWidth) * kMapGridHeight * 4U, 0U);

    auto paintCell = [&](const int posX, const int posY,
                         const std::uint8_t rCol, const std::uint8_t gCol,
                         const std::uint8_t bCol, const std::uint8_t aCol) {
        if (!IsValidTileCoord(posX, posY)) {
            return;
        }
        const std::size_t off =
            (static_cast<std::size_t>(posY) * kMapGridWidth + static_cast<std::size_t>(posX)) * 4U;
        overlay[off] = rCol;
        overlay[off + 1U] = gCol;
        overlay[off + 2U] = bCol;
        overlay[off + 3U] = aCol;
    };

    auto paintMarker = [&](const PointInt center,
                           const std::uint8_t rCol, const std::uint8_t gCol, const std::uint8_t bCol) {
        if (!IsValidTileCoord(center.posX, center.posY)) {
            return;
        }
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                if (std::abs(dx) + std::abs(dy) <= 2) {
                    paintCell(center.posX + dx, center.posY + dy, rCol, gCol, bCol, 255U);
                }
            }
        }
    };

    if (showRoutes_) {
        if (compareRoutes_ && alternateRoute_.found) {
            for (const PointInt& cell : alternateRoute_.pathTiles) {
                paintCell(cell.posX, cell.posY, 249U, 115U, 22U, 235U); // Orange alternate route
            }
        }
        if (primaryRoute_.found) {
            for (const PointInt& cell : primaryRoute_.pathTiles) {
                paintCell(cell.posX, cell.posY, 34U, 211U, 238U, 245U); // Cyan primary route
            }
        }
    }

    paintMarker(unitTile_, 34U, 197U, 94U);      // Green unit marker
    paintMarker(markedPinTile_, 239U, 68U, 68U); // Red GPS target pin
    return overlay;
}

} // namespace PixelDesk
