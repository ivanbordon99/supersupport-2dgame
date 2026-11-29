#include "PaletteShader.hpp"

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glx.h>

#include <algorithm>
#include <array>
#include <vector>

namespace PixelDesk {

namespace {

constexpr int kPaletteLutWidth = 256;
constexpr int kPaletteLutCount = 3;

const char* kMapVertexShaderSource = R"GLSL(
#version 120
varying vec2 vTexCoord;
void main() {
    vTexCoord = gl_MultiTexCoord0.xy;
    gl_Position = gl_Vertex;
}
)GLSL";

const char* kMapFragmentShaderSource = R"GLSL(
#version 120
uniform sampler2D uMapTexture;
uniform sampler2D uPaletteLut;
uniform sampler2D uDebugTexture;
uniform sampler2D uRouteTexture;
uniform float uPaletteRow;
uniform float uDebugEnabled;
uniform vec2 uHoveredTile;
uniform vec2 uGridSize;
uniform float uZoomLevel;
varying vec2 vTexCoord;

void main() {
    if (vTexCoord.x < 0.0 || vTexCoord.x > 1.0 || vTexCoord.y < 0.0 || vTexCoord.y > 1.0) {
        gl_FragColor = vec4(0.06, 0.09, 0.16, 1.0);
        return;
    }

    vec4 baseSample = texture2D(uMapTexture, vTexCoord);
    float luminanceVal = dot(baseSample.rgb, vec3(0.299, 0.587, 0.114));
    vec4 paletteColor = texture2D(uPaletteLut, vec2(clamp(luminanceVal, 0.002, 0.998), uPaletteRow));
    vec3 finalRgb = paletteColor.rgb;

    if (uDebugEnabled > 0.5) {
        vec4 logicColor = texture2D(uDebugTexture, vTexCoord);
        finalRgb = mix(finalRgb, logicColor.rgb, logicColor.a * 0.65);

        vec2 gridPos = vTexCoord * uGridSize;
        vec2 cellFrac = fract(gridPos);
        vec2 cellCoord = floor(gridPos);

        // EN: Draw crisp 256x256 grid lines when zoomed in or moderately visible
        // ES: Dibuja líneas nítidas de la grilla 256x256 al hacer zoom
        float lineThickness = clamp(0.12 / max(uZoomLevel, 0.5), 0.025, 0.14);
        if (uZoomLevel >= 1.5 && (cellFrac.x < lineThickness || cellFrac.y < lineThickness)) {
            finalRgb = mix(finalRgb, vec3(0.95, 0.98, 1.0), 0.32);
        }

        // EN: Highlight the active logical cell under the mouse cursor
        // ES: Resalta la celda lógica activa bajo el cursor del ratón
        if (uHoveredTile.x >= 0.0 &&
            abs(cellCoord.x - uHoveredTile.x) < 0.5 &&
            abs(cellCoord.y - uHoveredTile.y) < 0.5) {
            float borderBand = (cellFrac.x < 0.14 || cellFrac.x > 0.86 ||
                                cellFrac.y < 0.14 || cellFrac.y > 0.86) ? 1.0 : 0.45;
            finalRgb = mix(finalRgb, vec3(1.0, 0.96, 0.18), borderBand);
        }
    }

    // EN: Composite GPS pins and computed routes cleanly on top
    // ES: Compone los pines GPS y rutas calculadas sobre el mapa
    vec4 routeSample = texture2D(uRouteTexture, vTexCoord);
    if (routeSample.a > 0.01) {
        finalRgb = mix(finalRgb, routeSample.rgb, routeSample.a);
    }

    gl_FragColor = vec4(finalRgb, 1.0);
}
)GLSL";

[[nodiscard]] std::vector<std::uint8_t> BuildPaletteLutData() {
    std::vector<std::uint8_t> lutBytes(
        static_cast<std::size_t>(kPaletteLutWidth) * kPaletteLutCount * 4U, 255U);

    auto writeEntry = [&](const int rowIndex, const int lumaIndex,
                          const std::uint8_t rVal, const std::uint8_t gVal, const std::uint8_t bVal) {
        const std::size_t offset =
            (static_cast<std::size_t>(rowIndex) * kPaletteLutWidth +
             static_cast<std::size_t>(lumaIndex)) * 4U;
        lutBytes[offset] = rVal;
        lutBytes[offset + 1U] = gVal;
        lutBytes[offset + 2U] = bVal;
        lutBytes[offset + 3U] = 255U;
    };

    auto lerpColor = [](const std::array<int, 3>& colA,
                        const std::array<int, 3>& colB,
                        const float factor,
                        std::uint8_t& outR, std::uint8_t& outG, std::uint8_t& outB) {
        const float clamped = std::clamp(factor, 0.0F, 1.0F);
        outR = static_cast<std::uint8_t>(std::clamp(
            static_cast<int>(colA[0] + (colB[0] - colA[0]) * clamped), 0, 255));
        outG = static_cast<std::uint8_t>(std::clamp(
            static_cast<int>(colA[1] + (colB[1] - colA[1]) * clamped), 0, 255));
        outB = static_cast<std::uint8_t>(std::clamp(
            static_cast<int>(colA[2] + (colB[2] - colA[2]) * clamped), 0, 255));
    };

    for (int luma = 0; luma < kPaletteLutWidth; ++luma) {
        std::uint8_t rVal = 0;
        std::uint8_t gVal = 0;
        std::uint8_t bVal = 0;

        // Palette 0: Daylight Urban (preserves pixel-art shading while tinting water, parks, and avenues)
        if (luma < 92) {
            lerpColor({26, 62, 112}, {74, 134, 196}, static_cast<float>(luma) / 92.0F, rVal, gVal, bVal);
        } else if (luma < 118) {
            lerpColor({118, 122, 126}, {168, 166, 158}, static_cast<float>(luma - 92) / 26.0F, rVal, gVal, bVal);
        } else if (luma < 138) {
            lerpColor({96, 148, 102}, {132, 184, 124}, static_cast<float>(luma - 118) / 20.0F, rVal, gVal, bVal);
        } else {
            lerpColor({178, 180, 174}, {246, 232, 192}, static_cast<float>(luma - 138) / 117.0F, rVal, gVal, bVal);
        }
        writeEntry(0, luma, rVal, gVal, bVal);

        // Palette 1: Night Neon (deep navy water, dark slate blocks, cyan/magenta lit roads)
        if (luma < 92) {
            lerpColor({10, 22, 58}, {22, 48, 96}, static_cast<float>(luma) / 92.0F, rVal, gVal, bVal);
        } else if (luma < 118) {
            lerpColor({34, 38, 62}, {56, 64, 96}, static_cast<float>(luma - 92) / 26.0F, rVal, gVal, bVal);
        } else if (luma < 138) {
            lerpColor({24, 98, 92}, {44, 148, 134}, static_cast<float>(luma - 118) / 20.0F, rVal, gVal, bVal);
        } else {
            lerpColor({56, 172, 232}, {244, 122, 196}, static_cast<float>(luma - 138) / 117.0F, rVal, gVal, bVal);
        }
        writeEntry(1, luma, rVal, gVal, bVal);

        // Palette 2: Tactical Thermal (radar dark blue, olive blocks, amber/white-hot roads)
        if (luma < 92) {
            lerpColor({8, 18, 32}, {20, 44, 62}, static_cast<float>(luma) / 92.0F, rVal, gVal, bVal);
        } else if (luma < 118) {
            lerpColor({46, 64, 52}, {74, 96, 72}, static_cast<float>(luma - 92) / 26.0F, rVal, gVal, bVal);
        } else if (luma < 138) {
            lerpColor({48, 124, 108}, {86, 162, 132}, static_cast<float>(luma - 118) / 20.0F, rVal, gVal, bVal);
        } else {
            lerpColor({220, 126, 42}, {255, 244, 186}, static_cast<float>(luma - 138) / 117.0F, rVal, gVal, bVal);
        }
        writeEntry(2, luma, rVal, gVal, bVal);
    }
    return lutBytes;
}

[[nodiscard]] GLuint CompileShaderStage(const GLenum shaderType, const char* sourcePtr) {
    const GLuint shaderId = glCreateShader(shaderType);
    if (shaderId == 0) {
        return 0;
    }
    glShaderSource(shaderId, 1, &sourcePtr, nullptr);
    glCompileShader(shaderId);
    GLint compileOk = GL_FALSE;
    glGetShaderiv(shaderId, GL_COMPILE_STATUS, &compileOk);
    if (compileOk != GL_TRUE) {
        glDeleteShader(shaderId);
        return 0;
    }
    return shaderId;
}

} // namespace

PaletteShader::~PaletteShader() {
    ShutdownGl();
}

bool PaletteShader::InitializeGl() {
    if (glInitialized_) {
        return true;
    }

    vertexShader_ = CompileShaderStage(GL_VERTEX_SHADER, kMapVertexShaderSource);
    fragmentShader_ = CompileShaderStage(GL_FRAGMENT_SHADER, kMapFragmentShaderSource);
    if (vertexShader_ == 0 || fragmentShader_ == 0) {
        ShutdownGl();
        return false;
    }

    shaderProgram_ = glCreateProgram();
    glAttachShader(shaderProgram_, vertexShader_);
    glAttachShader(shaderProgram_, fragmentShader_);
    glLinkProgram(shaderProgram_);

    GLint linkOk = GL_FALSE;
    glGetProgramiv(shaderProgram_, GL_LINK_STATUS, &linkOk);
    if (linkOk != GL_TRUE) {
        ShutdownGl();
        return false;
    }

    locMapTexture_ = glGetUniformLocation(shaderProgram_, "uMapTexture");
    locPaletteLut_ = glGetUniformLocation(shaderProgram_, "uPaletteLut");
    locDebugTexture_ = glGetUniformLocation(shaderProgram_, "uDebugTexture");
    locRouteTexture_ = glGetUniformLocation(shaderProgram_, "uRouteTexture");
    locPaletteRow_ = glGetUniformLocation(shaderProgram_, "uPaletteRow");
    locDebugEnabled_ = glGetUniformLocation(shaderProgram_, "uDebugEnabled");
    locHoveredTile_ = glGetUniformLocation(shaderProgram_, "uHoveredTile");
    locGridSize_ = glGetUniformLocation(shaderProgram_, "uGridSize");
    locZoomLevel_ = glGetUniformLocation(shaderProgram_, "uZoomLevel");

    // EN: Create 256x3 palette LUT texture with GL_NEAREST (no blur, no mipmaps)
    // ES: Crea textura LUT de paletas 256x3 con GL_NEAREST (sin blur ni mipmaps)
    glGenTextures(1, &paletteLutTextureId_);
    glBindTexture(GL_TEXTURE_2D, paletteLutTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    const std::vector<std::uint8_t> lutPixels = BuildPaletteLutData();
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kPaletteLutWidth, kPaletteLutCount, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, lutPixels.data());

    // EN: Create base map texture and 256x256 logical debug overlay texture with GL_NEAREST
    // ES: Crea textura base del mapa y textura lógica de depuración 256x256 con GL_NEAREST
    glGenTextures(1, &mapTextureId_);
    glBindTexture(GL_TEXTURE_2D, mapTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenTextures(1, &debugOverlayTextureId_);
    glBindTexture(GL_TEXTURE_2D, debugOverlayTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenTextures(1, &routeOverlayTextureId_);
    glBindTexture(GL_TEXTURE_2D, routeOverlayTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glInitialized_ = true;
    return true;
}

void PaletteShader::ShutdownGl() noexcept {
    if (mapTextureId_ != 0) {
        glDeleteTextures(1, &mapTextureId_);
        mapTextureId_ = 0;
    }
    if (paletteLutTextureId_ != 0) {
        glDeleteTextures(1, &paletteLutTextureId_);
        paletteLutTextureId_ = 0;
    }
    if (debugOverlayTextureId_ != 0) {
        glDeleteTextures(1, &debugOverlayTextureId_);
        debugOverlayTextureId_ = 0;
    }
    if (routeOverlayTextureId_ != 0) {
        glDeleteTextures(1, &routeOverlayTextureId_);
        routeOverlayTextureId_ = 0;
    }
    if (shaderProgram_ != 0) {
        glDeleteProgram(shaderProgram_);
        shaderProgram_ = 0;
    }
    if (vertexShader_ != 0) {
        glDeleteShader(vertexShader_);
        vertexShader_ = 0;
    }
    if (fragmentShader_ != 0) {
        glDeleteShader(fragmentShader_);
        fragmentShader_ = 0;
    }
    glInitialized_ = false;
}

void PaletteShader::SyncFromMapEngine(const MapEngine& mapEngine) {
    if (!glInitialized_ || !mapEngine.IsLoaded()) {
        return;
    }
    if (uploadedMapVersion_ != mapEngine.GetTextureVersion()) {
        glBindTexture(GL_TEXTURE_2D, mapTextureId_);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     mapEngine.GetImageWidth(), mapEngine.GetImageHeight(), 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, mapEngine.GetRgbaPixels().data());
        uploadedMapVersion_ = mapEngine.GetTextureVersion();
    }
    if (uploadedLogicVersion_ != mapEngine.GetLogicalGridVersion()) {
        const std::vector<std::uint8_t> debugPixels = mapEngine.BuildLogicalDebugRgba();
        glBindTexture(GL_TEXTURE_2D, debugOverlayTextureId_);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     MapEngine::kMapGridWidth, MapEngine::kMapGridHeight, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, debugPixels.data());
        uploadedLogicVersion_ = mapEngine.GetLogicalGridVersion();
    }
    if (uploadedRouteVersion_ != mapEngine.GetRouteOverlayVersion()) {
        const std::vector<std::uint8_t> routePixels = mapEngine.BuildRouteOverlayRgba();
        glBindTexture(GL_TEXTURE_2D, routeOverlayTextureId_);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     MapEngine::kMapGridWidth, MapEngine::kMapGridHeight, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, routePixels.data());
        uploadedRouteVersion_ = mapEngine.GetRouteOverlayVersion();
    }
}

void PaletteShader::RenderMapQuad(const Camera2D& camera,
                                  const MapEngine& mapEngine,
                                  const MapPaletteKind activePalette,
                                  const RectInt& glViewportRect) const {
    if (!glInitialized_ || !mapEngine.IsLoaded() ||
        glViewportRect.width <= 0 || glViewportRect.height <= 0) {
        return;
    }

    const NormalizedUvRect uvRect = camera.ComputeVisibleUvRect();

    glEnable(GL_SCISSOR_TEST);
    glScissor(glViewportRect.posX, glViewportRect.posY,
              glViewportRect.width, glViewportRect.height);
    glViewport(glViewportRect.posX, glViewportRect.posY,
               glViewportRect.width, glViewportRect.height);

    glUseProgram(shaderProgram_);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mapTextureId_);
    glUniform1i(locMapTexture_, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, paletteLutTextureId_);
    glUniform1i(locPaletteLut_, 1);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, debugOverlayTextureId_);
    glUniform1i(locDebugTexture_, 2);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, routeOverlayTextureId_);
    glUniform1i(locRouteTexture_, 3);

    const float paletteRowNorm = (static_cast<float>(activePalette) + 0.5F) /
                                 static_cast<float>(kPaletteLutCount);
    glUniform1f(locPaletteRow_, paletteRowNorm);
    glUniform1f(locDebugEnabled_, mapEngine.IsDebugOverlayEnabled() ? 1.0F : 0.0F);
    const PointInt hovered = mapEngine.GetHoveredTile();
    glUniform2f(locHoveredTile_, static_cast<float>(hovered.posX), static_cast<float>(hovered.posY));
    glUniform2f(locGridSize_,
                static_cast<float>(MapEngine::kMapGridWidth),
                static_cast<float>(MapEngine::kMapGridHeight));
    glUniform1f(locZoomLevel_, camera.GetZoomLevel());

    // EN: Draw fullscreen quad inside the scissored map viewport with camera UV bounds
    // ES: Dibuja un quad dentro del viewport recortado del mapa con los límites UV de cámara
    glBegin(GL_QUADS);
    glTexCoord2f(uvRect.uvMinX, uvRect.uvMaxY); glVertex2f(-1.0F, -1.0F);
    glTexCoord2f(uvRect.uvMaxX, uvRect.uvMaxY); glVertex2f( 1.0F, -1.0F);
    glTexCoord2f(uvRect.uvMaxX, uvRect.uvMinY); glVertex2f( 1.0F,  1.0F);
    glTexCoord2f(uvRect.uvMinX, uvRect.uvMinY); glVertex2f(-1.0F,  1.0F);
    glEnd();

    glUseProgram(0);
    glActiveTexture(GL_TEXTURE0);
    glDisable(GL_SCISSOR_TEST);
}

} // namespace PixelDesk
