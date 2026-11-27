//
// Created by jaron on 15/11/2026.
//

#include "modelRenderer.h"

namespace core {
    modelRenderer::modelRenderer(unsigned int modelShaderProgram, LightObject* lightObject, Camera* camera, GLenum* drawMode) : modelShaderProgram(
            modelShaderProgram), lightObjects(lightObjects), camera(camera)
    {
        this->drawMode = drawMode;
    }

    void modelRenderer::SetModelShaderProgram(unsigned int modelShaderProgram)
    {
        this->modelShaderProgram = modelShaderProgram;
    }

    void modelRenderer::AddLightObject(LightObject *lightObject)
    {
        lightObjects.push_back(lightObject);
    }

    //drawModel
    void modelRenderer::DrawModel(Model& model, glm::mat4 offsetMatrix, float specularIntensity)
    {
        //color
        uniformColorLocation = glGetUniformLocation(modelShaderProgram, "uniformColor");
        //mvp
        mvpMatrixUniform = glGetUniformLocation(modelShaderProgram, "mvpMatrix");
        mMatrixUniform = glGetUniformLocation(modelShaderProgram, "mMatrix");
        //light amount
        lightsAmountUniformLocation = glGetUniformLocation(modelShaderProgram, "lightsAmount");

        glm::vec4 baseColor = model.material.GetColor();
        glUseProgram(modelShaderProgram);
        glUniform4f(uniformColorLocation, baseColor.r, baseColor.g, baseColor.b, 1);
        glUniform1i(lightsAmountUniformLocation, 3);

        //lighting
        for (int i = 0; i < lightObjects.size(); i++) {
            std::string lightString = "lights["+std::to_string(i)+"].";
            lightColorUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "color").c_str());
            lightPositionUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "position").c_str());
            lightAmbientIntensityUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "ambientIntensity").c_str());
            lightCameraPositionUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "cameraPos").c_str());
            lightSpecularIntensityUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "specularIntensity").c_str());
            lightIntensityUniformLocation = glGetUniformLocation(modelShaderProgram, (lightString + "lightIntensity").c_str());
            //light
            if (lightColorUniformLocation != -1) {
                glUniform4fv(lightColorUniformLocation, 1, glm::value_ptr(lightObjects[i]->GetColor()));
                // printf("lightObject color = (%f,%f,%f,%f) \n", lightObject.GetColor().r, lightObject.GetColor().g, lightObject.GetColor().b, lightObject.GetColor().a);
                // printf("%i set to color (%f,%f,%f,%f)\n", light0colorUniformLocation, lightObject.GetColor().r, lightObject.GetColor().g, lightObject.GetColor().b, lightObject.GetColor().a);
                // printf("light pos = (%f,%f,%f) \n", lightObject->GetPos().x, lightObject->GetPos().y, lightObject->GetPos().z);
                glUniform3fv(lightPositionUniformLocation, 1, glm::value_ptr(lightObjects[i]->GetPos()));
                glUniform1f(lightAmbientIntensityUniformLocation, 0.2f);
                glUniform3fv(lightCameraPositionUniformLocation, 1, glm::value_ptr(camera->GetPos()));
                glUniform1f(lightSpecularIntensityUniformLocation, specularIntensity);
                glUniform1f(lightIntensityUniformLocation, lightObjects[i]->GetIntensity());
            }
        }

        glUniformMatrix4fv(mMatrixUniform, 1, GL_FALSE, glm::value_ptr(model.transform.getTransformMatrix() * offsetMatrix));
        glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera->GetProjectionMatrix() * camera->GetViewMatrix() * model.transform.getTransformMatrix() * offsetMatrix));
        model.render(*drawMode);
        glBindVertexArray(0);
    }

    void modelRenderer::DrawLight(LightObject &lightObject, Model& model)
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
        model.render(GL_LINES);
        glBindVertexArray(0);
    }
}
