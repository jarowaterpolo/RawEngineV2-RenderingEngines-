//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_SCENE_H
#define RAWENGINE_SCENE_H
#include "LightObject.h"
#include "model.h"

namespace core {
    class Scene {
        public:
        std::list<LightObject> lightList;
        LightObject* Instantiate(LightObject);
        std::list<Model> modelList;
        Model* Instantiate(Model);
    };
}


#endif //RAWENGINE_SCENE_H
