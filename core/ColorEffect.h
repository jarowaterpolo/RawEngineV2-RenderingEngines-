//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_COLOREFFECT_H
#define RAWENGINE_COLOREFFECT_H
#include <glm/glm.hpp>

namespace core {
    class ColorEffect {
    private:
        glm::ivec4 framebufferEffects;
        int effectAmount = 6;
        glm::vec4 framebufferAdditionColor = glm::vec4(0.0f,0.0f,0.2f,0.0f);
        glm::vec4 framebufferMultColor = glm::vec4(1.0f,1.0f,0.2f,1.0f);
    public:
    };
}

#endif //RAWENGINE_COLOREFFECT_H
