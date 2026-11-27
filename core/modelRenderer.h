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
            LightObject* lightObject;
            Camera* camera;
            GLenum* drawMode;

            //color
            GLint uniformColorLocation;
            //mvp
            GLint mvpMatrixUniform;
            GLint mMatrixUniform;
            //lighting
            GLint light0colorUniformLocation;
            GLint light0positionUniformLocation;
            GLint light0ambientIntensityUniformLocation;
            GLint light0cameraPositionUniformLocation;
            GLint light0specularIntensityUniformLocation;
            GLint light0IntensityUniformLocation;

        public:
            modelRenderer(unsigned int modelShaderProgram, LightObject* lightObject, Camera* camera, GLenum* drawMode);
            void SetModelShaderProgram(unsigned int modelShaderProgram);
            void UpdateLightObject(LightObject* lightObject);
            void DrawModel(Model& model, glm::mat4 offsetMatrix, float specularIntensity);
            void DrawLight(LightObject& lightObject, Model& model);
    };
}

#endif //RAWENGINE_MODELRENDERER_H
