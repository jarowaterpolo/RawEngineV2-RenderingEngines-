//
// Created by jaron on 20/11/2026.
//

#include "Material.h"
#include <glm/gtc/type_ptr.hpp>

namespace core {
    glm::vec4 Material::GetColor() const
    {
        return color;
    }
    Texture* Material::GetNormalMap() const
    {
        return normalMap;
    }
    float Material::GetSpecularIntensity() const
    {
        return specularIntensity;
    }
    float Material::GetSmoothness() const
    {
        return smoothness;
    }
    void Material::SetColor(glm::vec4 color)
    {
        // printf("Old color (%f,%f,%f) -> new Color (%f,%f,%f) \n", this->color.r, this->color.g, this->color.b, color.r, color.g, color.b);
        this->color = color;
    }

    void Material::SetNormalMap(Texture* normalMap)
    {
        this->normalMap = normalMap;
    }
    void Material::SetSpecularIntensity(float specularIntensity)
    {
        this->specularIntensity = specularIntensity;
    }
    void Material::SetSmoothness(float smoothness)
    {
        this->smoothness = smoothness;
    }
}
