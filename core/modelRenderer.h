//
// Created by jaron on 15/11/2026.
//

#ifndef RAWENGINE_MODELRENDERER_H
#define RAWENGINE_MODELRENDERER_H
#include "Camera.h"
#include "LightObject.h"
#include "model.h"
#include "Scene.h"

namespace core {
    class modelRenderer {
        private:
            unsigned int modelShaderProgram;
            Scene* ActiveScene;
            Camera* camera;
            GLenum* drawMode;

            //color
            GLint uniformColorLocation;
            GLint uniformSmoothnessLocation;
            //mvp
            GLint mvpMatrixUniform;
            GLint mMatrixUniform;
            //camera
            GLint cameraPositionUniformLocation;
            //lighting
            GLint lightAmbientIntensityUniformLocation;
            GLint lightColorUniformLocation;
            GLint lightPositionUniformLocation;
            GLint lightSpecularIntensityUniformLocation;
            GLint lightIntensityUniformLocation;
            GLint lightTypeUniformLocation;
            GLint lightDirectionUniformLocation;
            GLint lightCutOffUniformLocation;
            GLint lightInnerCutOffUniformLocation;

            GLint lightsAmountUniformLocation;
            //maps
            GLint useDiffuseMapUniformLocation;
            GLint diffuseMapUniformLocation;
            GLint useNormalMapUniformLocation;
            GLint normalMapUniformLocation;

        public:
            modelRenderer(unsigned int modelShaderProgram, Scene* scene, Camera* camera, GLenum* drawMode);
            void SetModelShaderProgram(unsigned int modelShaderProgram);
            void SetActiveScene(Scene* scene);
            void DrawModel(Model& model, float specularIntensity);
            void DrawLight(LightObject& lightObject);
    };
}

#endif //RAWENGINE_MODELRENDERER_H
