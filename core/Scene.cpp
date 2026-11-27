//
// Created by jaron on 27/11/2026.
//

#include "Scene.h"

namespace core {
    Model* Scene::Instantiate(Model model)
    {
        modelList.push_back(model);
        return &modelList.back();
    }
}