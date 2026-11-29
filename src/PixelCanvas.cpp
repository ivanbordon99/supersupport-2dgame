#include "PixelCanvas.hpp"
#include "TerminalGrotesqueFont.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>

namespace PixelDesk {

namespace {

// EN: Constants for the proportional Terminal Grotesque bitmap font and math helpers
// ES: Constantes para la fuente bitmap proporcional Terminal Grotesque y utilidades matemáticas
inline constexpr int kGlyphLineHeight = 9;
inline constexpr float kTwoPi = 6.28318530718F;
inline constexpr float kHalfPi = 1.57079632679F;

} // namespace

PixelCanvas::PixelCanvas(const int canvasWidth, const int canvasHeight)
    : width_(canvasWidth),
      height_(canvasHeight),
      clipRect_{0, 0, canvasWidth, canvasHeight},
      pixelBuffer_(static_cast<std::size_t>(canvasWidth * canvasHeight * 4), 0) {}

void PixelCanvas::Clear(const ColorRGBA fillColor) {
    // EN: Fill every pixel in the RGBA buffer with the target color
    // ES: Llena cada píxel del buffer RGBA con el color indicado
    const std::size_t totalPixels = static_cast<std::size_t>(width_ * height_);
    for (std::size_t pixelIdx = 0; pixelIdx < totalPixels; ++pixelIdx) {
        const std::size_t byteOffset = pixelIdx * 4;
        pixelBuffer_[byteOffset + 0] = fillColor.red;
        pixelBuffer_[byteOffset + 1] = fillColor.green;
        pixelBuffer_[byteOffset + 2] = fillColor.blue;
        pixelBuffer_[byteOffset + 3] = fillColor.alpha;
    }
}

void PixelCanvas::SetClipRect(const RectInt clipRect) {
    const int minX = std::clamp(clipRect.posX, 0, width_);
    const int minY = std::clamp(clipRect.posY, 0, height_);
    const int maxX = std::clamp(clipRect.posX + clipRect.width, minX, width_);
    const int maxY = std::clamp(clipRect.posY + clipRect.height, minY, height_);
    clipRect_ = RectInt{minX, minY, maxX - minX, maxY - minY};
}

void PixelCanvas::ResetClipRect() {
    clipRect_ = RectInt{0, 0, width_, height_};
}

void PixelCanvas::PutPixel(const int pixelX, const int pixelY, const ColorRGBA color) {
    if (!clipRect_.Contains(pixelX, pixelY) || color.alpha == 0) {
        return;
    }

    const std::size_t byteOffset =
        static_cast<std::size_t>((pixelY * width_ + pixelX) * 4);

    if (color.alpha == 255) {
        pixelBuffer_[byteOffset + 0] = color.red;
        pixelBuffer_[byteOffset + 1] = color.green;
        pixelBuffer_[byteOffset + 2] = color.blue;
        pixelBuffer_[byteOffset + 3] = 255;
        return;
    }

    // EN: Standard integer alpha blending over existing background pixel
    // ES: Mezcla alfa entera estándar sobre el píxel de fondo existente
    const std::uint32_t alphaFactor = color.alpha;
    const std::uint32_t inverseAlpha = 255U - alphaFactor;
    pixelBuffer_[byteOffset + 0] = static_cast<std::uint8_t>(
        (color.red * alphaFactor + pixelBuffer_[byteOffset + 0] * inverseAlpha) / 255U);
    pixelBuffer_[byteOffset + 1] = static_cast<std::uint8_t>(
        (color.green * alphaFactor + pixelBuffer_[byteOffset + 1] * inverseAlpha) / 255U);
    pixelBuffer_[byteOffset + 2] = static_cast<std::uint8_t>(
        (color.blue * alphaFactor + pixelBuffer_[byteOffset + 2] * inverseAlpha) / 255U);
    pixelBuffer_[byteOffset + 3] = 255;
}

void PixelCanvas::FillRect(const RectInt rect, const ColorRGBA fillColor) {
    const int startX = std::max(rect.posX, clipRect_.posX);
    const int startY = std::max(rect.posY, clipRect_.posY);
    const int endX = std::min(rect.posX + rect.width, clipRect_.posX + clipRect_.width);
    const int endY = std::min(rect.posY + rect.height, clipRect_.posY + clipRect_.height);

    for (int rowY = startY; rowY < endY; ++rowY) {
        for (int colX = startX; colX < endX; ++colX) {
            PutPixel(colX, rowY, fillColor);
        }
    }
}

void PixelCanvas::DrawRect(const RectInt rect, const ColorRGBA borderColor) {
    if (rect.width <= 0 || rect.height <= 0) {
        return;
    }
    FillRect(RectInt{rect.posX, rect.posY, rect.width, 1}, borderColor);
    FillRect(RectInt{rect.posX, rect.posY + rect.height - 1, rect.width, 1}, borderColor);
    FillRect(RectInt{rect.posX, rect.posY, 1, rect.height}, borderColor);
    FillRect(RectInt{rect.posX + rect.width - 1, rect.posY, 1, rect.height}, borderColor);
}

void PixelCanvas::FillRoundedRect(const RectInt rect, const ColorRGBA fillColor) {
    if (rect.width < 4 || rect.height < 4) {
        FillRect(rect, fillColor);
        return;
    }
    // EN: Top and bottom trimmed rows give crisp 1px pixel-art rounded corners
    // ES: Las filas superior e inferior recortadas dan esquinas redondeadas pixel art de 1px
    FillRect(RectInt{rect.posX + 1, rect.posY, rect.width - 2, 1}, fillColor);
    FillRect(RectInt{rect.posX, rect.posY + 1, rect.width, rect.height - 2}, fillColor);
    FillRect(RectInt{rect.posX + 1, rect.posY + rect.height - 1, rect.width - 2, 1}, fillColor);
}

void PixelCanvas::DesaturateAndBlurRect(const RectInt rect) {
    const int startX = std::max(1, std::max(rect.posX, clipRect_.posX));
    const int startY = std::max(1, std::max(rect.posY, clipRect_.posY));
    const int endX = std::min(width_ - 1, std::min(rect.posX + rect.width, clipRect_.posX + clipRect_.width));
    const int endY = std::min(height_ - 1, std::min(rect.posY + rect.height, clipRect_.posY + clipRect_.height));
    if (startX >= endX || startY >= endY) {
        return;
    }

    const int regionW = endX - startX;
    const int regionH = endY - startY;
    std::vector<std::uint8_t> blurredGray(static_cast<std::size_t>(regionW) * regionH, 0U);

    auto readLuma = [&](const int posX, const int posY) noexcept -> int {
        const std::size_t off = (static_cast<std::size_t>(posY) * width_ + static_cast<std::size_t>(posX)) * 4U;
        return (static_cast<int>(pixelBuffer_[off]) * 30 +
                static_cast<int>(pixelBuffer_[off + 1U]) * 59 +
                static_cast<int>(pixelBuffer_[off + 2U]) * 11) / 100;
    };

    for (int rowY = startY; rowY < endY; ++rowY) {
        for (int colX = startX; colX < endX; ++colX) {
            const int avgLuma = (readLuma(colX, rowY) * 2 +
                                 readLuma(colX - 1, rowY) +
                                 readLuma(colX + 1, rowY) +
                                 readLuma(colX, rowY - 1) +
                                 readLuma(colX, rowY + 1)) / 6;
            // EN: Softly mute contrast into a faded gray tone for closed chats
            // ES: Atenúa el contraste hacia un gris apagado para chats cerrados
            const int mutedGray = (avgLuma + 190) / 2;
            blurredGray[static_cast<std::size_t>(rowY - startY) * regionW +
                        static_cast<std::size_t>(colX - startX)] =
                static_cast<std::uint8_t>(std::clamp(mutedGray, 0, 255));
        }
    }

    for (int rowY = startY; rowY < endY; ++rowY) {
        for (int colX = startX; colX < endX; ++colX) {
            const std::uint8_t gray = blurredGray[
                static_cast<std::size_t>(rowY - startY) * regionW +
                static_cast<std::size_t>(colX - startX)];
            const std::size_t off = (static_cast<std::size_t>(rowY) * width_ + static_cast<std::size_t>(colX)) * 4U;
            pixelBuffer_[off] = gray;
            pixelBuffer_[off + 1U] = gray;
            pixelBuffer_[off + 2U] = static_cast<std::uint8_t>(std::min(255, static_cast<int>(gray) + 4));
        }
    }
}

void PixelCanvas::DrawRoundedRect(const RectInt rect, const ColorRGBA borderColor) {
    if (rect.width < 4 || rect.height < 4) {
        DrawRect(rect, borderColor);
        return;
    }
    FillRect(RectInt{rect.posX + 1, rect.posY, rect.width - 2, 1}, borderColor);
    FillRect(RectInt{rect.posX + 1, rect.posY + rect.height - 1, rect.width - 2, 1}, borderColor);
    FillRect(RectInt{rect.posX, rect.posY + 1, 1, rect.height - 2}, borderColor);
    FillRect(RectInt{rect.posX + rect.width - 1, rect.posY + 1, 1, rect.height - 2}, borderColor);
}

void PixelCanvas::FillCircle(const int centerX, const int centerY,
                             const int radius, const ColorRGBA fillColor) {
    const int radiusSq = radius * radius;
    for (int offsetY = -radius; offsetY <= radius; ++offsetY) {
        for (int offsetX = -radius; offsetX <= radius; ++offsetX) {
            if (offsetX * offsetX + offsetY * offsetY <= radiusSq) {
                PutPixel(centerX + offsetX, centerY + offsetY, fillColor);
            }
        }
    }
}

void PixelCanvas::DrawProgressRing(const int centerX, const int centerY, const int radius,
                                   const float fraction, const ColorRGBA activeColor,
                                   const ColorRGBA trackColor) {
    const float clampedFraction = std::clamp(fraction, 0.0F, 1.0F);
    const int outerSq = radius * radius;
    const int innerRadius = std::max(1, radius - 2);
    const int innerSq = innerRadius * innerRadius;

    for (int offsetY = -radius; offsetY <= radius; ++offsetY) {
        for (int offsetX = -radius; offsetX <= radius; ++offsetX) {
            const int distSq = offsetX * offsetX + offsetY * offsetY;
            if (distSq <= outerSq && distSq >= innerSq) {
                // EN: Measure clockwise angle starting from 12 o'clock (top)
                // ES: Mide el ángulo en sentido horario comenzando desde las 12 en punto
                float angle = std::atan2(static_cast<float>(offsetY), static_cast<float>(offsetX)) + kHalfPi;
                if (angle < 0.0F) {
                    angle += kTwoPi;
                }
                const float normalizedAngle = angle / kTwoPi;
                const ColorRGBA ringColor = (normalizedAngle <= clampedFraction) ? activeColor : trackColor;
                PutPixel(centerX + offsetX, centerY + offsetY, ringColor);
            }
        }
    }
}

void PixelCanvas::DrawLine(int startX, int startY, const int endX, const int endY,
                           const ColorRGBA lineColor) {
    const int deltaX = std::abs(endX - startX);
    const int deltaY = -std::abs(endY - startY);
    const int stepX = (startX < endX) ? 1 : -1;
    const int stepY = (startY < endY) ? 1 : -1;
    int errorTerm = deltaX + deltaY;

    while (true) {
        PutPixel(startX, startY, lineColor);
        if (startX == endX && startY == endY) {
            break;
        }
        const int doubleError = 2 * errorTerm;
        if (doubleError >= deltaY) {
            errorTerm += deltaY;
            startX += stepX;
        }
        if (doubleError <= deltaX) {
            errorTerm += deltaX;
            startY += stepY;
        }
    }
}

std::uint32_t PixelCanvas::DecodeNextUtf8(const std::string_view text,
                                          std::size_t& byteIndex) noexcept {
    if (byteIndex >= text.size()) {
        return 0;
    }
    const auto firstByte = static_cast<unsigned char>(text[byteIndex]);
    if (firstByte < 0x80) {
        ++byteIndex;
        return firstByte;
    }
    if ((firstByte & 0xE0) == 0xC0 && byteIndex + 1 < text.size()) {
        const auto secondByte = static_cast<unsigned char>(text[byteIndex + 1]);
        byteIndex += 2;
        return ((firstByte & 0x1FU) << 6U) | (secondByte & 0x3FU);
    }
    if ((firstByte & 0xF0) == 0xE0 && byteIndex + 2 < text.size()) {
        const auto secondByte = static_cast<unsigned char>(text[byteIndex + 1]);
        const auto thirdByte = static_cast<unsigned char>(text[byteIndex + 2]);
        byteIndex += 3;
        return ((firstByte & 0x0FU) << 12U) |
               ((secondByte & 0x3FU) << 6U) |
               (thirdByte & 0x3FU);
    }
    ++byteIndex;
    return '?';
}

void PixelCanvas::DrawGlyph(const int originX, const int originY,
                            const std::uint32_t codepoint,
                            const ColorRGBA textColor, const int scale) {
    // EN: Render proportional Terminal Grotesque glyph bitmap at scaled pixel coordinates
    // ES: Renderiza el bitmap proporcional del glifo Terminal Grotesque en coordenadas escaladas
    const TerminalGrotesqueGlyph glyph = GetTerminalGrotesqueGlyph(codepoint);
    const int basePosX = originX + static_cast<int>(glyph.offsetPosX) * scale;
    const int basePosY = originY + static_cast<int>(glyph.offsetPosY) * scale;
    for (int rowIndex = 0; rowIndex < static_cast<int>(glyph.bitmapHeight); ++rowIndex) {
        const std::uint16_t rowBits = glyph.rowMasks[static_cast<std::size_t>(rowIndex)];
        for (int colIndex = 0; colIndex < static_cast<int>(glyph.bitmapWidth); ++colIndex) {
            if ((rowBits & (1U << (glyph.bitmapWidth - 1 - colIndex))) != 0U) {
                if (scale <= 1) {
                    PutPixel(basePosX + colIndex, basePosY + rowIndex, textColor);
                } else {
                    FillRect(RectInt{basePosX + colIndex * scale, basePosY + rowIndex * scale, scale, scale},
                             textColor);
                }
            }
        }
    }
}

void PixelCanvas::DrawText(const int originX, const int originY, const std::string_view text,
                           const ColorRGBA textColor, const int scale) {
    const int safeScale = std::max(1, scale);
    int cursorX = originX;
    std::size_t byteIndex = 0;
    while (byteIndex < text.size()) {
        const std::uint32_t codepoint = DecodeNextUtf8(text, byteIndex);
        if (codepoint == '\n') {
            continue;
        }
        DrawGlyph(cursorX, originY, codepoint, textColor, safeScale);
        cursorX += static_cast<int>(GetTerminalGrotesqueGlyph(codepoint).advanceWidth) * safeScale;
    }
}

int PixelCanvas::MeasureTextWidth(const std::string_view text, const int scale) const {
    const int safeScale = std::max(1, scale);
    int totalWidth = 0;
    std::size_t byteIndex = 0;
    while (byteIndex < text.size()) {
        const std::uint32_t codepoint = DecodeNextUtf8(text, byteIndex);
        if (codepoint != '\n') {
            totalWidth += static_cast<int>(GetTerminalGrotesqueGlyph(codepoint).advanceWidth);
        }
    }
    if (totalWidth == 0) {
        return 0;
    }
    return std::max(0, totalWidth - 1) * safeScale;
}

int PixelCanvas::DrawWrappedText(const int originX, const int originY, const int maxWidth,
                                 const std::string_view text, const ColorRGBA textColor,
                                 const int lineSpacing) {
    const int safeMaxWidth = std::max(8, maxWidth);
    const int spaceAdvance = static_cast<int>(GetTerminalGrotesqueGlyph(' ').advanceWidth);
    int currentY = originY;
    std::size_t index = 0;

    while (index < text.size()) {
        // EN: Collect words greedily up to safeMaxWidth using proportional glyph widths
        // ES: Agrupa palabras vorazmente hasta safeMaxWidth usando anchos proporcionales
        std::string lineBuffer;
        int lineWidth = 0;

        while (index < text.size()) {
            if (text[index] == '\n') {
                ++index;
                break;
            }
            std::size_t wordEnd = index;
            int wordWidth = 0;
            while (wordEnd < text.size() && text[wordEnd] != ' ' && text[wordEnd] != '\n') {
                const std::uint32_t wordCodepoint = DecodeNextUtf8(text, wordEnd);
                wordWidth += static_cast<int>(GetTerminalGrotesqueGlyph(wordCodepoint).advanceWidth);
            }
            const int neededWidth = (lineWidth == 0) ? wordWidth : (lineWidth + spaceAdvance + wordWidth);
            if (neededWidth > safeMaxWidth && lineWidth > 0) {
                break;
            }
            if (lineWidth > 0) {
                lineBuffer.push_back(' ');
                lineWidth += spaceAdvance;
            }
            lineBuffer.append(text.substr(index, wordEnd - index));
            lineWidth += wordWidth;
            index = wordEnd;
            while (index < text.size() && text[index] == ' ') {
                ++index;
                break;
            }
        }

        DrawText(originX, currentY, lineBuffer, textColor, 1);
        currentY += kGlyphLineHeight + lineSpacing;
    }

    return currentY - originY;
}

int PixelCanvas::MeasureWrappedHeight(const int maxWidth, const std::string_view text,
                                      const int lineSpacing) const {
    const int safeMaxWidth = std::max(8, maxWidth);
    const int spaceAdvance = static_cast<int>(GetTerminalGrotesqueGlyph(' ').advanceWidth);
    int lineCount = 0;
    std::size_t index = 0;

    while (index < text.size()) {
        int lineWidth = 0;
        while (index < text.size()) {
            if (text[index] == '\n') {
                ++index;
                break;
            }
            std::size_t wordEnd = index;
            int wordWidth = 0;
            while (wordEnd < text.size() && text[wordEnd] != ' ' && text[wordEnd] != '\n') {
                const std::uint32_t wordCodepoint = DecodeNextUtf8(text, wordEnd);
                wordWidth += static_cast<int>(GetTerminalGrotesqueGlyph(wordCodepoint).advanceWidth);
            }
            const int neededWidth = (lineWidth == 0) ? wordWidth : (lineWidth + spaceAdvance + wordWidth);
            if (neededWidth > safeMaxWidth && lineWidth > 0) {
                break;
            }
            if (lineWidth > 0) {
                lineWidth += spaceAdvance;
            }
            lineWidth += wordWidth;
            index = wordEnd;
            while (index < text.size() && text[index] == ' ') {
                ++index;
                break;
            }
        }
        ++lineCount;
    }

    return std::max(1, lineCount) * (kGlyphLineHeight + lineSpacing) - lineSpacing;
}

const std::uint8_t* PixelCanvas::GetRawRgbaData() const noexcept {
    return pixelBuffer_.data();
}

bool PixelCanvas::SaveToPpm(const std::string_view filePath) const {
    std::ofstream outputFile(std::string(filePath), std::ios::binary);
    if (!outputFile.is_open()) {
        return false;
    }
    outputFile << "P6\n" << width_ << " " << height_ << "\n255\n";
    const std::size_t totalPixels = static_cast<std::size_t>(width_ * height_);
    for (std::size_t idx = 0; idx < totalPixels; ++idx) {
        const std::size_t byteOffset = idx * 4;
        outputFile.put(static_cast<char>(pixelBuffer_[byteOffset + 0]));
        outputFile.put(static_cast<char>(pixelBuffer_[byteOffset + 1]));
        outputFile.put(static_cast<char>(pixelBuffer_[byteOffset + 2]));
    }
    return outputFile.good();
}

PixelImage PixelCanvas::LoadFromPpm(const std::string_view filePath) {
    PixelImage loadedImage{};
    std::ifstream inputFile(std::string(filePath), std::ios::binary);
    if (!inputFile.is_open()) {
        return loadedImage;
    }

    std::string magicToken;
    inputFile >> magicToken;
    if (magicToken != "P6") {
        return loadedImage;
    }

    auto readNextInt = [&inputFile]() -> int {
        while (inputFile >> std::ws && inputFile.peek() == '#') {
            std::string commentLine;
            std::getline(inputFile, commentLine);
        }
        int parsedValue = 0;
        inputFile >> parsedValue;
        return parsedValue;
    };

    const int imgWidth = readNextInt();
    const int imgHeight = readNextInt();
    const int maxChannel = readNextInt();
    if (imgWidth <= 0 || imgHeight <= 0 || maxChannel <= 0) {
        return loadedImage;
    }

    // EN: Consume single whitespace byte separating PPM header from binary RGB data
    // ES: Consume el único byte de espacio que separa la cabecera PPM de los datos RGB
    (void)inputFile.get();

    const std::size_t pixelCount = static_cast<std::size_t>(imgWidth) * static_cast<std::size_t>(imgHeight);
    std::vector<char> rawBytes(pixelCount * 3U);
    inputFile.read(rawBytes.data(), static_cast<std::streamsize>(rawBytes.size()));
    if (!inputFile) {
        return loadedImage;
    }

    loadedImage.imageWidth = imgWidth;
    loadedImage.imageHeight = imgHeight;
    loadedImage.pixelData.resize(pixelCount);
    for (std::size_t pixelIdx = 0; pixelIdx < pixelCount; ++pixelIdx) {
        const std::size_t srcOffset = pixelIdx * 3U;
        loadedImage.pixelData[pixelIdx] = ColorRGBA{
            static_cast<std::uint8_t>(rawBytes[srcOffset + 0]),
            static_cast<std::uint8_t>(rawBytes[srcOffset + 1]),
            static_cast<std::uint8_t>(rawBytes[srcOffset + 2]),
            255
        };
    }
    return loadedImage;
}

PixelImage PixelCanvas::LoadFromPpmWithChromaKey(const std::string_view filePath,
                                                 const ColorRGBA keyColor) {
    PixelImage loadedImage = LoadFromPpm(filePath);
    if (!loadedImage.IsValid()) {
        return loadedImage;
    }
    for (ColorRGBA& pixel : loadedImage.pixelData) {
        const int diffRed = std::abs(static_cast<int>(pixel.red) - static_cast<int>(keyColor.red));
        const int diffGreen = std::abs(static_cast<int>(pixel.green) - static_cast<int>(keyColor.green));
        const int diffBlue = std::abs(static_cast<int>(pixel.blue) - static_cast<int>(keyColor.blue));
        if (diffRed <= 24 && diffGreen <= 24 && diffBlue <= 24) {
            pixel.alpha = 0;
        }
    }
    return loadedImage;
}

void PixelCanvas::BlitImage(const int originPosX, const int originPosY,
                            const PixelImage& sourceImage) {
    if (!sourceImage.IsValid()) {
        return;
    }
    for (int rowIndex = 0; rowIndex < sourceImage.imageHeight; ++rowIndex) {
        const std::size_t rowOffset = static_cast<std::size_t>(rowIndex) *
                                      static_cast<std::size_t>(sourceImage.imageWidth);
        for (int colIndex = 0; colIndex < sourceImage.imageWidth; ++colIndex) {
            PutPixel(originPosX + colIndex, originPosY + rowIndex,
                     sourceImage.pixelData[rowOffset + static_cast<std::size_t>(colIndex)]);
        }
    }
}

void PixelCanvas::BlitImageScaled(const int originPosX, const int originPosY,
                                  const int destWidth, const int destHeight,
                                  const PixelImage& sourceImage) {
    if (!sourceImage.IsValid() || destWidth <= 0 || destHeight <= 0) {
        return;
    }
    for (int destRow = 0; destRow < destHeight; ++destRow) {
        const int srcRow = (destRow * sourceImage.imageHeight) / destHeight;
        const std::size_t rowOffset = static_cast<std::size_t>(srcRow) *
                                      static_cast<std::size_t>(sourceImage.imageWidth);
        for (int destCol = 0; destCol < destWidth; ++destCol) {
            const int srcCol = (destCol * sourceImage.imageWidth) / destWidth;
            PutPixel(originPosX + destCol, originPosY + destRow,
                     sourceImage.pixelData[rowOffset + static_cast<std::size_t>(srcCol)]);
        }
    }
}

} // namespace PixelDesk
