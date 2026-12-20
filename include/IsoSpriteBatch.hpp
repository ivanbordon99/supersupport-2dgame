#pragma once

#include "Types.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace PixelDesk {

class PixelCanvas;
struct PixelImage;

// EN: Texel rectangle of a sprite packed inside the static GPU texture atlas
// ES: Rectángulo en texels de un sprite empaquetado dentro del atlas estático en GPU
struct AtlasSpriteRegion {
    int texelX{0};
    int texelY{0};
    int width{0};
    int height{0};
    bool valid{false};
};

// EN: Lightweight GPU draw command for a sprite in the static texture atlas
// ES: Comando ligero de dibujo GPU para un sprite del atlas estático de texturas
struct GpuAtlasQuadCmd {
    int atlasSpriteId{-1};
    float roomOriginRelX{0.0F};
    float roomOriginRelY{0.0F};
    float widthLogical{0.0F};
    float heightLogical{0.0F};
    ColorRGBA tint{255, 255, 255, 255};
    bool clampHorizontalUv{false};
    float rightEdgeDeltaY{0.0F};
    float rightHeightLogical{0.0F};
    float leftNdcZ{0.5F};
    float rightNdcZ{0.5F};
    bool isCanvasSpace{false};
    std::uint8_t paperDollLayer{0};  // 0=Normal, 1=Body(Skin+Eye), 2=Outfit(Top+Pants), 3=Hair
    std::uint8_t lutRowPrimary{0};   // Skin / Top / Hair LUT row
    std::uint8_t lutRowSecondary{0}; // Eye / Pants LUT row
    float lutSplitV{0.60F};          // Waist split (0..1) or Body toe-cutoff (0..1)
    float lutShoeSplitV{0.83F};      // Shoe/outline cutoff (0..1)
};

// EN: Compact 32-byte GPU instance payload for instanced isometric sprite rendering
// ES: Estructura compacta de 32 bytes por instancia para renderizado isométrico en GPU
struct alignas(16) GpuSpriteInstance {
    float worldPosX{0.0F};
    float worldPosY{0.0F};
    float spriteWidth{0.0F};
    float spriteHeight{0.0F};
    std::uint16_t atlasMinTexelX{0U};
    std::uint16_t atlasMinTexelY{0U};
    std::uint16_t atlasMaxTexelX{0U};
    std::uint16_t atlasMaxTexelY{0U};
    std::uint32_t packedTintRgba{0xFFFFFFFFU};
    std::uint32_t flagsBitmask{0U};
};
static_assert(sizeof(GpuSpriteInstance) == 32);

// EN: Sort key pairing 32-bit quantized isometric depth with original SoA index
// ES: Clave de ordenamiento que une profundidad isométrica cuantizada e índice SoA
struct DepthSortEntry {
    std::uint32_t depthSortKey{0U};
    std::uint32_t spriteIndex{0U};
};

// EN: Camera viewport parameters for frustum culling and GPU projection
// ES: Parámetros de cámara para frustum culling y proyección en GPU
struct IsoCameraView2D {
    float centerWorldX{0.0F};
    float centerWorldY{0.0F};
    float viewportWidthPx{1280.0F};
    float viewportHeightPx{720.0F};
    float zoomFactor{1.0F};
};

// EN: Structure-of-Arrays (SoA) storage for cache-friendly culling & linear depth sorting
// ES: Almacenamiento SoA para culling y ordenamiento lineal amigables con la caché
struct SpriteWorldStorage {
    std::vector<float> worldPosX;
    std::vector<float> worldPosY;
    std::vector<float> halfExtentX;
    std::vector<float> halfExtentY;
    std::vector<float> spriteWidth;
    std::vector<float> spriteHeight;
    std::vector<float> depthBiasPx;
    std::vector<std::uint16_t> atlasMinTexelX;
    std::vector<std::uint16_t> atlasMinTexelY;
    std::vector<std::uint16_t> atlasMaxTexelX;
    std::vector<std::uint16_t> atlasMaxTexelY;
    std::vector<std::uint32_t> packedTintRgba;
    std::vector<std::uint8_t> layerPriority;
    std::vector<std::uint8_t> visibilityMask;

    std::vector<DepthSortEntry> visibleSortBuffer;
    std::vector<DepthSortEntry> radixScratchBuffer;
    std::vector<GpuSpriteInstance> gpuUploadInstances;

    void ReserveCapacity(std::size_t maxSprites);
    void ClearSprites() noexcept;
};

// EN: Quantize layer priority and isometric Y depth into a monotonic 32-bit sort key
// ES: Cuantiza prioridad de capa y profundidad Y isométrica en una clave de 32 bits
[[nodiscard]] std::uint32_t EncodeIsoDepthKey(std::uint8_t layerPriority,
                                              float worldAnchorY,
                                              float depthBiasPx) noexcept;

// EN: O(N) 4-pass 8-bit LSD Radix Sort with zero per-frame heap allocations
// ES: Radix Sort LSD de 4 pasadas de 8 bits en O(N) sin asignaciones por frame
void RadixSortDepthEntries(std::vector<DepthSortEntry>& targetEntries,
                           std::vector<DepthSortEntry>& scratchEntries);

// EN: Perform CPU frustum culling, radix depth sort, and pack visible GPU instances
// ES: Ejecuta frustum culling en CPU, ordenamiento radix y empaqueta instancias visibles
void BuildVisibleSpriteBatch(SpriteWorldStorage& storage, const IsoCameraView2D& camera);

// EN: OpenGL shader & premultiplied-alpha Hi-Bit sprite renderer with analytical texel-aware AA
// ES: Renderizador OpenGL con shader analítico texel-aware AA y alfa premultiplicado
class IsoSpriteBatchGl {
public:
    IsoSpriteBatchGl() = default;
    ~IsoSpriteBatchGl();

    IsoSpriteBatchGl(const IsoSpriteBatchGl&) = delete;
    IsoSpriteBatchGl& operator=(const IsoSpriteBatchGl&) = delete;

    [[nodiscard]] bool InitializeGl();
    void ShutdownGl();
    [[nodiscard]] bool IsGlReady() const noexcept { return glReady_; }
    [[nodiscard]] bool IsAtlasReady() const noexcept { return atlasReady_; }

    // EN: Pack all full-resolution sprites into one static premultiplied-alpha GPU texture atlas
    // ES: Empaqueta todos los sprites en resolución completa en un único atlas estático en GPU
    [[nodiscard]] bool BuildSpriteAtlas(std::span<const PixelImage* const> sourceSprites);

    // EN: Render batched atlas sprites directly to native GPU viewport without CPU downscaling
    // ES: Renderiza el lote de sprites del atlas directamente en GPU sin reescalado en CPU
    void RenderAtlasBatch(std::span<const GpuAtlasQuadCmd> quads,
                          float roomZoomLevel,
                          int roomAnchorCanvasX,
                          int roomAnchorCanvasY,
                          bool renderCanvasSpaceOnly = false) const;

    // EN: Upload a premultiplied-alpha canvas to GPU and render with analytical texel AA
    // ES: Sube un lienzo con alfa premultiplicado a GPU y lo renderiza con AA analítico
    void RenderCanvasHiRes(const PixelCanvas& sourceCanvas,
                           RectInt targetViewportRect,
                           float roomZoomLevel,
                           int roomCenterOffsetX,
                           int roomCenterOffsetY);

private:
    bool glReady_{false};
    bool atlasReady_{false};
    unsigned int shaderProgram_{0U};
    unsigned int vertexShader_{0U};
    unsigned int fragmentShader_{0U};
    unsigned int atlasShaderProgram_{0U};
    unsigned int atlasVertexShader_{0U};
    unsigned int atlasFragmentShader_{0U};
    unsigned int roomTextureId_{0U};
    unsigned int atlasTextureId_{0U};
    unsigned int paperDollLutTextureId_{0U};
    int roomTexWidth_{0};
    int roomTexHeight_{0};
    int atlasWidth_{0};
    int atlasHeight_{0};
    int uniformAtlasSizeLoc_{-1};
    int uniformTexelBoundsLoc_{-1};
    int roomUniformTexLoc_{-1};
    int atlasUniformTexLoc_{-1};
    int atlasUniformSizeLoc_{-1};
    int atlasUniformLutTexLoc_{-1};
    int atlasUniformDollModeLoc_{-1};
    int atlasUniformLutRowALoc_{-1};
    int atlasUniformLutRowBLoc_{-1};
    int atlasUniformSplitVLoc_{-1};
    int atlasUniformShoeSplitVLoc_{-1};
    std::uint64_t lastRoomCanvasHash_{0ULL};
    std::vector<AtlasSpriteRegion> atlasRegions_;
    std::vector<std::uint8_t> premulScratchBytes_;
};

} // namespace PixelDesk
