//
// Created by jaron on 23/10/2026.
//

#ifndef RAWENGINE_LIGHTOBJECT_H
#define RAWENGINE_LIGHTOBJECT_H
#include <memory>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include "model.h"
#include "Object.h"

namespace core {
        class LightObject : public Object {
                private:
                        glm::vec4 color;
                        float intensity;
                        Model* lightModel;
                        int lightType = 0;
                        glm::vec3 direction = glm::vec3(0.0f, 0.0f, 1.0f);
                        glm::vec2 cutOff = glm::vec2(30.0f, 15.0f);
                public:
                        std::vector<const char*> lightTypes = {"PointLight","DirectionalLight","SpotLight"};
                        float animTime = 0.0f;
                        LightObject(std::string name, glm::vec3 position, glm::vec3 color, float intensity, Model* lightModel);
                        ~LightObject();
                        LightObject& operator=(const LightObject &anotherLightObject);
                        void SetColor(glm::vec4 newColor);
                        void SetIntensity(float intensity);
                        void SetLightType(int selectedType);
                        void SetDirection(glm::vec3 direction);
                        void SetCutOff(glm::vec2 cutOff);
                        glm::vec3 GetPos()const;
                        glm::vec4 GetColor()const;
                        float GetIntensity()const;
                        Model* GetLightModel()const;
                        int GetLightType()const;
                        glm::vec3 GetDirection()const;
                        glm::vec2 GetCutOff()const;
        };
}

#endif //RAWENGINE_LIGHTOBJECT_H
