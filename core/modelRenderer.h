//
// Created by jaron on 15/11/2026.
//

#ifndef RAWENGINE_MODELRENDERER_H
#define RAWENGINE_MODELRENDERER_H
#include "Camera.h"
#include "LightObject.h"
#include "model.h"

namespace core {
    class modelRenderer {
        private:
            unsigned int modelShaderProgram;
            std::vector<LightObject*> lightObjects;
            Camera* camera;
            GLenum* drawMode;

            //color
            GLint uniformColorLocation;
            //mvp
            GLint mvpMatrixUniform;
            GLint mMatrixUniform;
            //lighting
            GLint lightColorUniformLocation;
            GLint lightPositionUniformLocation;
            GLint lightAmbientIntensityUniformLocation;
            GLint lightCameraPositionUniformLocation;
            GLint lightSpecularIntensityUniformLocation;
            GLint lightIntensityUniformLocation;
            GLint lightsAmountUniformLocation;

        public:
            modelRenderer(unsigned int modelShaderProgram, LightObject* lightObject, Camera* camera, GLenum* drawMode);
            void SetModelShaderProgram(unsigned int modelShaderProgram);
            void AddLightObject(LightObject* lightObject);
            void DrawModel(Model& model, glm::mat4 offsetMatrix, float specularIntensity);
            void DrawLight(LightObject& lightObject, Model& model);
    };
}

#endif //RAWENGINE_MODELRENDERER_H
