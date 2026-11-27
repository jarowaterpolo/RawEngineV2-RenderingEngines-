//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_SCENE_H
#define RAWENGINE_SCENE_H
#include <memory>

#include "LightObject.h"
#include "model.h"

namespace core {
    class Scene {
        public:
        Scene(int id);
        int id;
        std::vector<std::unique_ptr<LightObject>> lightList;
        LightObject* Instantiate(LightObject light);
        std::vector<std::unique_ptr<Model>> modelList;
        Model* Instantiate(Model model);
    };
}


#endif //RAWENGINE_SCENE_H
