#include "IsoSpriteBatch.hpp"
#include "PixelCanvas.hpp"
#include "PlatformGL.hpp"

#include <algorithm>
#include <array>
#include <cstring>

namespace PixelDesk {

namespace {

const char* kIsoSpriteVertexShader = R"GLSL(
#version 120
varying vec2 fragTexelCoord;
uniform vec2 uniformAtlasSize;
void main() {
    fragTexelCoord = gl_MultiTexCoord0.xy * uniformAtlasSize;
    gl_Position = gl_Vertex;
}
)GLSL";

// EN: Analytical texel-aware anti-aliased sampling with premultiplied alpha & atlas clamping
// ES: Muestreo analítico consciente del texel con alfa premultiplicado y clamp anti-bleeding
const char* kIsoSpriteFragmentShader = R"GLSL(
#version 120
uniform sampler2D uniformAtlasTex;
uniform vec2 uniformAtlasSize;
uniform vec4 uniformTexelClamp;
varying vec2 fragTexelCoord;

void main() {
    vec2 texelDeriv = max(fwidth(fragTexelCoord), vec2(0.0001));
    vec2 nearestEdge = floor(fragTexelCoord + 0.5);
    vec2 distToEdge = fragTexelCoord - nearestEdge;
    vec2 smoothOffset = clamp(distToEdge / texelDeriv, -0.5, 0.5);
    vec2 sampleTexel = nearestEdge + smoothOffset;

    vec2 clampedTexel = clamp(sampleTexel, uniformTexelClamp.xy, uniformTexelClamp.zw);
    vec2 finalUv = clampedTexel / uniformAtlasSize;

    vec4 sampledPremul = texture2D(uniformAtlasTex, finalUv);
    if (sampledPremul.a <= 0.004) {
        discard;
    }
    gl_FragColor = sampledPremul;
}
)GLSL";

// EN: Analytical texel-aware AA shader with premultiplied alpha for crisp, non-blurry atlas sprites
// ES: Shader analítico texel-aware AA con alfa premultiplicado para sprites nítidos sin borrosidad
const char* kAtlasSpriteVertexShader = R"GLSL(
#version 120
varying vec2 fragTexelCoord;
varying vec4 fragTintColor;
uniform vec2 uniformAtlasSize;
void main() {
    fragTexelCoord = gl_MultiTexCoord0.xy * uniformAtlasSize;
    fragTintColor = gl_Color;
    gl_Position = gl_Vertex;
}
)GLSL";

const char* kAtlasSpriteFragmentShader = R"GLSL(
#version 120
uniform sampler2D uniformAtlasTex;
uniform vec2 uniformAtlasSize;
varying vec2 fragTexelCoord;
varying vec4 fragTintColor;
void main() {
    vec2 texelDeriv = max(fwidth(fragTexelCoord), vec2(0.0001));
    float maxDeriv = max(texelDeriv.x, texelDeriv.y);
    vec2 sampleTexel = fragTexelCoord;
    if (maxDeriv < 1.0) {
        vec2 nearestEdge = floor(fragTexelCoord + 0.5);
        vec2 distToEdge = fragTexelCoord - nearestEdge;
        sampleTexel = nearestEdge + clamp(distToEdge / texelDeriv, -0.5, 0.5);
    }
    vec4 sampledPremul = texture2D(uniformAtlasTex, sampleTexel / uniformAtlasSize);
    if (sampledPremul.a <= 0.004) {
        discard;
    }
    gl_FragColor = vec4(sampledPremul.rgb * fragTintColor.rgb, sampledPremul.a) * fragTintColor.a;
}
)GLSL";

[[nodiscard]] GLuint CompileGlShader(const GLenum shaderType, const char* sourceCode) {
    const GLuint shaderObj = glCreateShader(shaderType);
    if (shaderObj == 0U) {
        return 0U;
    }
    glShaderSource(shaderObj, 1, &sourceCode, nullptr);
    glCompileShader(shaderObj);
    GLint compileStatus = GL_FALSE;
    glGetShaderiv(shaderObj, GL_COMPILE_STATUS, &compileStatus);
    if (compileStatus != GL_TRUE) {
        glDeleteShader(shaderObj);
        return 0U;
    }
    return shaderObj;
}

} // namespace

void SpriteWorldStorage::ReserveCapacity(const std::size_t maxSprites) {
    worldPosX.reserve(maxSprites);
    worldPosY.reserve(maxSprites);
    halfExtentX.reserve(maxSprites);
    halfExtentY.reserve(maxSprites);
    spriteWidth.reserve(maxSprites);
    spriteHeight.reserve(maxSprites);
    depthBiasPx.reserve(maxSprites);
    atlasMinTexelX.reserve(maxSprites);
    atlasMinTexelY.reserve(maxSprites);
    atlasMaxTexelX.reserve(maxSprites);
    atlasMaxTexelY.reserve(maxSprites);
    packedTintRgba.reserve(maxSprites);
    layerPriority.reserve(maxSprites);
    visibilityMask.reserve(maxSprites);
    visibleSortBuffer.reserve(maxSprites);
    radixScratchBuffer.reserve(maxSprites);
    gpuUploadInstances.reserve(maxSprites);
}

void SpriteWorldStorage::ClearSprites() noexcept {
    worldPosX.clear();
    worldPosY.clear();
    halfExtentX.clear();
    halfExtentY.clear();
    spriteWidth.clear();
    spriteHeight.clear();
    depthBiasPx.clear();
    atlasMinTexelX.clear();
    atlasMinTexelY.clear();
    atlasMaxTexelX.clear();
    atlasMaxTexelY.clear();
    packedTintRgba.clear();
    layerPriority.clear();
    visibilityMask.clear();
}

std::uint32_t EncodeIsoDepthKey(const std::uint8_t layerPriority,
                                const float worldAnchorY,
                                const float depthBiasPx) noexcept {
    constexpr float kDepthOriginOffset = 65536.0F;
    constexpr float kDepthSubpixelScale = 16.0F;
    const float shiftedDepth = (worldAnchorY + depthBiasPx + kDepthOriginOffset) * kDepthSubpixelScale;
    const std::uint32_t quantizedY = static_cast<std::uint32_t>(
        std::clamp(shiftedDepth, 0.0F, 16777215.0F));
    return (static_cast<std::uint32_t>(layerPriority) << 24U) | (quantizedY & 0x00FFFFFFU);
}

void RadixSortDepthEntries(std::vector<DepthSortEntry>& targetEntries,
                           std::vector<DepthSortEntry>& scratchEntries) {
    const std::size_t itemCount = targetEntries.size();
    if (itemCount <= 1U) {
        return;
    }
    scratchEntries.resize(itemCount);
    std::array<std::size_t, 256U> bucketCounts{};

    for (std::uint32_t shiftBits = 0U; shiftBits < 32U; shiftBits += 8U) {
        bucketCounts.fill(0U);
        for (std::size_t itemIndex = 0U; itemIndex < itemCount; ++itemIndex) {
            const std::uint32_t bucketId = (targetEntries[itemIndex].depthSortKey >> shiftBits) & 0xFFU;
            ++bucketCounts[bucketId];
        }
        std::size_t runningOffset = 0U;
        for (std::size_t bucketIndex = 0U; bucketIndex < 256U; ++bucketIndex) {
            const std::size_t currentCount = bucketCounts[bucketIndex];
            bucketCounts[bucketIndex] = runningOffset;
            runningOffset += currentCount;
        }
        for (std::size_t itemIndex = 0U; itemIndex < itemCount; ++itemIndex) {
            const DepthSortEntry& currentEntry = targetEntries[itemIndex];
            const std::uint32_t bucketId = (currentEntry.depthSortKey >> shiftBits) & 0xFFU;
            scratchEntries[bucketCounts[bucketId]++] = currentEntry;
        }
        targetEntries.swap(scratchEntries);
    }
}

void BuildVisibleSpriteBatch(SpriteWorldStorage& storage, const IsoCameraView2D& camera) {
    const float safeZoom = std::max(0.05F, camera.zoomFactor);
    const float halfViewWorldW = (camera.viewportWidthPx * 0.5F) / safeZoom;
    const float halfViewWorldH = (camera.viewportHeightPx * 0.5F) / safeZoom;
    const float viewMinX = camera.centerWorldX - halfViewWorldW;
    const float viewMaxX = camera.centerWorldX + halfViewWorldW;
    const float viewMinY = camera.centerWorldY - halfViewWorldH;
    const float viewMaxY = camera.centerWorldY + halfViewWorldH;

    storage.visibleSortBuffer.clear();
    const std::size_t totalSprites = storage.worldPosX.size();

    for (std::size_t spriteIndex = 0U; spriteIndex < totalSprites; ++spriteIndex) {
        if (storage.visibilityMask[spriteIndex] == 0U) {
            continue;
        }
        const float posX = storage.worldPosX[spriteIndex];
        const float posY = storage.worldPosY[spriteIndex];
        const float extX = storage.halfExtentX[spriteIndex];
        const float extY = storage.halfExtentY[spriteIndex];

        if ((posX + extX) < viewMinX || (posX - extX) > viewMaxX ||
            (posY + extY) < viewMinY || (posY - extY) > viewMaxY) {
            continue;
        }

        const std::uint32_t sortKey = EncodeIsoDepthKey(
            storage.layerPriority[spriteIndex], posY, storage.depthBiasPx[spriteIndex]);
        storage.visibleSortBuffer.push_back(DepthSortEntry{
            sortKey, static_cast<std::uint32_t>(spriteIndex)});
    }

    RadixSortDepthEntries(storage.visibleSortBuffer, storage.radixScratchBuffer);

    storage.gpuUploadInstances.clear();
    storage.gpuUploadInstances.resize(storage.visibleSortBuffer.size());
    for (std::size_t drawOrder = 0U; drawOrder < storage.visibleSortBuffer.size(); ++drawOrder) {
        const std::size_t sourceIndex = storage.visibleSortBuffer[drawOrder].spriteIndex;
        storage.gpuUploadInstances[drawOrder] = GpuSpriteInstance{
            storage.worldPosX[sourceIndex],
            storage.worldPosY[sourceIndex],
            storage.spriteWidth[sourceIndex],
            storage.spriteHeight[sourceIndex],
            storage.atlasMinTexelX[sourceIndex],
            storage.atlasMinTexelY[sourceIndex],
            storage.atlasMaxTexelX[sourceIndex],
            storage.atlasMaxTexelY[sourceIndex],
            storage.packedTintRgba[sourceIndex],
            0U
        };
    }
}

IsoSpriteBatchGl::~IsoSpriteBatchGl() {
    ShutdownGl();
}

bool IsoSpriteBatchGl::InitializeGl() {
    if (glReady_) {
        return true;
    }

    vertexShader_ = CompileGlShader(GL_VERTEX_SHADER, kIsoSpriteVertexShader);
    fragmentShader_ = CompileGlShader(GL_FRAGMENT_SHADER, kIsoSpriteFragmentShader);
    if (vertexShader_ == 0U || fragmentShader_ == 0U) {
        ShutdownGl();
        return false;
    }

    shaderProgram_ = glCreateProgram();
    glAttachShader(shaderProgram_, vertexShader_);
    glAttachShader(shaderProgram_, fragmentShader_);
    glLinkProgram(shaderProgram_);

    GLint linkStatus = GL_FALSE;
    glGetProgramiv(shaderProgram_, GL_LINK_STATUS, &linkStatus);
    if (linkStatus != GL_TRUE) {
        ShutdownGl();
        return false;
    }

    uniformAtlasSizeLoc_ = glGetUniformLocation(shaderProgram_, "uniformAtlasSize");
    uniformTexelBoundsLoc_ = glGetUniformLocation(shaderProgram_, "uniformTexelClamp");
    roomUniformTexLoc_ = glGetUniformLocation(shaderProgram_, "uniformAtlasTex");

    atlasVertexShader_ = CompileGlShader(GL_VERTEX_SHADER, kAtlasSpriteVertexShader);
    atlasFragmentShader_ = CompileGlShader(GL_FRAGMENT_SHADER, kAtlasSpriteFragmentShader);
    if (atlasVertexShader_ != 0U && atlasFragmentShader_ != 0U) {
        atlasShaderProgram_ = glCreateProgram();
        glAttachShader(atlasShaderProgram_, atlasVertexShader_);
        glAttachShader(atlasShaderProgram_, atlasFragmentShader_);
        glLinkProgram(atlasShaderProgram_);
        GLint atlasLinkStatus = GL_FALSE;
        glGetProgramiv(atlasShaderProgram_, GL_LINK_STATUS, &atlasLinkStatus);
        if (atlasLinkStatus != GL_TRUE) {
            glDeleteProgram(atlasShaderProgram_);
            atlasShaderProgram_ = 0U;
        } else {
            atlasUniformTexLoc_ = glGetUniformLocation(atlasShaderProgram_, "uniformAtlasTex");
            atlasUniformSizeLoc_ = glGetUniformLocation(atlasShaderProgram_, "uniformAtlasSize");
        }
    }

    glGenTextures(1, &roomTextureId_);
    glBindTexture(GL_TEXTURE_2D, roomTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);

    glReady_ = true;
    return true;
}

void IsoSpriteBatchGl::ShutdownGl() {
    if (atlasTextureId_ != 0U) {
        glDeleteTextures(1, &atlasTextureId_);
        atlasTextureId_ = 0U;
    }
    if (roomTextureId_ != 0U) {
        glDeleteTextures(1, &roomTextureId_);
        roomTextureId_ = 0U;
    }
    if (atlasShaderProgram_ != 0U) {
        glDeleteProgram(atlasShaderProgram_);
        atlasShaderProgram_ = 0U;
    }
    if (atlasVertexShader_ != 0U) {
        glDeleteShader(atlasVertexShader_);
        atlasVertexShader_ = 0U;
    }
    if (atlasFragmentShader_ != 0U) {
        glDeleteShader(atlasFragmentShader_);
        atlasFragmentShader_ = 0U;
    }
    if (shaderProgram_ != 0U) {
        glDeleteProgram(shaderProgram_);
        shaderProgram_ = 0U;
    }
    if (vertexShader_ != 0U) {
        glDeleteShader(vertexShader_);
        vertexShader_ = 0U;
    }
    if (fragmentShader_ != 0U) {
        glDeleteShader(fragmentShader_);
        fragmentShader_ = 0U;
    }
    roomTexWidth_ = 0;
    roomTexHeight_ = 0;
    lastRoomCanvasHash_ = 0ULL;
    roomUniformTexLoc_ = -1;
    atlasUniformTexLoc_ = -1;
    atlasUniformSizeLoc_ = -1;
    atlasWidth_ = 0;
    atlasHeight_ = 0;
    atlasReady_ = false;
    atlasRegions_.clear();
    glReady_ = false;
}

bool IsoSpriteBatchGl::BuildSpriteAtlas(const std::span<const PixelImage* const> sourceSprites) {
    if (!glReady_) {
        return false;
    }

    // EN: Shelf-pack all valid sprites with 2px transparent padding to prevent UV bleeding
    // ES: Empaqueta todos los sprites válidos por filas con 2px de margen transparente anti-bleeding
    constexpr int kAtlasPad = 2;
    constexpr int kMaxAtlasWidth = 2048;
    atlasRegions_.assign(sourceSprites.size(), AtlasSpriteRegion{});

    int cursorX = kAtlasPad;
    int cursorY = kAtlasPad;
    int shelfHeight = 0;
    int usedWidth = kAtlasPad;

    for (std::size_t idx = 0U; idx < sourceSprites.size(); ++idx) {
        const PixelImage* img = sourceSprites[idx];
        if (img == nullptr || !img->IsValid()) {
            continue;
        }
        if (cursorX + img->imageWidth + kAtlasPad > kMaxAtlasWidth) {
            cursorX = kAtlasPad;
            cursorY += shelfHeight + kAtlasPad;
            shelfHeight = 0;
        }
        atlasRegions_[idx] = AtlasSpriteRegion{cursorX, cursorY, img->imageWidth, img->imageHeight, true};
        cursorX += img->imageWidth + kAtlasPad;
        usedWidth = std::max(usedWidth, cursorX);
        shelfHeight = std::max(shelfHeight, img->imageHeight);
    }

    const int rawHeight = cursorY + shelfHeight + kAtlasPad;
    int pow2Width = 64;
    while (pow2Width < usedWidth) {
        pow2Width *= 2;
    }
    int pow2Height = 64;
    while (pow2Height < rawHeight) {
        pow2Height *= 2;
    }

    std::vector<std::uint8_t> atlasPixels(
        static_cast<std::size_t>(pow2Width) * static_cast<std::size_t>(pow2Height) * 4U, 0U);

    for (std::size_t idx = 0U; idx < sourceSprites.size(); ++idx) {
        const AtlasSpriteRegion& region = atlasRegions_[idx];
        if (!region.valid) {
            continue;
        }
        const PixelImage* img = sourceSprites[idx];
        for (int row = 0; row < img->imageHeight; ++row) {
            const std::size_t srcRowOffset = static_cast<std::size_t>(row) * static_cast<std::size_t>(img->imageWidth);
            const std::size_t dstRowOffset = (static_cast<std::size_t>(region.texelY + row) *
                                              static_cast<std::size_t>(pow2Width) +
                                              static_cast<std::size_t>(region.texelX)) * 4U;
            for (int col = 0; col < img->imageWidth; ++col) {
                const ColorRGBA px = img->pixelData[srcRowOffset + static_cast<std::size_t>(col)];
                const std::size_t dstByte = dstRowOffset + static_cast<std::size_t>(col) * 4U;
                const std::uint32_t alphaVal = px.alpha;
                if (alphaVal == 255U) {
                    atlasPixels[dstByte + 0U] = px.red;
                    atlasPixels[dstByte + 1U] = px.green;
                    atlasPixels[dstByte + 2U] = px.blue;
                    atlasPixels[dstByte + 3U] = 255U;
                } else if (alphaVal > 0U) {
                    atlasPixels[dstByte + 0U] = static_cast<std::uint8_t>((px.red * alphaVal) / 255U);
                    atlasPixels[dstByte + 1U] = static_cast<std::uint8_t>((px.green * alphaVal) / 255U);
                    atlasPixels[dstByte + 2U] = static_cast<std::uint8_t>((px.blue * alphaVal) / 255U);
                    atlasPixels[dstByte + 3U] = static_cast<std::uint8_t>(alphaVal);
                }
            }
        }
    }

    if (atlasTextureId_ == 0U) {
        glGenTextures(1, &atlasTextureId_);
    }
    glBindTexture(GL_TEXTURE_2D, atlasTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, pow2Width, pow2Height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, atlasPixels.data());

    atlasWidth_ = pow2Width;
    atlasHeight_ = pow2Height;
    atlasReady_ = true;
    return true;
}

void IsoSpriteBatchGl::RenderAtlasBatch(const std::span<const GpuAtlasQuadCmd> quads,
                                        const float roomZoomLevel,
                                        const int roomAnchorCanvasX,
                                        const int roomAnchorCanvasY,
                                        const bool renderCanvasSpaceOnly) const {
    if (!glReady_ || !atlasReady_ || atlasTextureId_ == 0U || quads.empty() ||
        atlasWidth_ <= 0 || atlasHeight_ <= 0) {
        return;
    }

    const float invAtlasW = 1.0F / static_cast<float>(atlasWidth_);
    const float invAtlasH = 1.0F / static_cast<float>(atlasHeight_);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasTextureId_);
    if (atlasShaderProgram_ != 0U) {
        glUseProgram(atlasShaderProgram_);
        glUniform1i(atlasUniformTexLoc_, 0);
        glUniform2f(atlasUniformSizeLoc_,
                    static_cast<float>(atlasWidth_), static_cast<float>(atlasHeight_));
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    if (renderCanvasSpaceOnly) {
        glDisable(GL_DEPTH_TEST);
    } else {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_TRUE);
    }

    glBegin(GL_QUADS);
    for (const GpuAtlasQuadCmd& cmd : quads) {
        if (cmd.isCanvasSpace != renderCanvasSpaceOnly) {
            continue;
        }
        if (cmd.atlasSpriteId < 0 || static_cast<std::size_t>(cmd.atlasSpriteId) >= atlasRegions_.size()) {
            continue;
        }
        const AtlasSpriteRegion& region = atlasRegions_[static_cast<std::size_t>(cmd.atlasSpriteId)];
        if (!region.valid) {
            continue;
        }

        const float rightH = (cmd.rightHeightLogical > 0.0F) ? cmd.rightHeightLogical : cmd.heightLogical;
        const float leftCanvas = cmd.isCanvasSpace
            ? cmd.roomOriginRelX
            : (static_cast<float>(roomAnchorCanvasX) + (cmd.roomOriginRelX - 140.0F) * roomZoomLevel);
        const float rightCanvas = leftCanvas + cmd.widthLogical * (cmd.isCanvasSpace ? 1.0F : roomZoomLevel);
        const float topLeftCanvas = cmd.isCanvasSpace
            ? cmd.roomOriginRelY
            : (static_cast<float>(roomAnchorCanvasY) + (cmd.roomOriginRelY - 140.0F) * roomZoomLevel);
        const float bottomLeftCanvas = topLeftCanvas + cmd.heightLogical * (cmd.isCanvasSpace ? 1.0F : roomZoomLevel);
        const float topRightCanvas = topLeftCanvas + cmd.rightEdgeDeltaY * (cmd.isCanvasSpace ? 1.0F : roomZoomLevel);
        const float bottomRightCanvas = topRightCanvas + rightH * (cmd.isCanvasSpace ? 1.0F : roomZoomLevel);

        const float ndcLeft = (leftCanvas / static_cast<float>(kCanvasWidth)) * 2.0F - 1.0F;
        const float ndcRight = (rightCanvas / static_cast<float>(kCanvasWidth)) * 2.0F - 1.0F;
        const float ndcTopLeft = 1.0F - (topLeftCanvas / static_cast<float>(kCanvasHeight)) * 2.0F;
        const float ndcBottomLeft = 1.0F - (bottomLeftCanvas / static_cast<float>(kCanvasHeight)) * 2.0F;
        const float ndcTopRight = 1.0F - (topRightCanvas / static_cast<float>(kCanvasHeight)) * 2.0F;
        const float ndcBottomRight = 1.0F - (bottomRightCanvas / static_cast<float>(kCanvasHeight)) * 2.0F;

        const float insetX = cmd.clampHorizontalUv ? 0.5F : 0.0F;
        const float uvLeft = (static_cast<float>(region.texelX) + insetX) * invAtlasW;
        const float uvRight = (static_cast<float>(region.texelX + region.width) - insetX) * invAtlasW;
        const float uvTop = static_cast<float>(region.texelY) * invAtlasH;
        const float uvBottom = static_cast<float>(region.texelY + region.height) * invAtlasH;

        glColor4f(static_cast<float>(cmd.tint.red) / 255.0F,
                  static_cast<float>(cmd.tint.green) / 255.0F,
                  static_cast<float>(cmd.tint.blue) / 255.0F,
                  static_cast<float>(cmd.tint.alpha) / 255.0F);
        glTexCoord2f(uvLeft, uvBottom);  glVertex3f(ndcLeft, ndcBottomLeft, cmd.leftNdcZ);
        glTexCoord2f(uvRight, uvBottom); glVertex3f(ndcRight, ndcBottomRight, cmd.rightNdcZ);
        glTexCoord2f(uvRight, uvTop);    glVertex3f(ndcRight, ndcTopRight, cmd.rightNdcZ);
        glTexCoord2f(uvLeft, uvTop);     glVertex3f(ndcLeft, ndcTopLeft, cmd.leftNdcZ);
    }
    glEnd();

    glColor4f(1.0F, 1.0F, 1.0F, 1.0F);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    if (atlasShaderProgram_ != 0U) {
        glUseProgram(0U);
    }
}

void IsoSpriteBatchGl::RenderCanvasHiRes(const PixelCanvas& sourceCanvas,
                                         const RectInt targetViewportRect,
                                         const float roomZoomLevel,
                                         const int roomCenterOffsetX,
                                         const int roomCenterOffsetY) {
    if (!glReady_ || roomTextureId_ == 0U || shaderProgram_ == 0U) {
        return;
    }

    const int texW = sourceCanvas.GetWidth();
    const int texH = sourceCanvas.GetHeight();
    if (texW <= 0 || texH <= 0) {
        return;
    }

    // EN: Hash source RGBA buffer to skip CPU premultiplication & GPU upload when room canvas is unchanged
    // ES: Hashea el buffer RGBA origen para omitir premultiplicación CPU y subida GPU si el lienzo no cambió
    const std::size_t totalBytes = static_cast<std::size_t>(texW) * static_cast<std::size_t>(texH) * 4U;
    const std::uint8_t* srcBytes = sourceCanvas.GetRawRgbaData();
    std::uint64_t canvasHash = 14695981039346656037ULL;
    const std::size_t wordCount = totalBytes / sizeof(std::uint64_t);
    for (std::size_t wordIdx = 0U; wordIdx < wordCount; ++wordIdx) {
        std::uint64_t wordVal = 0ULL;
        std::memcpy(&wordVal, srcBytes + wordIdx * sizeof(std::uint64_t), sizeof(std::uint64_t));
        canvasHash ^= wordVal;
        canvasHash *= 1099511628211ULL;
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, roomTextureId_);
    if (texW != roomTexWidth_ || texH != roomTexHeight_ || canvasHash != lastRoomCanvasHash_) {
        premulScratchBytes_.resize(totalBytes);
        for (std::size_t byteIdx = 0U; byteIdx < totalBytes; byteIdx += 4U) {
            const std::uint32_t alphaVal = srcBytes[byteIdx + 3U];
            if (alphaVal == 255U) {
                premulScratchBytes_[byteIdx + 0U] = srcBytes[byteIdx + 0U];
                premulScratchBytes_[byteIdx + 1U] = srcBytes[byteIdx + 1U];
                premulScratchBytes_[byteIdx + 2U] = srcBytes[byteIdx + 2U];
                premulScratchBytes_[byteIdx + 3U] = 255U;
            } else if (alphaVal == 0U) {
                premulScratchBytes_[byteIdx + 0U] = 0U;
                premulScratchBytes_[byteIdx + 1U] = 0U;
                premulScratchBytes_[byteIdx + 2U] = 0U;
                premulScratchBytes_[byteIdx + 3U] = 0U;
            } else {
                premulScratchBytes_[byteIdx + 0U] = static_cast<std::uint8_t>((srcBytes[byteIdx + 0U] * alphaVal) / 255U);
                premulScratchBytes_[byteIdx + 1U] = static_cast<std::uint8_t>((srcBytes[byteIdx + 1U] * alphaVal) / 255U);
                premulScratchBytes_[byteIdx + 2U] = static_cast<std::uint8_t>((srcBytes[byteIdx + 2U] * alphaVal) / 255U);
                premulScratchBytes_[byteIdx + 3U] = static_cast<std::uint8_t>(alphaVal);
            }
        }
        if (texW != roomTexWidth_ || texH != roomTexHeight_) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, texW, texH, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, premulScratchBytes_.data());
            roomTexWidth_ = texW;
            roomTexHeight_ = texH;
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, texW, texH,
                            GL_RGBA, GL_UNSIGNED_BYTE, premulScratchBytes_.data());
        }
        lastRoomCanvasHash_ = canvasHash;
    }

    // EN: Project room quad in normalized canvas space directly to full GPU viewport
    // ES: Proyecta el quad de la habitación en espacio normalizado hacia el viewport GPU completo
    const float halfSizeCanvas = (static_cast<float>(texW) * 0.25F) * roomZoomLevel;
    const float leftCanvas = static_cast<float>(roomCenterOffsetX) - halfSizeCanvas;
    const float rightCanvas = static_cast<float>(roomCenterOffsetX) + halfSizeCanvas;
    const float topCanvas = static_cast<float>(roomCenterOffsetY) - halfSizeCanvas;
    const float bottomCanvas = static_cast<float>(roomCenterOffsetY) + halfSizeCanvas;

    const float ndcLeft = (leftCanvas / static_cast<float>(kCanvasWidth)) * 2.0F - 1.0F;
    const float ndcRight = (rightCanvas / static_cast<float>(kCanvasWidth)) * 2.0F - 1.0F;
    const float ndcTop = 1.0F - (topCanvas / static_cast<float>(kCanvasHeight)) * 2.0F;
    const float ndcBottom = 1.0F - (bottomCanvas / static_cast<float>(kCanvasHeight)) * 2.0F;

    glViewport(targetViewportRect.posX, targetViewportRect.posY,
               targetViewportRect.width, targetViewportRect.height);

    glUseProgram(shaderProgram_);
    glUniform1i(roomUniformTexLoc_, 0);
    glUniform2f(uniformAtlasSizeLoc_, static_cast<float>(texW), static_cast<float>(texH));
    glUniform4f(uniformTexelBoundsLoc_, 0.5F, 0.5F,
                static_cast<float>(texW) - 0.5F, static_cast<float>(texH) - 0.5F);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);

    // EN: Place the hi-res floor canvas behind GPU atlas walls/objects (ndcZ in [-0.90, 0.85])
    // ES: Ubica el lienzo hi-res del piso detrás de paredes y objetos GPU (ndcZ en [-0.90, 0.85])
    glBegin(GL_QUADS);
    glTexCoord2f(0.0F, 1.0F); glVertex3f(ndcLeft, ndcBottom, 0.95F);
    glTexCoord2f(1.0F, 1.0F); glVertex3f(ndcRight, ndcBottom, 0.95F);
    glTexCoord2f(1.0F, 0.0F); glVertex3f(ndcRight, ndcTop, 0.95F);
    glTexCoord2f(0.0F, 0.0F); glVertex3f(ndcLeft, ndcTop, 0.95F);
    glEnd();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(0U);
}

} // namespace PixelDesk
