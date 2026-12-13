//
// Created by jaron on 27/11/2026.
//

#include "PostProcessing.h"
#include <cstdio>
#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>

namespace core {
    PostProcessing::PostProcessing(int windowWidth, int windowHeight)
    {
        this->windowWidth = windowWidth;
        this->windowHeight = windowHeight;
    }
    void PostProcessing::SetWindowSize(int width, int height)
    {
        windowWidth = width;
        windowHeight = height;
    }

    void PostProcessing::SetShaders(GLuint vertex, GLuint fragment)
    {
        fbVertexShader = vertex;
        fbFragmentShader = fragment;
    }

    void PostProcessing::SetShaderProgram(unsigned int fbShaderProgram)
    {
        this->fbShaderProgram = fbShaderProgram;
    }

    void PostProcessing::SetUniforms()
    {
        //framebuffer locations
        sceneTextureUniform = glGetUniformLocation(fbShaderProgram, "scene");
        fbEffectsUniform = glGetUniformLocation(fbShaderProgram, "effects");
        fbAdditionColorUniform = glGetUniformLocation(fbShaderProgram, "additionColor");
        fbMultColorUniform = glGetUniformLocation(fbShaderProgram, "multColor");
    }
    void PostProcessing::DeleteFrameBuffers()
    {
        if (framebuffer != 0) {
            glDeleteFramebuffers(1, &framebuffer);
            framebuffer = 0;
        }
        if (textureColorBuffer != 0) {
            glDeleteTextures(1, &textureColorBuffer);
            textureColorBuffer = 0;
        }
        if (rbo != 0) {
            glDeleteRenderbuffers(1, &rbo);
            rbo = 0;
        }
        if (framebuffer2 != 0) {
            glDeleteFramebuffers(1, &framebuffer2);
            framebuffer2 = 0;
        }
        if (textureColorBuffer2 != 0) {
            glDeleteTextures(1, &textureColorBuffer2);
            textureColorBuffer2 = 0;
        }
    }
    void PostProcessing::CreateFrameBuffer()
    {
        DeleteFrameBuffers();
        //start framebuffer setup
        //create framebuffer
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

        //create texture color buffer

        // generate texture
        glGenTextures(1, &textureColorBuffer);
        glBindTexture(GL_TEXTURE_2D, textureColorBuffer);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, windowWidth, windowHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        //
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        // attach it to currently bound framebuffer object
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorBuffer, 0);

        //create rendering buffer object
        glGenRenderbuffers(1, &rbo);
        glBindRenderbuffer(GL_RENDERBUFFER, rbo);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, windowWidth, windowHeight);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        //lookup stencil buffer

        //attach to rbo
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

        if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERROR::FRAMEBUFFER:: Framebuffer 1 is not complete! \n");

        //create framebuffer
        glGenFramebuffers(1, &framebuffer2);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer2);

        //create texture color buffer

        // generate texture
        glGenTextures(1, &textureColorBuffer2);
        glBindTexture(GL_TEXTURE_2D, textureColorBuffer2);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, windowWidth, windowHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        //
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        // attach it to currently bound framebuffer object
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorBuffer2, 0);

        if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERROR::FRAMEBUFFER:: Framebuffer 2 is not complete! \n");

        glBindTexture(GL_TEXTURE_2D, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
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
    void PostProcessing::EffectPass(Model& screenModel)
    {
        glDisable(GL_DEPTH_TEST);
        glUseProgram(fbShaderProgram);
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(sceneTextureUniform, 0);
        glUniform4fv(fbAdditionColorUniform, 1, glm::value_ptr(framebufferAdditionColor));
        glUniform4fv(fbMultColorUniform, 1, glm::value_ptr(framebufferMultColor));

        // second pass framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer2); // to the third pass(second effect pass)
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUniform4iv(fbEffectsUniform,1, glm::value_ptr(framebufferEffects));
        //tell to use texture
        glBindTexture(GL_TEXTURE_2D, textureColorBuffer);
        screenModel.render(GL_TRIANGLES);

        //third pass framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0); // back to screen
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUniform4iv(fbEffectsUniform,1, glm::value_ptr(framebufferEffects2));

        glBindTexture(GL_TEXTURE_2D, textureColorBuffer2);
        screenModel.render(GL_TRIANGLES);
    }
}
