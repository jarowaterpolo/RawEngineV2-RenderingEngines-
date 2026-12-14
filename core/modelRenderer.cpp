//
// Created by jaron on 15/11/2026.
//

#include "modelRenderer.h"

namespace core {
    modelRenderer::modelRenderer(unsigned int modelShaderProgram, Scene* scene, Camera* camera, GLenum* drawMode) : modelShaderProgram(
            modelShaderProgram), ActiveScene(scene),
    // lightObjects(lightObjects),
    camera(camera)
    {
        this->drawMode = drawMode;
    }

    void modelRenderer::SetModelShaderProgram(unsigned int modelShaderProgram)
    {
        this->modelShaderProgram = modelShaderProgram;
    }

    void modelRenderer::SetActiveScene(Scene* scene)
    {
        this->ActiveScene = scene;
    }

    //drawModel
    void modelRenderer::DrawModel(Model& model, float specularIntensity)
    {
        //color
        uniformColorLocation = glGetUniformLocation(modelShaderProgram, "uniformColor");
        uniformSmoothnessLocation = glGetUniformLocation(modelShaderProgram, "smoothness");
        //mvp
        mvpMatrixUniform = glGetUniformLocation(modelShaderProgram, "mvpMatrix");
        mMatrixUniform = glGetUniformLocation(modelShaderProgram, "mMatrix");
        //light amount
        lightsAmountUniformLocation = glGetUniformLocation(modelShaderProgram, "lightsAmount");
        lightAmbientIntensityUniformLocation = glGetUniformLocation(modelShaderProgram, "ambientIntensity");
        //maps
        useDiffuseMapUniformLocation = glGetUniformLocation(modelShaderProgram, "useDiffuseMap");
        diffuseMapUniformLocation = glGetUniformLocation(modelShaderProgram, "diffuseMap");
        useNormalMapUniformLocation = glGetUniformLocation(modelShaderProgram, "useNormalMap");
        normalMapUniformLocation = glGetUniformLocation(modelShaderProgram, "normalMap");
        // camera
        cameraPositionUniformLocation = glGetUniformLocation(modelShaderProgram, "cameraPos");

        glm::vec4 baseColor = model.material.GetColor();
        glUseProgram(modelShaderProgram);
        glUniform4f(uniformColorLocation, baseColor.r, baseColor.g, baseColor.b, 1);
        glUniform1f(uniformSmoothnessLocation, model.material.GetSmoothness());
        glUniform1i(lightsAmountUniformLocation, ActiveScene->lightList.size());
        glUniform3fv(cameraPositionUniformLocation, 1, glm::value_ptr(camera->GetPos()));

        //lighting
        for (int i = 0; i < ActiveScene->lightList.size(); i++) {
            std::string lightString = "lights["+std::to_string(i)+"].";
            lightColorUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "color").c_str());
            lightPositionUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "position").c_str());
            lightSpecularIntensityUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "specularIntensity").c_str());
            lightIntensityUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "lightIntensity").c_str());
            lightTypeUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "lightType").c_str());
            lightDirectionUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "lightDirection").c_str());
            lightCutOffUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "cutOffDegrees").c_str());
            lightInnerCutOffUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "innerCutOffDegrees").c_str());
            glUniform1f(lightAmbientIntensityUniformLocation, 0.2f);
            //light
            if (lightColorUniformLocation != -1) {
                glUniform4fv(lightColorUniformLocation, 1, glm::value_ptr(ActiveScene->lightList[i]->GetColor()));
                // printf("lightObject color = (%f,%f,%f,%f) \n", lightObject.GetColor().r, lightObject.GetColor().g, lightObject.GetColor().b, lightObject.GetColor().a);
                // printf("%i set to color (%f,%f,%f,%f)\n", light0colorUniformLocation, lightObject.GetColor().r, lightObject.GetColor().g, lightObject.GetColor().b, lightObject.GetColor().a);
                // printf("light pos = (%f,%f,%f) \n", lightObject->GetPos().x, lightObject->GetPos().y, lightObject->GetPos().z);
                glUniform3fv(lightPositionUniformLocation, 1, glm::value_ptr(ActiveScene->lightList[i]->GetPos()));
                glUniform1f(lightSpecularIntensityUniformLocation, specularIntensity);
                glUniform1f(lightIntensityUniformLocation, ActiveScene->lightList[i]->GetIntensity());
                glUniform1i(lightTypeUniformLocation, ActiveScene->lightList[i]->GetSelectedType());
                glUniform3fv(lightDirectionUniformLocation, 1, glm::value_ptr(ActiveScene->lightList[i]->GetDirection()));
                glm::vec2 cutOff = ActiveScene->lightList[i]->GetCutOff();
                glUniform1f(lightCutOffUniformLocation, cutOff.x);
                glUniform1f(lightInnerCutOffUniformLocation, cutOff.y);
            }
        }

        if (model.material.GetDiffuseMap() != nullptr) {
            glUniform1i(useDiffuseMapUniformLocation, 1);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, model.material.GetDiffuseMap()->getId());
            glUniform1i(diffuseMapUniformLocation, 0);
        }
        else {
            glUniform1i(useDiffuseMapUniformLocation, 0);
        }

        if (model.material.GetNormalMap() != nullptr) {
            glUniform1i(useNormalMapUniformLocation, 1);
            glActiveTexture(GL_TEXTURE1);
            glUniform1i(normalMapUniformLocation, 1);
            glBindTexture(GL_TEXTURE_2D, model.material.GetNormalMap()->getId());
        }
        else {
            glUniform1i(useNormalMapUniformLocation, 0);
        }

        glUniformMatrix4fv(mMatrixUniform, 1, GL_FALSE, glm::value_ptr(model.transform.getTransformMatrix()));
        glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera->GetProjectionMatrix() * camera->GetViewMatrix() * model.transform.getTransformMatrix()));
        model.render(*drawMode);
        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(0);
    }

    void modelRenderer::DrawLight(LightObject &lightObject)
    {
        //color
        uniformColorLocation = glGetUniformLocation(modelShaderProgram, "uniformColor");
        //mvp
        mvpMatrixUniform = glGetUniformLocation(modelShaderProgram, "mvpMatrix");

        // glm::vec4 baseColor = lightObject.material.GetColor();
        glm::vec4 baseColor = lightObject.GetColor();
        glUseProgram(modelShaderProgram);
        glUniform4f(uniformColorLocation, baseColor.r, baseColor.g, baseColor.b, 1);

        glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera->GetProjectionMatrix() * camera->GetViewMatrix() * lightObject.transform.getTransformMatrix()));
        lightObject.GetLightModel()->render(GL_LINES);
        glBindVertexArray(0);
    }
}
