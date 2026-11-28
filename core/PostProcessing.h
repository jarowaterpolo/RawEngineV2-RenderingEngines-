//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_POSTPROCESSING_H
#define RAWENGINE_POSTPROCESSING_H
#include "model.h"

namespace core {
    class PostProcessing {
        private:
            unsigned int framebuffer;
            unsigned int textureColorBuffer;
            unsigned int framebuffer2;
            unsigned int textureColorBuffer2;
            unsigned int rbo;
            unsigned int fbShaderProgram;
            int windowWidth;
            int windowHeight;
            GLint fbVertexShader;
            GLint fbFragmentShader;
            GLint sceneTextureUniform;
            GLint fbEffectsUniform;
            GLint fbAdditionColorUniform;
            GLint fbMultColorUniform;

        public:
            glm::ivec4 framebufferEffects;
            glm::ivec4 framebufferEffects2;
            int effectAmount = 6;
            glm::vec4 framebufferAdditionColor = glm::vec4(0.0f,0.0f,0.2f,0.0f);
            glm::vec4 framebufferMultColor = glm::vec4(1.0f,1.0f,0.2f,1.0f);
            PostProcessing(unsigned int framebuffer, unsigned int textureColorBuffer, unsigned int rbo,
                int windowWidth, int windowHeight);
            void SetWindowSize(int width, int height);
            void SetShaders(GLint vertex, GLint fragment);
            void SetShaderProgram(unsigned int fbShaderProgram);
            void SetUniforms();
            void CreateFrameBuffer();
            void ScenePass();
            void EffectPass(Model& screenModel);
    };
}


#endif //RAWENGINE_POSTPROCESSING_H
