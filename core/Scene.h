//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_SCENE_H
#define RAWENGINE_SCENE_H
#include "model.h"

namespace core {
    class Scene {
        public:
        std::list<Model> modelList;
        Model* Instantiate(Model);
    };
}


#endif //RAWENGINE_SCENE_H
