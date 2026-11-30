#pragma once
#include <GL/glew.h>
#include <Types.h>

#include <vector>

namespace OpenGLApi
{
class ENGINE_API IdPool
{
public:
    uint32 ToUint(GLuint glId);
    GLuint ToGL(uint32 id);

private:
    std::vector<GLuint> glIds_;
};
}  // namespace OpenGLApi
