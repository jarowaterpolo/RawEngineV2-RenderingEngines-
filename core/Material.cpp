//
// Created by jaron on 20/11/2026.
//

#include "Material.h"
#include <glm/gtc/type_ptr.hpp>

namespace core {
    //getters
    glm::vec4 Material::GetColor() const
    {
        return color;
    }
    Texture* Material::GetNormalMap() const
    {
        return normalMap;
    }
    Texture *Material::GetDiffuseMap() const
    {
        return diffuseMap;
    }
    float Material::GetSpecularIntensity() const
    {
        return specularIntensity;
    }
    float Material::GetSmoothness() const
    {
        return smoothness;
    }
    //setters
    void Material::SetColor(glm::vec4 color)
    {
        // printf("Old color (%f,%f,%f) -> new Color (%f,%f,%f) \n", this->color.r, this->color.g, this->color.b, color.r, color.g, color.b);
        this->color = color;
    }
    void Material::SetNormalMap(Texture* normalMap)
    {
        this->normalMap = normalMap;
    }
    void Material::SetDiffuseMap(Texture *diffuseMap)
    {
        this->diffuseMap = diffuseMap;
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
