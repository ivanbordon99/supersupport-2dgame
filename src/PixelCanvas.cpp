#include "PixelCanvas.hpp"
#include "TerminalGrotesqueFont.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#undef STBI_NO_STDIO
#include "stb_image.h"

#include <algorithm>
#include <array>
#include <cctype>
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

    // EN: Standard straight-alpha Porter-Duff over blending preserving destination transparency
    // ES: Mezcla alfa Porter-Duff estándar preservando la transparencia del lienzo destino
    const std::uint32_t dstAlpha = pixelBuffer_[byteOffset + 3];
    if (dstAlpha == 0U) {
        pixelBuffer_[byteOffset + 0] = color.red;
        pixelBuffer_[byteOffset + 1] = color.green;
        pixelBuffer_[byteOffset + 2] = color.blue;
        pixelBuffer_[byteOffset + 3] = color.alpha;
        return;
    }

    const std::uint32_t srcAlpha = color.alpha;
    const std::uint32_t inverseAlpha = 255U - srcAlpha;
    if (dstAlpha == 255U) {
        pixelBuffer_[byteOffset + 0] = static_cast<std::uint8_t>(
            (color.red * srcAlpha + pixelBuffer_[byteOffset + 0] * inverseAlpha) / 255U);
        pixelBuffer_[byteOffset + 1] = static_cast<std::uint8_t>(
            (color.green * srcAlpha + pixelBuffer_[byteOffset + 1] * inverseAlpha) / 255U);
        pixelBuffer_[byteOffset + 2] = static_cast<std::uint8_t>(
            (color.blue * srcAlpha + pixelBuffer_[byteOffset + 2] * inverseAlpha) / 255U);
        pixelBuffer_[byteOffset + 3] = 255U;
        return;
    }

    const std::uint32_t dstContrib = (dstAlpha * inverseAlpha) / 255U;
    const std::uint32_t outAlpha = std::min<std::uint32_t>(255U, srcAlpha + dstContrib);
    if (outAlpha == 0U) {
        return;
    }
    pixelBuffer_[byteOffset + 0] = static_cast<std::uint8_t>(
        (color.red * srcAlpha + pixelBuffer_[byteOffset + 0] * dstContrib) / outAlpha);
    pixelBuffer_[byteOffset + 1] = static_cast<std::uint8_t>(
        (color.green * srcAlpha + pixelBuffer_[byteOffset + 1] * dstContrib) / outAlpha);
    pixelBuffer_[byteOffset + 2] = static_cast<std::uint8_t>(
        (color.blue * srcAlpha + pixelBuffer_[byteOffset + 2] * dstContrib) / outAlpha);
    pixelBuffer_[byteOffset + 3] = static_cast<std::uint8_t>(outAlpha);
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

void PixelCanvas::FillRoundedRect(const RectInt rect, const ColorRGBA fillColor, const int cornerRadius) {
    if (rect.width < 4 || rect.height < 4 || cornerRadius <= 0) {
        FillRect(rect, fillColor);
        return;
    }
    if (cornerRadius == 1) {
        // EN: Top and bottom trimmed rows give crisp 1px pixel-art rounded corners
        // ES: Las filas superior e inferior recortadas dan esquinas redondeadas pixel art de 1px
        FillRect(RectInt{rect.posX + 1, rect.posY, rect.width - 2, 1}, fillColor);
        FillRect(RectInt{rect.posX, rect.posY + 1, rect.width, rect.height - 2}, fillColor);
        FillRect(RectInt{rect.posX + 1, rect.posY + rect.height - 1, rect.width - 2, 1}, fillColor);
        return;
    }
    const int rad = std::min({cornerRadius, rect.width / 2, rect.height / 2});
    const int radSq4 = 4 * rad * rad;
    FillRect(RectInt{rect.posX + rad, rect.posY, rect.width - rad * 2, rect.height}, fillColor);
    FillRect(RectInt{rect.posX, rect.posY + rad, rad, rect.height - rad * 2}, fillColor);
    FillRect(RectInt{rect.posX + rect.width - rad, rect.posY + rad, rad, rect.height - rad * 2}, fillColor);
    for (int offY = 0; offY < rad; ++offY) {
        const int dy2 = 2 * (rad - 1 - offY) + 1;
        for (int offX = 0; offX < rad; ++offX) {
            const int dx2 = 2 * (rad - 1 - offX) + 1;
            if (dx2 * dx2 + dy2 * dy2 <= radSq4) {
                PutPixel(rect.posX + offX, rect.posY + offY, fillColor);
                PutPixel(rect.posX + rect.width - 1 - offX, rect.posY + offY, fillColor);
                PutPixel(rect.posX + offX, rect.posY + rect.height - 1 - offY, fillColor);
                PutPixel(rect.posX + rect.width - 1 - offX, rect.posY + rect.height - 1 - offY, fillColor);
            }
        }
    }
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

void PixelCanvas::DrawRoundedRect(const RectInt rect, const ColorRGBA borderColor, const int cornerRadius) {
    if (rect.width < 4 || rect.height < 4 || cornerRadius <= 0) {
        DrawRect(rect, borderColor);
        return;
    }
    if (cornerRadius == 1) {
        FillRect(RectInt{rect.posX + 1, rect.posY, rect.width - 2, 1}, borderColor);
        FillRect(RectInt{rect.posX + 1, rect.posY + rect.height - 1, rect.width - 2, 1}, borderColor);
        FillRect(RectInt{rect.posX, rect.posY + 1, 1, rect.height - 2}, borderColor);
        FillRect(RectInt{rect.posX + rect.width - 1, rect.posY + 1, 1, rect.height - 2}, borderColor);
        return;
    }
    const int rad = std::min({cornerRadius, rect.width / 2, rect.height / 2});
    const int radSq4 = 4 * rad * rad;
    auto isInsideCorner = [&](const int offX, const int offY) noexcept -> bool {
        if (offX < 0 || offY < 0) {
            return false;
        }
        const int dx2 = 2 * (rad - 1 - offX) + 1;
        const int dy2 = 2 * (rad - 1 - offY) + 1;
        return (offX >= rad || offY >= rad || (dx2 * dx2 + dy2 * dy2 <= radSq4));
    };
    FillRect(RectInt{rect.posX + rad, rect.posY, rect.width - rad * 2, 1}, borderColor);
    FillRect(RectInt{rect.posX + rad, rect.posY + rect.height - 1, rect.width - rad * 2, 1}, borderColor);
    FillRect(RectInt{rect.posX, rect.posY + rad, 1, rect.height - rad * 2}, borderColor);
    FillRect(RectInt{rect.posX + rect.width - 1, rect.posY + rad, 1, rect.height - rad * 2}, borderColor);
    for (int offY = 0; offY < rad; ++offY) {
        for (int offX = 0; offX < rad; ++offX) {
            if (!isInsideCorner(offX, offY)) {
                continue;
            }
            if (!isInsideCorner(offX - 1, offY) || !isInsideCorner(offX, offY - 1)) {
                PutPixel(rect.posX + offX, rect.posY + offY, borderColor);
                PutPixel(rect.posX + rect.width - 1 - offX, rect.posY + offY, borderColor);
                PutPixel(rect.posX + offX, rect.posY + rect.height - 1 - offY, borderColor);
                PutPixel(rect.posX + rect.width - 1 - offX, rect.posY + rect.height - 1 - offY, borderColor);
            }
        }
    }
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

PixelImage PixelCanvas::LoadFromPng(const std::string_view filePath) {
    PixelImage loadedImage{};
    if (filePath.empty()) {
        return loadedImage;
    }

    // EN: Decode PNG into tightly packed 4-channel RGBA pixels via stb_image.h
    // ES: Decodifica PNG en píxeles RGBA de 4 canales usando stb_image.h
    const std::string resolvedPath(filePath);
    int pngWidth = 0;
    int pngHeight = 0;
    int sourceChannels = 0;
    stbi_uc* decodedPixels = stbi_load(resolvedPath.c_str(), &pngWidth, &pngHeight, &sourceChannels, 4);
    if (decodedPixels == nullptr || pngWidth <= 0 || pngHeight <= 0) {
        if (decodedPixels != nullptr) {
            stbi_image_free(decodedPixels);
        }
        return loadedImage;
    }

    loadedImage.imageWidth = pngWidth;
    loadedImage.imageHeight = pngHeight;
    const std::size_t pixelCount = static_cast<std::size_t>(pngWidth) * static_cast<std::size_t>(pngHeight);
    loadedImage.pixelData.resize(pixelCount);
    for (std::size_t pixelIdx = 0; pixelIdx < pixelCount; ++pixelIdx) {
        const std::size_t byteOffset = pixelIdx * 4U;
        loadedImage.pixelData[pixelIdx] = ColorRGBA{
            decodedPixels[byteOffset + 0U],
            decodedPixels[byteOffset + 1U],
            decodedPixels[byteOffset + 2U],
            decodedPixels[byteOffset + 3U]
        };
    }
    stbi_image_free(decodedPixels);
    return loadedImage;
}

PixelImage PixelCanvas::LoadFromPngWithChromaKey(const std::string_view filePath,
                                                 const ColorRGBA keyColor) {
    PixelImage loadedImage = LoadFromPng(filePath);
    if (!loadedImage.IsValid()) {
        return loadedImage;
    }
    for (ColorRGBA& pixel : loadedImage.pixelData) {
        if (pixel.alpha == 0) {
            continue;
        }
        const int diffRed = std::abs(static_cast<int>(pixel.red) - static_cast<int>(keyColor.red));
        const int diffGreen = std::abs(static_cast<int>(pixel.green) - static_cast<int>(keyColor.green));
        const int diffBlue = std::abs(static_cast<int>(pixel.blue) - static_cast<int>(keyColor.blue));
        if (diffRed <= 24 && diffGreen <= 24 && diffBlue <= 24) {
            pixel.alpha = 0;
        }
    }
    return loadedImage;
}

PixelImage PixelCanvas::LoadFromImageFile(const std::string_view filePath) {
    if (filePath.size() >= 4) {
        std::string ext;
        ext.reserve(4);
        for (const char ch : filePath.substr(filePath.size() - 4)) {
            ext.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        }
        if (ext == ".png") {
            return LoadFromPng(filePath);
        }
    }
    return PixelImage{};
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
                                  const PixelImage& sourceImage, const bool flipHoriz,
                                  const ColorRGBA tintColor) {
    if (!sourceImage.IsValid() || destWidth <= 0 || destHeight <= 0) {
        return;
    }
    const bool hasTint = (tintColor.red != 255 || tintColor.green != 255 ||
                          tintColor.blue != 255 || tintColor.alpha != 255);
    for (int destRow = 0; destRow < destHeight; ++destRow) {
        const int srcRow = (destRow * sourceImage.imageHeight) / destHeight;
        const std::size_t rowOffset = static_cast<std::size_t>(srcRow) *
                                      static_cast<std::size_t>(sourceImage.imageWidth);
        for (int destCol = 0; destCol < destWidth; ++destCol) {
            const int mappedCol = (destCol * sourceImage.imageWidth) / destWidth;
            const int srcCol = flipHoriz ? (sourceImage.imageWidth - 1 - mappedCol) : mappedCol;
            ColorRGBA texel = sourceImage.pixelData[rowOffset + static_cast<std::size_t>(srcCol)];
            if (hasTint && texel.alpha > 0) {
                texel.red = static_cast<std::uint8_t>((texel.red * tintColor.red) / 255);
                texel.green = static_cast<std::uint8_t>((texel.green * tintColor.green) / 255);
                texel.blue = static_cast<std::uint8_t>((texel.blue * tintColor.blue) / 255);
                texel.alpha = static_cast<std::uint8_t>((texel.alpha * tintColor.alpha) / 255);
            }
            PutPixel(originPosX + destCol, originPosY + destRow, texel);
        }
    }
}

void PixelCanvas::ApplyColorTintToRect(const RectInt rect, const ColorRGBA tintColor) {
    if (tintColor.red == 255 && tintColor.green == 255 &&
        tintColor.blue == 255 && tintColor.alpha == 255) {
        return;
    }
    const int minX = std::max(0, rect.posX);
    const int maxX = std::min(width_ - 1, rect.posX + rect.width - 1);
    const int minY = std::max(0, rect.posY);
    const int maxY = std::min(height_ - 1, rect.posY + rect.height - 1);
    for (int pixelY = minY; pixelY <= maxY; ++pixelY) {
        for (int pixelX = minX; pixelX <= maxX; ++pixelX) {
            const std::size_t offset = static_cast<std::size_t>((pixelY * width_ + pixelX) * 4);
            if (pixelBuffer_[offset + 3U] == 0) {
                continue;
            }
            pixelBuffer_[offset + 0U] = static_cast<std::uint8_t>((pixelBuffer_[offset + 0U] * tintColor.red) / 255);
            pixelBuffer_[offset + 1U] = static_cast<std::uint8_t>((pixelBuffer_[offset + 1U] * tintColor.green) / 255);
            pixelBuffer_[offset + 2U] = static_cast<std::uint8_t>((pixelBuffer_[offset + 2U] * tintColor.blue) / 255);
            pixelBuffer_[offset + 3U] = static_cast<std::uint8_t>((pixelBuffer_[offset + 3U] * tintColor.alpha) / 255);
        }
    }
}

void PixelCanvas::BlitTexturedQuad(const PointInt corner00, const PointInt corner10,
                                   const PointInt corner11, const PointInt corner01,
                                   const PixelImage& sourceImage,
                                   const ColorRGBA tintColor) {
    // EN: Rasterize an affine quad by splitting into two UV-mapped triangles (00-10-11 and 00-11-01)
    // ES: Rasteriza un cuadrilátero afín dividiéndolo en dos triángulos UV (00-10-11 y 00-11-01)
    if (!sourceImage.IsValid()) {
        return;
    }

    auto rasterTriangle = [&](const PointInt vertA, const float uA, const float vA,
                              const PointInt vertB, const float uB, const float vB,
                              const PointInt vertC, const float uC, const float vC) {
        const int minX = std::max(clipRect_.posX, std::min({vertA.posX, vertB.posX, vertC.posX}));
        const int maxX = std::min(clipRect_.posX + clipRect_.width - 1, std::max({vertA.posX, vertB.posX, vertC.posX}));
        const int minY = std::max(clipRect_.posY, std::min({vertA.posY, vertB.posY, vertC.posY}));
        const int maxY = std::min(clipRect_.posY + clipRect_.height - 1, std::max({vertA.posY, vertB.posY, vertC.posY}));
        if (minX > maxX || minY > maxY) {
            return;
        }
        const float areaDenom = static_cast<float>(
            (vertB.posY - vertC.posY) * (vertA.posX - vertC.posX) +
            (vertC.posX - vertB.posX) * (vertA.posY - vertC.posY));
        if (std::abs(areaDenom) < 0.001F) {
            return;
        }
        const float invDenom = 1.0F / areaDenom;

        for (int pixelY = minY; pixelY <= maxY; ++pixelY) {
            for (int pixelX = minX; pixelX <= maxX; ++pixelX) {
                const float px = static_cast<float>(pixelX) + 0.5F;
                const float py = static_cast<float>(pixelY) + 0.5F;
                const float wA = ((static_cast<float>(vertB.posY - vertC.posY)) * (px - static_cast<float>(vertC.posX)) +
                                  (static_cast<float>(vertC.posX - vertB.posX)) * (py - static_cast<float>(vertC.posY))) * invDenom;
                const float wB = ((static_cast<float>(vertC.posY - vertA.posY)) * (px - static_cast<float>(vertC.posX)) +
                                  (static_cast<float>(vertA.posX - vertC.posX)) * (py - static_cast<float>(vertC.posY))) * invDenom;
                const float wC = 1.0F - wA - wB;
                if (wA < -0.001F || wB < -0.001F || wC < -0.001F) {
                    continue;
                }
                const float texU = std::clamp(wA * uA + wB * uB + wC * uC, 0.0F, 0.9999F);
                const float texV = std::clamp(wA * vA + wB * vB + wC * vC, 0.0F, 0.9999F);
                const int srcCol = static_cast<int>(texU * static_cast<float>(sourceImage.imageWidth));
                const int srcRow = static_cast<int>(texV * static_cast<float>(sourceImage.imageHeight));
                ColorRGBA texel = sourceImage.pixelData[
                    static_cast<std::size_t>(srcRow) * static_cast<std::size_t>(sourceImage.imageWidth) +
                    static_cast<std::size_t>(srcCol)];
                if (texel.alpha == 0) {
                    continue;
                }
                if (tintColor.red != 255 || tintColor.green != 255 ||
                    tintColor.blue != 255 || tintColor.alpha != 255) {
                    texel.red = static_cast<std::uint8_t>((texel.red * tintColor.red) / 255);
                    texel.green = static_cast<std::uint8_t>((texel.green * tintColor.green) / 255);
                    texel.blue = static_cast<std::uint8_t>((texel.blue * tintColor.blue) / 255);
                    texel.alpha = static_cast<std::uint8_t>((texel.alpha * tintColor.alpha) / 255);
                }
                PutPixel(pixelX, pixelY, texel);
            }
        }
    };

    rasterTriangle(corner00, 0.0F, 0.0F, corner10, 1.0F, 0.0F, corner11, 1.0F, 1.0F);
    rasterTriangle(corner00, 0.0F, 0.0F, corner11, 1.0F, 1.0F, corner01, 0.0F, 1.0F);
}

} // namespace PixelDesk
