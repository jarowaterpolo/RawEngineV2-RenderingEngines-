//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_SCENE_H
#define RAWENGINE_SCENE_H
#include <memory>
#include "LightObject.h"
#include "model.h"
#include "Camera.h"

namespace core {
    class Scene {
        public:
            int id;
            Scene(int id, float aspectRatio);

            Camera camera;

            std::vector<std::unique_ptr<Model>> modelList;
            std::vector<std::unique_ptr<LightObject>> lightList;

            Model* Instantiate(Model model);
            LightObject* Instantiate(LightObject light);

            Model* GetModel(const std::string& name);
            LightObject* GetLight(const std::string& name);
    };
}


#endif //RAWENGINE_SCENE_H
