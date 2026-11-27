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
        public:
                LightObject(std::string name, glm::vec3 position, glm::vec3 color, float intensity, Model* lightModel);
                ~LightObject();
                LightObject& operator=(const LightObject &anotherLightObject);
                void SetColor(glm::vec4 newColor);
                void SetIntensity(float intensity);
                glm::vec3 GetPos()const;
                glm::vec4 GetColor()const;
                float GetIntensity()const;
                Model* GetLightModel()const;
        };
}

#endif //RAWENGINE_LIGHTOBJECT_H
