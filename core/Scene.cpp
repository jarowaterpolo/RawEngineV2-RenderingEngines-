//
// Created by jaron on 27/11/2026.
//

#include "Scene.h"

namespace core {
    Scene::Scene(int pID)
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
}