//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_POSTPROCESSING_H
#define RAWENGINE_POSTPROCESSING_H

namespace core {
    class PostProcessing {
    private:
        unsigned int framebuffer;
        unsigned int textureColorbuffer;
        unsigned int rbo;
        int windowWidth;
        int windowHeight;
    public:
        PostProcessing(unsigned int framebuffer, unsigned int textureColorbuffer, unsigned int rbo,
            int windowWidth, int windowHeight);
        void CreateFrameBuffer();
        void ScenePass();
        void EffectPass();
    };
}


#endif //RAWENGINE_POSTPROCESSING_H
