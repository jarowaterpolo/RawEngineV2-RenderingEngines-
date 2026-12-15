//
// Created by jaron on 27/11/2026.
//

#ifndef RAWENGINE_POSTPROCESSING_H
#define RAWENGINE_POSTPROCESSING_H
#include "model.h"

namespace core {
    class PostProcessing {
        private:
            unsigned int framebuffer = 0;
            unsigned int textureColorBuffer = 0;
            unsigned int framebuffer2 = 0;
            unsigned int textureColorBuffer2 = 0;
            unsigned int rbo = 0;
            unsigned int fbShaderProgram;
            int windowWidth;
            int windowHeight;
            GLuint fbVertexShader;
            GLuint fbFragmentShader;
            GLint sceneTextureUniform;
            GLint fbEffectsUniform;
            GLint fbAdditionColorUniform;
            GLint fbMultColorUniform;

        public:
            glm::ivec4 framebufferEffects;
            glm::ivec4 framebufferEffects2;
            int effectAmount = 7;
            glm::vec4 framebufferAdditionColor = glm::vec4(0.0f,0.0f,0.2f,0.0f);
            glm::vec4 framebufferMultColor = glm::vec4(1.0f,1.0f,0.2f,1.0f);
            PostProcessing(int windowWidth, int windowHeight);
            void SetWindowSize(int width, int height);
            void SetShaders(GLuint vertex, GLuint fragment);
            void SetShaderProgram(unsigned int fbShaderProgram);
            void SetUniforms();
            void CreateFrameBuffer();
            void ScenePass();
            void EffectPass(Model& screenModel);
            void DeleteFrameBuffers();
    };
}


#endif //RAWENGINE_POSTPROCESSING_H
