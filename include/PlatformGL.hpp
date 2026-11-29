#pragma once

// EN: Cross-platform OpenGL 1.1 + 2.0 extension loader for Linux and Windows (WGL)
// ES: Cargador multiplataforma de OpenGL 1.1 + extensiones 2.0 para Linux y Windows (WGL)

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/gl.h>
#include <cstddef>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_TEXTURE_MAX_LEVEL
#define GL_TEXTURE_MAX_LEVEL 0x813D
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_TEXTURE1
#define GL_TEXTURE1 0x84C1
#endif
#ifndef GL_TEXTURE2
#define GL_TEXTURE2 0x84C2
#endif
#ifndef GL_TEXTURE3
#define GL_TEXTURE3 0x84C3
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif

namespace PixelDesk::WinGL {

using GlChar = char;
using GlSizeiPtr = std::ptrdiff_t;

using PfnGlActiveTexture = void(APIENTRY*)(GLenum textureUnit);
using PfnGlAttachShader = void(APIENTRY*)(GLuint programId, GLuint shaderId);
using PfnGlCompileShader = void(APIENTRY*)(GLuint shaderId);
using PfnGlCreateProgram = GLuint(APIENTRY*)();
using PfnGlCreateShader = GLuint(APIENTRY*)(GLenum shaderType);
using PfnGlDeleteProgram = void(APIENTRY*)(GLuint programId);
using PfnGlDeleteShader = void(APIENTRY*)(GLuint shaderId);
using PfnGlGetProgramiv = void(APIENTRY*)(GLuint programId, GLenum paramName, GLint* outParams);
using PfnGlGetShaderiv = void(APIENTRY*)(GLuint shaderId, GLenum paramName, GLint* outParams);
using PfnGlGetUniformLocation = GLint(APIENTRY*)(GLuint programId, const GlChar* uniformName);
using PfnGlLinkProgram = void(APIENTRY*)(GLuint programId);
using PfnGlShaderSource = void(APIENTRY*)(GLuint shaderId, GLsizei stringCount, const GlChar* const* sourceStrings, const GLint* stringLengths);
using PfnGlUniform1f = void(APIENTRY*)(GLint location, GLfloat valueZero);
using PfnGlUniform1i = void(APIENTRY*)(GLint location, GLint valueZero);
using PfnGlUniform2f = void(APIENTRY*)(GLint location, GLfloat valueZero, GLfloat valueOne);
using PfnGlUniform4f = void(APIENTRY*)(GLint location, GLfloat valueZero, GLfloat valueOne, GLfloat valueTwo, GLfloat valueThree);
using PfnGlUseProgram = void(APIENTRY*)(GLuint programId);

extern PfnGlActiveTexture activeTexture;
extern PfnGlAttachShader attachShader;
extern PfnGlCompileShader compileShader;
extern PfnGlCreateProgram createProgram;
extern PfnGlCreateShader createShader;
extern PfnGlDeleteProgram deleteProgram;
extern PfnGlDeleteShader deleteShader;
extern PfnGlGetProgramiv getProgramiv;
extern PfnGlGetShaderiv getShaderiv;
extern PfnGlGetUniformLocation getUniformLocation;
extern PfnGlLinkProgram linkProgram;
extern PfnGlShaderSource shaderSource;
extern PfnGlUniform1f uniform1f;
extern PfnGlUniform1i uniform1i;
extern PfnGlUniform2f uniform2f;
extern PfnGlUniform4f uniform4f;
extern PfnGlUseProgram useProgram;

} // namespace PixelDesk::WinGL

#define glActiveTexture PixelDesk::WinGL::activeTexture
#define glAttachShader PixelDesk::WinGL::attachShader
#define glCompileShader PixelDesk::WinGL::compileShader
#define glCreateProgram PixelDesk::WinGL::createProgram
#define glCreateShader PixelDesk::WinGL::createShader
#define glDeleteProgram PixelDesk::WinGL::deleteProgram
#define glDeleteShader PixelDesk::WinGL::deleteShader
#define glGetProgramiv PixelDesk::WinGL::getProgramiv
#define glGetShaderiv PixelDesk::WinGL::getShaderiv
#define glGetUniformLocation PixelDesk::WinGL::getUniformLocation
#define glLinkProgram PixelDesk::WinGL::linkProgram
#define glShaderSource PixelDesk::WinGL::shaderSource
#define glUniform1f PixelDesk::WinGL::uniform1f
#define glUniform1i PixelDesk::WinGL::uniform1i
#define glUniform2f PixelDesk::WinGL::uniform2f
#define glUniform4f PixelDesk::WinGL::uniform4f
#define glUseProgram PixelDesk::WinGL::useProgram

#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#endif

namespace PixelDesk {

// EN: Load OpenGL 2.0+ shader functions after context activation (WGL on Windows, no-op on Linux)
// ES: Carga las funciones de shader OpenGL 2.0+ tras activar el contexto (WGL en Windows, vacío en Linux)
[[nodiscard]] bool InitializeOpenGLExtensions() noexcept;

} // namespace PixelDesk
