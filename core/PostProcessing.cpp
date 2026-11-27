//
// Created by jaron on 27/11/2026.
//

#include "PostProcessing.h"
#include <cstdio>
#include <glad/glad.h>

namespace core {
    PostProcessing::PostProcessing(unsigned int framebuffer, unsigned int textureColorbuffer, unsigned int rbo, int windowWidth, int windowHeight) : framebuffer(framebuffer), textureColorbuffer(textureColorbuffer), rbo(rbo)
    {
        this->windowWidth = windowWidth;
        this->windowHeight = windowHeight;
    }
    void PostProcessing::CreateFrameBuffer()
    {
        //start framebuffer setup
        //create framebuffer
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

        //create texture color buffer

        // generate texture
        glGenTextures(1, &textureColorbuffer);
        glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, windowWidth, windowHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);

        // attach it to currently bound framebuffer object
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorbuffer, 0);

        //create rendering buffer object
        glGenRenderbuffers(1, &rbo);
        glBindRenderbuffer(GL_RENDERBUFFER, rbo);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, windowWidth, windowHeight);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        //lookup stencil buffer

        //attach to rbo
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

        if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERROR::FRAMEBUFFER:: Framebuffer is not complete! \n");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        //End frame buffer setup
    }
    void PostProcessing::ScenePass()
    {
        // first pass of framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // we're not using the stencil buffer now
        glEnable(GL_DEPTH_TEST);
    }
    void PostProcessing::EffectPass()
    {
        // second pass framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0); // back to default
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // glUseProgram(frameBufferShaderProgram);
        // //tell to use texture
        // glActiveTexture(GL_TEXTURE0);
        // glUniform1i(sceneTextureUniform, 0);
        // glUniform4iv(fbEffectsUniform,1, glm::value_ptr(framebufferEffects));
        // // printf("iterations: %d\n", framebufferIteration);
        // glUniform4fv(fbAdditionColorUniform, 1, glm::value_ptr(framebufferAdditionColor));
        // glUniform4fv(fbMultColorUniform, 1, glm::value_ptr(framebufferMultColor));
        glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
        // screenQuadModel.render(GL_TRIANGLES);
    }
}
