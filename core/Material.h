//
// Created by jaron on 20/11/2026.
//

#ifndef RAWENGINE_MATERIAL_H
#define RAWENGINE_MATERIAL_H
#include <glm/glm.hpp>

#include "texture.h"

namespace core {
    class Material {
        protected:
            glm::vec4 color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
            float smoothness = 1.0f;
            float specularIntensity = 1.0f;
            Texture* diffuseMap = nullptr;
            Texture* normalMap = nullptr;
        public:
            glm::vec4 GetColor() const;
            Texture* GetNormalMap() const;
            Texture* GetDiffuseMap() const;
            float GetSpecularIntensity() const;
            float GetSmoothness() const;
            void SetColor(glm::vec4 color);
            void SetNormalMap(Texture* normalMap);
            void SetDiffuseMap(Texture* diffuseMap);
            void SetSpecularIntensity(float specularIntensity);
            void SetSmoothness(float smoothness);
    };
}

#endif //RAWENGINE_MATERIAL_H
