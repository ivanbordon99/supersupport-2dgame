#pragma once

#include "Types.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace PixelDesk {

// EN: In-memory 2D RGBA image loaded from a PPM asset file
// ES: Imagen 2D RGBA en memoria cargada desde un archivo PPM de assets
struct PixelImage {
    int imageWidth{0};
    int imageHeight{0};
    std::vector<ColorRGBA> pixelData;

    [[nodiscard]] bool IsValid() const noexcept {
        return imageWidth > 0 && imageHeight > 0 && !pixelData.empty();
    }
};

// EN: Software 2D pixel-art framebuffer with clipping, primitives, and bitmap text
// ES: Lienzo 2D por software para pixel art con recorte, primitivas y fuente bitmap
class PixelCanvas {
public:
    // EN: Construct a canvas with fixed pixel dimensions
    // ES: Construye un lienzo con dimensiones fijas en píxeles
    PixelCanvas(int canvasWidth, int canvasHeight);

    // EN: Clear the entire framebuffer with a solid color
    // ES: Limpia todo el framebuffer con un color sólido
    void Clear(ColorRGBA fillColor);

    // EN: Set or reset the active scissor clipping rectangle
    // ES: Establece o reinicia el rectángulo de recorte activo
    void SetClipRect(RectInt clipRect);
    void ResetClipRect();

    // EN: Plot a single pixel respecting clipping and alpha blending
    // ES: Dibuja un píxel individual respetando el recorte y mezcla alfa
    void PutPixel(int pixelX, int pixelY, ColorRGBA color);

    // EN: Draw a filled axis-aligned rectangle
    // ES: Dibuja un rectángulo relleno alineado a los ejes
    void FillRect(RectInt rect, ColorRGBA fillColor);

    // EN: Draw a 1-pixel border rectangle
    // ES: Dibuja el borde de un rectángulo de 1 píxel
    void DrawRect(RectInt rect, ColorRGBA borderColor);

    // EN: Draw a pixel-art rounded rectangle (1px chamfered corners)
    // ES: Dibuja un rectángulo redondeado estilo pixel art (esquinas biseladas 1px)
    void FillRoundedRect(RectInt rect, ColorRGBA fillColor, int cornerRadius = 1);
    void DrawRoundedRect(RectInt rect, ColorRGBA borderColor, int cornerRadius = 1);

    // EN: Draw a filled circle or hollow circular progress ring (for SLA timers)
    // ES: Dibuja un círculo relleno o un anillo circular de progreso (para SLA)
    void FillCircle(int centerX, int centerY, int radius, ColorRGBA fillColor);
    void DrawProgressRing(int centerX, int centerY, int radius, float fraction,
                          ColorRGBA activeColor, ColorRGBA trackColor);

    // EN: Draw a Bresenham line between two points
    // ES: Dibuja una línea de Bresenham entre dos puntos
    void DrawLine(int startX, int startY, int endX, int endY, ColorRGBA lineColor);

    // EN: Draw UTF-8 text using the built-in 5x7 bitmap pixel font
    // ES: Dibuja texto UTF-8 usando la fuente bitmap pixelada 5x7 integrada
    void DrawText(int originX, int originY, std::string_view text,
                  ColorRGBA textColor, int scale = 1);

    // EN: Draw word-wrapped UTF-8 text inside a maximum pixel width; returns total height
    // ES: Dibuja texto UTF-8 con salto de línea dentro de un ancho máximo; retorna la altura
    int DrawWrappedText(int originX, int originY, int maxWidth, std::string_view text,
                        ColorRGBA textColor, int lineSpacing = 2);

    // EN: Measure pixel width of a single-line UTF-8 string
    // ES: Mide el ancho en píxeles de una cadena UTF-8 en una sola línea
    [[nodiscard]] int MeasureTextWidth(std::string_view text, int scale = 1) const;

    // EN: Measure height of wrapped UTF-8 text without drawing
    // ES: Mide la altura del texto ajustado sin dibujarlo
    [[nodiscard]] int MeasureWrappedHeight(int maxWidth, std::string_view text,
                                           int lineSpacing = 2) const;

    // EN: Access raw RGBA byte buffer for OpenGL texture upload
    // ES: Accede al buffer RGBA crudo para subirlo como textura OpenGL
    [[nodiscard]] const std::uint8_t* GetRawRgbaData() const noexcept;
    [[nodiscard]] int GetWidth() const noexcept { return width_; }
    [[nodiscard]] int GetHeight() const noexcept { return height_; }

    // EN: Export current framebuffer to a PPM image file for headless inspection
    // ES: Exporta el framebuffer actual a un archivo de imagen PPM para inspección
    [[nodiscard]] bool SaveToPpm(std::string_view filePath) const;

    // EN: Load a PNG image file (with full RGBA alpha) into a PixelImage buffer via stb_image.h
    // ES: Carga un archivo de imagen PNG (con canal alfa RGBA completo) en un buffer PixelImage vía stb_image.h
    [[nodiscard]] static PixelImage LoadFromPng(std::string_view filePath);

    // EN: Load a PNG image treating pixels close to keyColor as transparent
    // ES: Carga una imagen PNG tratando píxeles cercanos a keyColor como transparentes
    [[nodiscard]] static PixelImage LoadFromPngWithChromaKey(std::string_view filePath,
                                                             ColorRGBA keyColor);

    // EN: Load a PNG image file into a PixelImage buffer
    // ES: Carga un archivo de imagen PNG en un buffer PixelImage
    [[nodiscard]] static PixelImage LoadFromImageFile(std::string_view filePath);

    // EN: Blit a loaded PixelImage onto the canvas at integer pixel coordinates
    // ES: Copia una PixelImage cargada sobre el lienzo en coordenadas enteras
    void BlitImage(int originPosX, int originPosY, const PixelImage& sourceImage);

    // EN: Nearest-neighbor scaled blit of a PixelImage into target dimensions (with optional flip & color swap tint)
    // ES: Copia escalada nearest-neighbor de una PixelImage al tamaño destino (con volteo y tinte opcional)
    void BlitImageScaled(int originPosX, int originPosY, int destWidth, int destHeight,
                         const PixelImage& sourceImage, bool flipHoriz = false,
                         ColorRGBA tintColor = ColorRGBA{255, 255, 255, 255});

    // EN: Multiply non-transparent pixels inside a rectangle by a Color Swap tint
    // ES: Multiplica píxeles no transparentes dentro de un rectángulo por un tinte de Color Swap
    void ApplyColorTintToRect(RectInt rect, ColorRGBA tintColor);

    // EN: Affine-map a PixelImage across an arbitrary 4-corner quad (p00->p10->p11->p01) for isometric tiles/walls
    // ES: Mapea una PixelImage sobre un cuadrilátero de 4 vértices (p00->p10->p11->p01) para pisos/paredes isométricos
    void BlitTexturedQuad(PointInt corner00, PointInt corner10, PointInt corner11, PointInt corner01,
                          const PixelImage& sourceImage,
                          ColorRGBA tintColor = ColorRGBA{255, 255, 255, 255});

    // EN: Desaturate to gray and apply a soft 4-neighbor blur inside a rectangle
    // ES: Desatura a gris y aplica un desenfoque suave de 4 vecinos dentro de un rectángulo
    void DesaturateAndBlurRect(RectInt rect);

private:
    int width_{0};
    int height_{0};
    RectInt clipRect_{};
    std::vector<std::uint8_t> pixelBuffer_;

    // EN: Decode next UTF-8 codepoint from a string_view and advance byte index
    // ES: Decodifica el siguiente punto de código UTF-8 y avanza el índice de bytes
    [[nodiscard]] static std::uint32_t DecodeNextUtf8(std::string_view text,
                                                      std::size_t& byteIndex) noexcept;

    // EN: Draw a single 5x7 glyph at pixel coordinates
    // ES: Dibuja un único glifo de 5x7 en coordenadas de píxeles
    void DrawGlyph(int originX, int originY, std::uint32_t codepoint,
                   ColorRGBA textColor, int scale);
};

} // namespace PixelDesk
