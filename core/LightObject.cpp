//
// Created by jaron on 23/10/2026.
//

#include "LightObject.h"

namespace core {
    LightObject::LightObject(glm::vec3 position, glm::vec3 color, float intensity)
    {
        this->transform.SetPosition(position);
        this->color = glm::vec4(color, 1.0f);
        this->intensity = intensity;
        // printf("position set to (%f,%f,%f)\n", position.x, position.y, position.z);
        // printf("color set to (%f,%f,%f,%f)\n", color.r, color.g, color.b, 1.0f);

    }
    LightObject::~LightObject() = default;
    LightObject& LightObject::operator=(const LightObject& anotherLightObject)
    {
        if (this == &anotherLightObject) {
            this->transform.SetPosition(anotherLightObject.transform.getPosition());
            this->color = anotherLightObject.color;
        }
        return *this;
    }

    void LightObject::SetColor(glm::vec4 newColor)
    {
        color = newColor;
    }
    void LightObject::SetIntensity(float intensity)
    {
        this->intensity = intensity;
    }
    glm::vec3 LightObject::GetPos() const
    {
        return this->transform.getPosition();
    }
    glm::vec4 LightObject::GetColor() const
    {
        return this->color;
    }
    float LightObject::GetIntensity() const
    {
        return this->intensity;
    }
}
