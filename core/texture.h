#pragma once

#include <glad/glad.h>
#include <string>

namespace core {

    class Texture {
    private:
        GLuint id;

    public:
        std::string name = "NoName";
        Texture(const std::string& path);

        GLuint getId() const;
    };

}
