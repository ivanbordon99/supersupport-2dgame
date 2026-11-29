#include "PlatformGL.hpp"

namespace PixelDesk {

#ifdef _WIN32
namespace WinGL {

PfnGlActiveTexture activeTexture = nullptr;
PfnGlAttachShader attachShader = nullptr;
PfnGlCompileShader compileShader = nullptr;
PfnGlCreateProgram createProgram = nullptr;
PfnGlCreateShader createShader = nullptr;
PfnGlDeleteProgram deleteProgram = nullptr;
PfnGlDeleteShader deleteShader = nullptr;
PfnGlGetProgramiv getProgramiv = nullptr;
PfnGlGetShaderiv getShaderiv = nullptr;
PfnGlGetUniformLocation getUniformLocation = nullptr;
PfnGlLinkProgram linkProgram = nullptr;
PfnGlShaderSource shaderSource = nullptr;
PfnGlUniform1f uniform1f = nullptr;
PfnGlUniform1i uniform1i = nullptr;
PfnGlUniform2f uniform2f = nullptr;
PfnGlUniform4f uniform4f = nullptr;
PfnGlUseProgram useProgram = nullptr;

namespace {

// EN: Resolve OpenGL entry point from WGL or fallback to opengl32.dll for GL 1.2/1.3 symbols
// ES: Resuelve punto de entrada OpenGL desde WGL o desde opengl32.dll como respaldo
template <typename FuncType>
bool LoadGlProc(FuncType& targetPtr, const char* procName, HMODULE openGlModule) noexcept {
    PROC rawProc = wglGetProcAddress(procName);
    const std::ptrdiff_t addrValue = reinterpret_cast<std::ptrdiff_t>(rawProc);
    if (rawProc == nullptr || addrValue == 1 || addrValue == 2 || addrValue == 3 || addrValue == -1) {
        if (openGlModule != nullptr) {
            rawProc = GetProcAddress(openGlModule, procName);
        } else {
            rawProc = nullptr;
        }
    }
    targetPtr = reinterpret_cast<FuncType>(rawProc);
    return targetPtr != nullptr;
}

} // namespace

} // namespace WinGL

bool InitializeOpenGLExtensions() noexcept {
    // EN: Load all GL 1.3/2.0 shader entry points required by PaletteShader and IsoSpriteBatch
    // ES: Carga todos los puntos de entrada GL 1.3/2.0 requeridos por PaletteShader e IsoSpriteBatch
    HMODULE openGlModule = GetModuleHandleA("opengl32.dll");
    bool allLoaded = true;
    allLoaded = WinGL::LoadGlProc(WinGL::activeTexture, "glActiveTexture", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::attachShader, "glAttachShader", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::compileShader, "glCompileShader", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::createProgram, "glCreateProgram", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::createShader, "glCreateShader", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::deleteProgram, "glDeleteProgram", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::deleteShader, "glDeleteShader", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::getProgramiv, "glGetProgramiv", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::getShaderiv, "glGetShaderiv", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::getUniformLocation, "glGetUniformLocation", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::linkProgram, "glLinkProgram", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::shaderSource, "glShaderSource", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::uniform1f, "glUniform1f", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::uniform1i, "glUniform1i", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::uniform2f, "glUniform2f", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::uniform4f, "glUniform4f", openGlModule) && allLoaded;
    allLoaded = WinGL::LoadGlProc(WinGL::useProgram, "glUseProgram", openGlModule) && allLoaded;
    return allLoaded;
}
#else
bool InitializeOpenGLExtensions() noexcept {
    // EN: Linux links directly against libGL with GL_GLEXT_PROTOTYPES
    // ES: Linux enlaza directamente contra libGL con GL_GLEXT_PROTOTYPES
    return true;
}
#endif

} // namespace PixelDesk
