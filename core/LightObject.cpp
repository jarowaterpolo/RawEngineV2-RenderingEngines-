//
// Created by jaron on 23/10/2026.
//

#include "LightObject.h"
#include <memory>

namespace core {
    LightObject::LightObject(std::string name, glm::vec3 position, glm::vec3 color, float intensity, Model* lightModel)
    {
        this->transform.SetPosition(position);
        this->color = glm::vec4(color, 1.0f);
        this->intensity = intensity;
        this->name = name;
        this->lightModel = lightModel;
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
    void LightObject::SetSelectedType(int selectedType)
    {
        this->SelectedType = selectedType;
    }

    void LightObject::SetDirection(glm::vec3 direction)
    {
        this->direction = direction;
    }

    void LightObject::SetCutOff(glm::vec2 cutOff)
    {
        this->cutOff = cutOff;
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
    Model *LightObject::GetLightModel() const
    {
        return this->lightModel;
    }

    int LightObject::GetSelectedType() const
    {
        return this->SelectedType;
    }
    glm::vec3 LightObject::GetDirection() const
    {
        return this->direction;
    }
    glm::vec2 LightObject::GetCutOff() const
    {
        return this->cutOff;
    }
}
