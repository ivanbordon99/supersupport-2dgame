#include "IsoSpriteBatch.hpp"
#include "PixelCanvas.hpp"

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>

#include <algorithm>
#include <array>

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
    if (roomTextureId_ != 0U) {
        glDeleteTextures(1, &roomTextureId_);
        roomTextureId_ = 0U;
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
    glReady_ = false;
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

    // EN: Convert RGBA buffer to Premultiplied Alpha to eliminate dark edge halos under GL_LINEAR
    // ES: Convierte el buffer RGBA a alfa premultiplicado para evitar halos oscuros con GL_LINEAR
    const std::size_t totalBytes = static_cast<std::size_t>(texW) * static_cast<std::size_t>(texH) * 4U;
    premulScratchBytes_.resize(totalBytes);
    const std::uint8_t* srcBytes = sourceCanvas.GetRawRgbaData();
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

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, roomTextureId_);
    if (texW != roomTexWidth_ || texH != roomTexHeight_) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, texW, texH, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, premulScratchBytes_.data());
        roomTexWidth_ = texW;
        roomTexHeight_ = texH;
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, texW, texH,
                        GL_RGBA, GL_UNSIGNED_BYTE, premulScratchBytes_.data());
    }

    // EN: Project room quad in normalized 640x360 canvas space directly to full GPU viewport
    // ES: Proyecta el quad de la habitación en espacio normalizado hacia el viewport GPU completo
    const float halfSizeCanvas = 140.0F * roomZoomLevel;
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
    glUniform1i(glGetUniformLocation(shaderProgram_, "uniformAtlasTex"), 0);
    glUniform2f(uniformAtlasSizeLoc_, static_cast<float>(texW), static_cast<float>(texH));
    glUniform4f(uniformTexelBoundsLoc_, 0.5F, 0.5F,
                static_cast<float>(texW) - 0.5F, static_cast<float>(texH) - 0.5F);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0F, 1.0F); glVertex2f(ndcLeft, ndcBottom);
    glTexCoord2f(1.0F, 1.0F); glVertex2f(ndcRight, ndcBottom);
    glTexCoord2f(1.0F, 0.0F); glVertex2f(ndcRight, ndcTop);
    glTexCoord2f(0.0F, 0.0F); glVertex2f(ndcLeft, ndcTop);
    glEnd();

    glDisable(GL_BLEND);
    glUseProgram(0U);
}

} // namespace PixelDesk
