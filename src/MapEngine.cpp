#include "MapEngine.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>
#include <zlib.h>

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
    std::vector<std::uint8_t> inflatedRows(expectedRawSize);

    uLongf destLen = static_cast<uLongf>(expectedRawSize);
    if (uncompress(inflatedRows.data(), &destLen, idatBuffer.data(),
                   static_cast<uLong>(idatBuffer.size())) != Z_OK ||
        destLen != expectedRawSize) {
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

    std::vector<int> gScore(kTotalCells, kInfCost);
    std::vector<int> parentIdx(kTotalCells, -1);
    std::vector<std::uint8_t> closedSet(kTotalCells, 0U);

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
