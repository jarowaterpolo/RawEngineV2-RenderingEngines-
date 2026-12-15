//
// Created by jaron on 27/11/2026.
//

#include "Scene.h"

namespace core {
    Scene::Scene(int pID, float aspectRatio) : camera(Camera(aspectRatio))
    {
        id = pID;
    }
    LightObject* Scene::Instantiate(LightObject lightObject)
    {
        lightList.push_back(std::make_unique<LightObject>(std::move(lightObject)));
        return lightList.back().get();
    }
    Model* Scene::Instantiate(Model model)
    {
        modelList.push_back(std::make_unique<Model>(std::move(model)));
        return modelList.back().get();
    }

    Model* Scene::GetModel(const std::string& name) {
        for (const auto& model : modelList) {
            if (model->GetName() == name) return model.get();
        }
        return nullptr;
    }

    LightObject* Scene::GetLight(const std::string& name) {
        for (const auto& light : lightList) {
            if (light->GetName() == name) return light.get();
        }
        return nullptr;
    }
}