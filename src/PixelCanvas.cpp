#include "PixelCanvas.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>

namespace PixelDesk {

namespace {

// EN: Constants for the built-in 5x7 bitmap pixel font
// ES: Constantes para la fuente bitmap pixelada 5x7 integrada
inline constexpr int kGlyphWidth = 5;
inline constexpr int kGlyphHeight = 7;
inline constexpr int kGlyphAdvance = 6;
inline constexpr float kTwoPi = 6.28318530718F;
inline constexpr float kHalfPi = 1.57079632679F;

using GlyphRows = std::array<std::uint8_t, 7>;

// EN: Lookup 5x7 bitmap pattern for ASCII and Spanish Unicode codepoints
// ES: Busca el patrón bitmap 5x7 para puntos de código ASCII y español
[[nodiscard]] constexpr GlyphRows GetGlyphBitmap(const std::uint32_t codepoint) noexcept {
    switch (codepoint) {
        case ' ': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        case '!': return {0x04, 0x04, 0x04, 0x04, 0x00, 0x00, 0x04};
        case '"': return {0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00};
        case '#': return {0x0A, 0x1F, 0x0A, 0x0A, 0x1F, 0x0A, 0x00};
        case '$': return {0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04};
        case '%': return {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03};
        case '&': return {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D};
        case '\'': return {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00};
        case '(': return {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02};
        case ')': return {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08};
        case '*': return {0x00, 0x0A, 0x04, 0x1F, 0x04, 0x0A, 0x00};
        case '+': return {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00};
        case ',': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08};
        case '-': return {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
        case '.': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04};
        case '/': return {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10};
        case '0': return {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
        case '1': return {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
        case '2': return {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F};
        case '3': return {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E};
        case '4': return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
        case '5': return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
        case '6': return {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E};
        case '7': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
        case '8': return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
        case '9': return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};
        case ':': return {0x00, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00};
        case ';': return {0x00, 0x00, 0x04, 0x00, 0x04, 0x04, 0x08};
        case '<': return {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02};
        case '=': return {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00};
        case '>': return {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08};
        case '?': return {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04};
        case '@': return {0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E};
        case 'A': return {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
        case 'B': return {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
        case 'C': return {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
        case 'D': return {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
        case 'E': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
        case 'F': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
        case 'G': return {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F};
        case 'H': return {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
        case 'I': return {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
        case 'J': return {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C};
        case 'K': return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
        case 'L': return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
        case 'M': return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
        case 'N': return {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
        case 'O': return {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
        case 'P': return {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
        case 'Q': return {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
        case 'R': return {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
        case 'S': return {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
        case 'T': return {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
        case 'U': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
        case 'V': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
        case 'W': return {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
        case 'X': return {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
        case 'Y': return {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
        case 'Z': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F};
        case '[': return {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E};
        case ']': return {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E};
        case '_': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F};
        case 'a': return {0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F};
        case 'b': return {0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x1E};
        case 'c': return {0x00, 0x00, 0x0E, 0x10, 0x10, 0x11, 0x0E};
        case 'd': return {0x01, 0x01, 0x0D, 0x13, 0x11, 0x11, 0x0F};
        case 'e': return {0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E};
        case 'f': return {0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08};
        case 'g': return {0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E};
        case 'h': return {0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11};
        case 'i': return {0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E};
        case 'j': return {0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0C};
        case 'k': return {0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12};
        case 'l': return {0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
        case 'm': return {0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11};
        case 'n': return {0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11};
        case 'o': return {0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E};
        case 'p': return {0x00, 0x00, 0x1E, 0x11, 0x1E, 0x10, 0x10};
        case 'q': return {0x00, 0x00, 0x0D, 0x13, 0x0F, 0x01, 0x01};
        case 'r': return {0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10};
        case 's': return {0x00, 0x00, 0x0E, 0x10, 0x0E, 0x01, 0x1E};
        case 't': return {0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06};
        case 'u': return {0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D};
        case 'v': return {0x00, 0x00, 0x11, 0x11, 0x11, 0x0A, 0x04};
        case 'w': return {0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A};
        case 'x': return {0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11};
        case 'y': return {0x00, 0x00, 0x11, 0x11, 0x0F, 0x01, 0x0E};
        case 'z': return {0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F};
        case '|': return {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
        // EN: Spanish diacritics and punctuation (UTF-8 decoded codepoints)
        // ES: Diacríticos y puntuación en español (puntos de código UTF-8)
        case 0x00E1: return {0x02, 0x04, 0x0E, 0x01, 0x0F, 0x11, 0x0F}; // á
        case 0x00E9: return {0x02, 0x04, 0x0E, 0x11, 0x1F, 0x10, 0x0E}; // é
        case 0x00ED: return {0x02, 0x04, 0x0C, 0x04, 0x04, 0x04, 0x0E}; // í
        case 0x00F3: return {0x02, 0x04, 0x0E, 0x11, 0x11, 0x11, 0x0E}; // ó
        case 0x00FA: return {0x02, 0x04, 0x11, 0x11, 0x11, 0x13, 0x0D}; // ú
        case 0x00F1: return {0x0E, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11}; // ñ
        case 0x00C1: return {0x02, 0x04, 0x0E, 0x11, 0x1F, 0x11, 0x11}; // Á
        case 0x00C9: return {0x02, 0x04, 0x1F, 0x10, 0x1E, 0x10, 0x1F}; // É
        case 0x00CD: return {0x02, 0x04, 0x0E, 0x04, 0x04, 0x04, 0x0E}; // Í
        case 0x00D3: return {0x02, 0x04, 0x0E, 0x11, 0x11, 0x11, 0x0E}; // Ó
        case 0x00DA: return {0x02, 0x04, 0x11, 0x11, 0x11, 0x11, 0x0E}; // Ú
        case 0x00D1: return {0x0E, 0x00, 0x19, 0x15, 0x13, 0x11, 0x11}; // Ñ
        case 0x00BF: return {0x04, 0x00, 0x04, 0x08, 0x10, 0x11, 0x0E}; // ¿
        case 0x00A1: return {0x04, 0x00, 0x00, 0x04, 0x04, 0x04, 0x04}; // ¡
        default:     return {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}; // ? fallback
    }
}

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
    const GlyphRows rows = GetGlyphBitmap(codepoint);
    for (int rowIdx = 0; rowIdx < kGlyphHeight; ++rowIdx) {
        const std::uint8_t rowBits = rows[static_cast<std::size_t>(rowIdx)];
        for (int colIdx = 0; colIdx < kGlyphWidth; ++colIdx) {
            if ((rowBits & (1U << (kGlyphWidth - 1 - colIdx))) != 0U) {
                if (scale <= 1) {
                    PutPixel(originX + colIdx, originY + rowIdx, textColor);
                } else {
                    FillRect(RectInt{originX + colIdx * scale, originY + rowIdx * scale, scale, scale},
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
        cursorX += kGlyphAdvance * safeScale;
    }
}

int PixelCanvas::MeasureTextWidth(const std::string_view text, const int scale) const {
    const int safeScale = std::max(1, scale);
    int glyphCount = 0;
    std::size_t byteIndex = 0;
    while (byteIndex < text.size()) {
        const std::uint32_t codepoint = DecodeNextUtf8(text, byteIndex);
        if (codepoint != '\n') {
            ++glyphCount;
        }
    }
    if (glyphCount == 0) {
        return 0;
    }
    return (glyphCount * kGlyphAdvance - 1) * safeScale;
}

int PixelCanvas::DrawWrappedText(const int originX, const int originY, const int maxWidth,
                                 const std::string_view text, const ColorRGBA textColor,
                                 const int lineSpacing) {
    const int maxCharsPerLine = std::max(1, maxWidth / kGlyphAdvance);
    int currentY = originY;
    std::size_t index = 0;

    while (index < text.size()) {
        // EN: Collect words greedily up to maxCharsPerLine
        // ES: Agrupa palabras vorazmente hasta maxCharsPerLine
        std::string lineBuffer;
        int lineGlyphCount = 0;

        while (index < text.size()) {
            if (text[index] == '\n') {
                ++index;
                break;
            }
            std::size_t wordEnd = index;
            int wordGlyphs = 0;
            while (wordEnd < text.size() && text[wordEnd] != ' ' && text[wordEnd] != '\n') {
                (void)DecodeNextUtf8(text, wordEnd);
                ++wordGlyphs;
            }
            const int neededGlyphs = (lineGlyphCount == 0) ? wordGlyphs : (lineGlyphCount + 1 + wordGlyphs);
            if (neededGlyphs > maxCharsPerLine && lineGlyphCount > 0) {
                break;
            }
            if (lineGlyphCount > 0) {
                lineBuffer.push_back(' ');
                ++lineGlyphCount;
            }
            lineBuffer.append(text.substr(index, wordEnd - index));
            lineGlyphCount += wordGlyphs;
            index = wordEnd;
            while (index < text.size() && text[index] == ' ') {
                ++index;
                break;
            }
        }

        DrawText(originX, currentY, lineBuffer, textColor, 1);
        currentY += kGlyphHeight + lineSpacing;
    }

    return currentY - originY;
}

int PixelCanvas::MeasureWrappedHeight(const int maxWidth, const std::string_view text,
                                      const int lineSpacing) const {
    const int maxCharsPerLine = std::max(1, maxWidth / kGlyphAdvance);
    int lineCount = 0;
    std::size_t index = 0;

    while (index < text.size()) {
        int lineGlyphCount = 0;
        while (index < text.size()) {
            if (text[index] == '\n') {
                ++index;
                break;
            }
            std::size_t wordEnd = index;
            int wordGlyphs = 0;
            while (wordEnd < text.size() && text[wordEnd] != ' ' && text[wordEnd] != '\n') {
                (void)DecodeNextUtf8(text, wordEnd);
                ++wordGlyphs;
            }
            const int neededGlyphs = (lineGlyphCount == 0) ? wordGlyphs : (lineGlyphCount + 1 + wordGlyphs);
            if (neededGlyphs > maxCharsPerLine && lineGlyphCount > 0) {
                break;
            }
            if (lineGlyphCount > 0) {
                ++lineGlyphCount;
            }
            lineGlyphCount += wordGlyphs;
            index = wordEnd;
            while (index < text.size() && text[index] == ' ') {
                ++index;
                break;
            }
        }
        ++lineCount;
    }

    return std::max(1, lineCount) * (kGlyphHeight + lineSpacing) - lineSpacing;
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

} // namespace PixelDesk
