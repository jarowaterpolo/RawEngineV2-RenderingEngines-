#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include "core/mesh.h"
#include "core/assimpLoader.h"
#include "core/texture.h"
#include "core/Camera.h"
#include "core/LightObject.h"
#include "core/InputHandler.h"
#include "core/modelRenderer.h"
#include "core/PostProcessing.h"
#include "core/Scene.h"
#include <lua.hpp>
#include <map>
#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"

//#define MAC_CLION
#define VSTUDIO

#ifdef MAC_CLION
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#endif

#ifdef VSTUDIO
// Note: install imgui with:
//     ./vcpkg.exe install imgui[glfw-binding,opengl3-binding]
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#endif

int g_width = 800;
int g_height = 600;

#pragma region JJNVars
//JJN Vars
float aspectRatio = float(g_width) / float(g_height);
glm::vec3 lightPos = glm::vec3(0.0f, 3.0f, 5.0f);
glm::vec4 lightColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
GLenum drawMode = GL_TRIANGLES;
float colorMult = 0.0f;
float deltaTime = 0.0f;
core::InputHandler inputHandler;
core::Scene scene1(0, aspectRatio);
core::Scene scene2(1, aspectRatio);
core::Scene scene3(2, aspectRatio);
core::Scene* activeScene = &scene1;
core::modelRenderer model_renderer(0, activeScene, &drawMode);
//check renderdoc
core::PostProcessing postProcessingHandler(g_width, g_height);
std::vector<core::Texture*> DiffuseMaps;
std::vector<core::Texture*> NormalMaps;
std::map<std::string, core::Model*> modelMap;
//for fps display
float fpsCheckTime = 0;
int frameCount = 0;
int fps = 0;

bool loadLuaExtras = false;
bool VSyncEnabled = false;

//all needed vars for spawning
const char* spawnableTypes[] = {"Model","LightObject"};
int selectedSpawnableType = 0;
//Overall
std::string spawnName = "default";
static glm::vec3 spawnPos = glm::vec3(0.0f);
glm::vec4 spawnColor = glm::vec4(1.0f);
//Model
std::string modelToSpawnKey;
float spawnSpecularIntensity = 1.0;
float spawnSmoothness = 1.0f;
glm::vec3 spawnRot = glm::vec3(0.0f);
glm::vec3 spawnScale = glm::vec3(1.0f);
//LightObject
int spawnLightType = 0;
float spawnLightIntensity = 10.0f;
glm::vec3 spawnLightDirection = glm::vec3(0.0f, 0.0f, 1.0f);
glm::vec2 spawnLightCutOff = glm::vec2(15.0f, -10.0f);

#pragma endregion

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    //JJNInput
    inputHandler.Input(window, deltaTime);
}
void framebufferSizeCallback(GLFWwindow *window,
                             int width, int height) {
    if (width == 0 || height == 0) {
        return;
    }

    g_width = width;
    g_height = height;
    glViewport(0, 0, width, height);
    aspectRatio = float(g_width) / float(g_height);
    activeScene->camera.ChangeAspectRatio(aspectRatio);
    postProcessingHandler.SetWindowSize(g_width, g_height);
    postProcessingHandler.CreateFrameBuffer();
}

std::string readFileToString(const std::string &filePath) {
    std::ifstream fileStream(filePath, std::ios::in);
    if (!fileStream.is_open()) {
        printf("Could not open file: %s\n", filePath.c_str());
        return "";
    }
    std::stringstream buffer;
    buffer << fileStream.rdbuf();
    return buffer.str();
}
GLuint generateShader(const std::string &shaderPath, GLuint shaderType) {
    printf("Loading shader: %s\n", shaderPath.c_str());
    const std::string shaderText = readFileToString(shaderPath);
    const GLuint shader = glCreateShader(shaderType);
    const char *s_str = shaderText.c_str();
    glShaderSource(shader, 1, &s_str, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        printf("Error! Shader issue [%s]: %s\n", shaderPath.c_str(), infoLog);
    }
    return shader;
}
void SwitchScene(core::Scene* targetScene)
{
    activeScene = targetScene;
    model_renderer.SetActiveScene(activeScene);
    inputHandler.SetCamera(&activeScene->camera);
    activeScene->camera.UpdateCameraVectors();
    activeScene->camera.ChangeAspectRatio(aspectRatio);
}
void ImGuiTab(core::Model* model)
{
    if (ImGui::CollapsingHeader(model->GetName().c_str()))
    {
        bool newActive = model->active;
        if (ImGui::Checkbox("Active", &newActive)) {
            model->active = newActive;
        }
        if (ImGui::TreeNode("Transform"))
        {
            glm::vec3 newPos = model->transform.getPosition();
            if (ImGui::DragFloat3("Position", &newPos[0]))
            {
                model->transform.SetPosition(newPos);
            }
            glm::vec3 newRot = model->transform.getRotation();
            if (ImGui::InputFloat3("Rotation", &newRot[0]))
            {
                model->transform.SetRotation(newRot);
            }
            glm::vec3 newScale = model->transform.getScale();
            if (ImGui::InputFloat3("Scale", &newScale[0]))
            {
                model->transform.SetScale(newScale);
            }
            ImGui::TreePop();
        }
        if (ImGui::TreeNode("Material")) {
            core::Texture* newDiffuseMap = model->material.GetDiffuseMap();

            if (ImGui::BeginCombo("##diffuseCombo", newDiffuseMap->name.c_str())) // The second parameter is the label previewed before opening the combo.
            {
                for (int n = 0; n < DiffuseMaps.size(); n++)
                {
                    bool is_selected = (newDiffuseMap == DiffuseMaps[n]); // You can store your selection however you want, outside or inside your objects
                    if (ImGui::Selectable(DiffuseMaps[n]->name.c_str(), is_selected)) {
                        newDiffuseMap = DiffuseMaps[n];
                        model->material.SetDiffuseMap(DiffuseMaps[n]);
                    }
                    if (is_selected)
                        ImGui::SetItemDefaultFocus();   // You may set the initial focus when opening the combo (scrolling + for keyboard navigation support)
                }
                ImGui::EndCombo();
            }

            core::Texture* newNormalMap = model->material.GetNormalMap();

            if (ImGui::BeginCombo("##normalCombo", newNormalMap->name.c_str())) // The second parameter is the label previewed before opening the combo.
            {
                for (int n = 0; n < NormalMaps.size(); n++)
                {
                    bool is_selected = (newNormalMap == NormalMaps[n]); // You can store your selection however you want, outside or inside your objects
                    if (ImGui::Selectable(NormalMaps[n]->name.c_str(), is_selected)) {
                        newNormalMap = NormalMaps[n];
                        model->material.SetNormalMap(NormalMaps[n]);
                    }
                    if (is_selected)
                        ImGui::SetItemDefaultFocus();   // You may set the initial focus when opening the combo (scrolling + for keyboard navigation support)
                }
                ImGui::EndCombo();
            }

            glm::vec4 newColor = model->material.GetColor();
            if (ImGui::ColorEdit3("Color", &newColor[0])) {
                model->material.SetColor(newColor);
            }
            float newSpecularIntensity = model->material.GetSpecularIntensity();
            if (ImGui::InputFloat ("Specular_Intensity", &newSpecularIntensity, 1)) {
                model->material.SetSpecularIntensity(newSpecularIntensity);
            }
            float newSmoothness = model->material.GetSmoothness();
            if (ImGui::InputFloat ("Smoothness", &newSmoothness, 1)) {
                model->material.SetSmoothness(newSmoothness);
            }
            ImGui::TreePop();
        }
    }
}
void ImGuiTab(core::LightObject* lightObject)
{
    if (ImGui::CollapsingHeader(lightObject->GetName().c_str())) {
        bool newActive = lightObject->active;
        if (ImGui::Checkbox("Active", &newActive)) {
            lightObject->active = newActive;
        }
        if (lightObject->GetLightType() != 1) {
            if (ImGui::TreeNode("Transform")) {
                glm::vec3 newPos = lightObject->transform.getPosition();
                if (ImGui::DragFloat3("Position", value_ptr(newPos)))
                {
                    lightObject->transform.SetPosition(newPos);
                }
                ImGui::TreePop();
            }
        }
        if (ImGui::TreeNode("Material")) {
            glm::vec4 newColor = lightObject->GetColor();
            if (ImGui::ColorEdit3("Light Color", glm::value_ptr(newColor))) {
                lightObject->SetColor(newColor);
            }
            if (lightObject->GetLightType() == 0) {
                float newIntensity = lightObject->GetIntensity();
                if (ImGui::DragFloat("Light Intensity", &newIntensity, 1, 0,1e6)) {
                    lightObject->SetIntensity(newIntensity);
                    lightObject->transform.SetScale(glm::vec3(newIntensity/10));
                }
            }
            ImGui::TreePop();
        }
        int newSelectedType = lightObject->GetLightType();
        if (ImGui::Combo("LightType", &newSelectedType, lightObject->lightTypes.data(), static_cast<int>(lightObject->lightTypes.size())))
        {
            // printf("%d", newSelectedType);
            lightObject->SetLightType(newSelectedType);
        }
        if (lightObject->GetLightType() != 0) {
            glm::vec3 newDirection = lightObject->GetDirection();
            if (ImGui::DragFloat3("Direction", value_ptr(newDirection)))
            {
                lightObject->SetDirection(newDirection);
            }
            if (lightObject->GetLightType() == 2) {
                glm::vec2 newCutOff = lightObject->GetCutOff();
                if (ImGui::DragFloat2("CutOff", value_ptr(newCutOff)))
                {
                    lightObject->SetCutOff(newCutOff);
                }
            }
        }
    }
}
void MainImGui()
{
    ImGui::Begin("Raw Engine v2");
        ImGui::Text("FPS: %d", fps);

        if (ImGui::Checkbox("Vsync", &VSyncEnabled)) {
            glfwSwapInterval(VSyncEnabled ? 1 : 0); // 1 = Enable VSync, 0 = Disable VSync
        }

        //wireframe button
        if (ImGui::Button("Toggle Wireframe", ImVec2(120, 60))) {
            if (drawMode == GL_TRIANGLES) {
                drawMode = GL_LINES;
            }
            else {
                drawMode = GL_TRIANGLES;
            }
        }
        if (ImGui::Button("Scene Switch", ImVec2(120, 60))) {
            if (activeScene == &scene1) {
                SwitchScene(&scene2);
            }
            else if (activeScene == &scene2) {
                SwitchScene(&scene3);
            }
            else {
                SwitchScene(&scene1);
            }
        }

        ImGui::BeginTabBar("Hierarchy");
        if (ImGui::BeginTabItem("Models")) {
            int i = 0;
            for (const auto& model : activeScene->modelList) {
                ImGui::PushID(i);
                ImGuiTab(model.get());
                ImGui::PopID();
                i++;
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Lighting")) {
            int i = 0;
            for (const auto& lightObject : activeScene->lightList) {
                ImGui::PushID(i);
                ImGuiTab(lightObject.get());
                ImGui::PopID();
                i++;
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("FrameBuffers")) {
            if (ImGui::InputInt4("Iteration/Pass1:", glm::value_ptr(postProcessingHandler.framebufferEffects))) {
                postProcessingHandler.framebufferEffects[0] = std::clamp(postProcessingHandler.framebufferEffects[0], 0, postProcessingHandler.effectAmount);
                postProcessingHandler.framebufferEffects[1] = std::clamp(postProcessingHandler.framebufferEffects[1], 0, postProcessingHandler.effectAmount);
                postProcessingHandler.framebufferEffects[2] = std::clamp(postProcessingHandler.framebufferEffects[2], 0, postProcessingHandler.effectAmount);
                postProcessingHandler.framebufferEffects[3] = std::clamp(postProcessingHandler.framebufferEffects[3], 0, postProcessingHandler.effectAmount);
            }
            if (ImGui::InputInt4("Iteration/Pass2:", glm::value_ptr(postProcessingHandler.framebufferEffects2))) {
                postProcessingHandler.framebufferEffects2[0] = std::clamp(postProcessingHandler.framebufferEffects2[0], 0, postProcessingHandler.effectAmount);
                postProcessingHandler.framebufferEffects2[1] = std::clamp(postProcessingHandler.framebufferEffects2[1], 0, postProcessingHandler.effectAmount);
                postProcessingHandler.framebufferEffects2[2] = std::clamp(postProcessingHandler.framebufferEffects2[2], 0, postProcessingHandler.effectAmount);
                postProcessingHandler.framebufferEffects2[3] = std::clamp(postProcessingHandler.framebufferEffects2[3], 0, postProcessingHandler.effectAmount);
            }
            if (ImGui::ColorEdit3("AdditionColor:", glm::value_ptr(postProcessingHandler.framebufferAdditionColor)))
            {
                postProcessingHandler.framebufferAdditionColor.a = 1.0f;
            }
            if (ImGui::ColorEdit3("MultColor:", glm::value_ptr(postProcessingHandler.framebufferMultColor)))
            {
                postProcessingHandler.framebufferMultColor.a = 1.0f;
            }
            // ImGui::PopID();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
        ImGui::End();
}
void ImGuiObjectSpawner(core::Texture* diffuseMap, core::Texture* normalMap, core::LightObject* LO)
{
    ImGui::Begin("Object Spawner");
    ImGui::Combo("ObjectType", &selectedSpawnableType, spawnableTypes, IM_ARRAYSIZE(spawnableTypes));

    if (selectedSpawnableType == 0) {
        //Model info
        if (modelMap.find(modelToSpawnKey) == modelMap.end()) {
            modelToSpawnKey = modelMap.begin()->first;
        }

        core::Model* currentModel = modelMap[modelToSpawnKey];

        if (ImGui::BeginCombo("Model", currentModel->GetName().c_str())) {
            for (const auto& [key, model] : modelMap) {
                if (!model) continue;

                ImGui::PushID(model);
                bool is_selected = (key == modelToSpawnKey);
                if (ImGui::Selectable(model->GetName().c_str(), is_selected)) {
                    modelToSpawnKey = key; // Persist the selection
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }

        ImGui::InputText("Name", &spawnName);

        if (ImGui::TreeNode("Transform"))
        {
            ImGui::DragFloat3("Position", &spawnPos[0]);
            ImGui::InputFloat3("Rotation", &spawnRot[0]);
            ImGui::InputFloat3("Scale", &spawnScale[0]);
            ImGui::TreePop();
        }
        if (ImGui::TreeNode("Material")) {

            if (ImGui::BeginCombo("##diffuseCombo", diffuseMap->name.c_str())) // The second parameter is the label previewed before opening the combo.
            {
                for (int n = 0; n < DiffuseMaps.size(); n++)
                {
                    bool is_selected = (diffuseMap == DiffuseMaps[n]); // You can store your selection however you want, outside or inside your objects
                    if (ImGui::Selectable(DiffuseMaps[n]->name.c_str(), is_selected)) {
                        diffuseMap = DiffuseMaps[n];
                    }
                    if (is_selected)
                        ImGui::SetItemDefaultFocus();   // You may set the initial focus when opening the combo (scrolling + for keyboard navigation support)
                }
                ImGui::EndCombo();
            }


            if (ImGui::BeginCombo("##normalCombo", normalMap->name.c_str())) // The second parameter is the label previewed before opening the combo.
            {
                for (int n = 0; n < NormalMaps.size(); n++)
                {
                    bool is_selected = (normalMap == NormalMaps[n]); // You can store your selection however you want, outside or inside your objects
                    if (ImGui::Selectable(NormalMaps[n]->name.c_str(), is_selected)) {
                        normalMap = NormalMaps[n];
                    }
                    if (is_selected)
                        ImGui::SetItemDefaultFocus();   // You may set the initial focus when opening the combo (scrolling + for keyboard navigation support)
                }
                ImGui::EndCombo();
            }

            ImGui::ColorEdit3("Color", &spawnColor[0]);
            ImGui::InputFloat ("Specular_Intensity", &spawnSpecularIntensity, 1);
            ImGui::InputFloat ("Smoothness", &spawnSmoothness, 1);
            ImGui::TreePop();
        }
    }
    if (selectedSpawnableType == 1) {
        //LightObject info
        ImGui::InputText("Name", &spawnName);
        ImGui::Combo("LightType", &spawnLightType, LO->lightTypes.data(), static_cast<int>(LO->lightTypes.size()));
        if (spawnLightType != 1) {
            if (ImGui::TreeNode("Transform")) {
                ImGui::DragFloat3("Position", &spawnPos[0]);
                ImGui::TreePop();
            }
        }
        if (ImGui::TreeNode("Material")) {
            ImGui::ColorEdit3("Light Color", &spawnColor[0]);
            if (spawnLightType == 0) {
                ImGui::DragFloat("Light Intensity", &spawnLightIntensity, 1, 0,1e6);
            }
            ImGui::TreePop();
        }
        if (spawnLightType != 0) {
            ImGui::DragFloat3("Direction", &spawnLightDirection[0]);
            if (spawnLightType == 2) {
                ImGui::DragFloat2("CutOff", &spawnLightCutOff[0]);
            }
        }
    }

    if (ImGui::Button("Spawn", ImVec2(200, 100))) {
        if (selectedSpawnableType == 0) {
            // Spawn Model
            core::Model* modelToSpawn = modelMap[modelToSpawnKey];

            if (spawnName != "default") {
                modelToSpawn->SetName(spawnName);
            }
            modelToSpawn->transform.SetPosition(spawnPos);
            modelToSpawn->transform.SetRotation(spawnRot);
            modelToSpawn->transform.SetScale(spawnScale);
            modelToSpawn->material.SetColor(spawnColor);
            modelToSpawn->material.SetSpecularIntensity(spawnSpecularIntensity);
            modelToSpawn->material.SetDiffuseMap(diffuseMap);
            modelToSpawn->material.SetNormalMap(normalMap);
            activeScene->Instantiate(*modelMap[modelToSpawnKey]);
        } else if (selectedSpawnableType == 1) {
            // Spawn LightObject
            core::LightObject* lightToSpawn = LO;

            if (spawnName != "default") {
                lightToSpawn->SetName(spawnName);
            }
            lightToSpawn->transform.SetPosition(spawnPos);
            lightToSpawn->SetColor(spawnColor);
            lightToSpawn->SetIntensity(spawnLightIntensity);
            lightToSpawn->SetDirection(spawnLightDirection);
            lightToSpawn->SetCutOff(spawnLightCutOff);
            lightToSpawn->transform.SetScale(glm::vec3(spawnLightIntensity/10));
            activeScene->Instantiate(*lightToSpawn);
        }
        spawnName = "default";
    }

    ImGui::End();
}

void LuaStuff()
{
    //Lua Stuff

    lua_State* lua = luaL_newstate();
    luaL_openlibs(lua);
    luaL_loadfile(lua, "main.lua");

    lua_call(lua, 0, 0);

    lua_getglobal(lua, "num");
    if (lua_isnumber(lua, -1)) {
        int num = lua_tonumber(lua, -1);
        printf("your lua num = %d\n", num);
    }
    lua_pop(lua, 1);

    lua_getglobal(lua, "MouseClick");
    lua_pushinteger(lua, 20);
    lua_pushinteger(lua, 30);
    lua_pushstring(lua, "Middle Button");

    lua_call(lua, 3, 4);

    int top = lua_gettop(lua);
    for (int i = 1; i <= top; i++) {
        if (!lua_isnil(lua, -1)) {
            int value = lua_tonumber(lua, -1);
            printf("[%d] = %d\n", i, value);
            lua_pop(lua, 1);
        }
    }

    lua_close(lua);
    //end of lua setup
}
void LoadSceneFromLua(const std::string& filename, core::Scene* scene,
    std::map<std::string, core::Model*>& models, core::LightObject* LO)
{
    lua_State* lua = luaL_newstate();
    luaL_openlibs(lua);

    printf("load scene with id %d with lua \n", scene->id);

    if (luaL_dofile(lua, filename.c_str()) != LUA_OK) {
        printf("Error loading file: %s\n", lua_tostring(lua, -1));
        lua_close(lua);
        return;
    }

    if (!lua_istable(lua, -1)) {
        printf("Error: %s  did not return a table \n", filename.c_str());
        lua_close(lua);
        return;
    }

    //models
    lua_getfield(lua, -1, "models");
    if (lua_istable(lua, -1)) {
        int numObjects = lua_rawlen(lua, -1);

        for (int i = 1; i <= numObjects; i++) {
            lua_rawgeti(lua, -1, i);

            lua_getfield(lua, -1, "model");
            std::string modelKey = lua_isstring(lua, -1) ? lua_tostring(lua, -1) : "";
            lua_pop(lua, 1);

            lua_getfield(lua, -1, "name");
            std::string modelName = lua_isstring(lua, -1) ? lua_tostring(lua, -1) : "Unnamed";
            lua_pop(lua, 1);

            lua_getfield(lua, -1, "diffuseMapIndex");
            int diffuseMapIndex = lua_isnumber(lua, -1) ? lua_tointeger(lua, -1) : -1;
            lua_pop(lua, 1);

            lua_getfield(lua, -1, "normalMapIndex");
            int normalMapIndex = lua_isnumber(lua, -1) ? lua_tointeger(lua, -1) : -1;
            lua_pop(lua, 1);

            float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
            lua_getfield(lua, -1, "color");
            if (lua_istable(lua, -1)) {
                lua_getfield(lua, -1, "r"); r = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "g"); g = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "b"); b = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "a"); a = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            }
            lua_pop(lua, 1);

            glm::vec3 pos = glm::vec3(0.0f);
            // float x = 0.0f, y = 0.0f, z = 0.0f;
            lua_getfield(lua, -1, "pos");
            if (lua_istable(lua, -1)) {
                lua_getfield(lua, -1, "x"); pos.x = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "y"); pos.y = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "z"); pos.z = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            }
            lua_pop(lua, 1);

            glm::vec3 scale = glm::vec3(1.0f);
            // float s = 0.0f, t = 0.0f, u = 0.0f;
            lua_getfield(lua, -1, "scale");
            if (lua_istable(lua, -1)) {
                lua_getfield(lua, -1, "x"); scale.x = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "y"); scale.y = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "z"); scale.z = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            }
            lua_pop(lua, 1);

            if (models.count(modelKey) && models[modelKey] != nullptr) {
                auto object = scene->Instantiate(*models[modelKey]);
                // printf("%s", object->GetName().c_str());
                object->SetName(modelName);
                object->material.SetColor(glm::vec4(r, g, b, a));
                object->transform.SetPosition(glm::vec3(pos.x, pos.y, pos.z));
                object->transform.SetScale(glm::vec3(scale.x, scale.y, scale.z));
                if (diffuseMapIndex >= 0 && diffuseMapIndex < DiffuseMaps.size()) {
                    object->material.SetDiffuseMap(DiffuseMaps[diffuseMapIndex]);
                }
                if (normalMapIndex >= 0 && normalMapIndex < NormalMaps.size()) {
                    object->material.SetNormalMap(NormalMaps[normalMapIndex]);
                }
            }

            lua_pop(lua, 1); //pop models[i]
        }
        lua_pop(lua, 1); // pop models
    }

    //light objects
    lua_getfield(lua, -1, "lightObjects");
    if (lua_istable(lua, -1)) {
        int numObjects = lua_rawlen(lua, -1);

        for (int i = 1; i <= numObjects; i++) {
            lua_rawgeti(lua, -1, i);

            lua_getfield(lua, -1, "name");
            std::string lightObjectName = lua_isstring(lua, -1) ? lua_tostring(lua, -1) : "Unnamed";
            lua_pop(lua, 1);

            float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
            lua_getfield(lua, -1, "color");
            if (lua_istable(lua, -1)) {
                lua_getfield(lua, -1, "r"); r = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "g"); g = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "b"); b = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "a"); a = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            }
            lua_pop(lua, 1);

            float x = 0.0f, y = 0.0f, z = 0.0f;
            lua_getfield(lua, -1, "pos");
            if (lua_istable(lua, -1)) {
                lua_getfield(lua, -1, "x"); x = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "y"); y = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "z"); z = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            }
            lua_pop(lua, 1);

            lua_getfield(lua, -1, "lightType");
            int lightType = lua_isnumber(lua, -1) ? lua_tointeger(lua, -1) : -1;
            lua_pop(lua, 1);

            float Co = 0.0f, Ci = 0.0f; //outer cutoff, inner cutoff
            lua_getfield(lua, -1, "cutOff");
            if (lua_istable(lua, -1)) {
                lua_getfield(lua, -1, "x"); Co = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
                lua_getfield(lua, -1, "y"); Ci = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            }
            lua_pop(lua, 1);

            if (LO != nullptr) {
                auto object = scene->Instantiate(*LO);
                object->SetName(lightObjectName);
                object->SetColor(glm::vec4(r, g, b, a));
                object->transform.SetPosition(glm::vec3(x, y, z));
                object->transform.SetScale(glm::vec3(object->GetIntensity() / 10.0f));
                if (lightType >= 0 && lightType < object->lightTypes.size()) {
                    object->SetLightType(lightType);
                }
                object->SetCutOff(glm::vec2(Co,Ci));
            }

            lua_pop(lua, 1); //pop lightObjects[i]
        }
        lua_pop(lua, 1); //pop lightObjects
    }

    //camera
    lua_getfield(lua, -1, "camera");
    if (lua_istable(lua, -1)) {
        glm::vec3 cameraPos;
        lua_getfield(lua, -1, "pos");
        if (lua_istable(lua, -1)) {
            lua_getfield(lua, -1, "x"); cameraPos.x = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            lua_getfield(lua, -1, "y"); cameraPos.y = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            lua_getfield(lua, -1, "z"); cameraPos.z = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
        }
        lua_pop(lua, 1); // pop pos

        glm::vec3 cameraRot;
        lua_getfield(lua, -1, "rot");
        if (lua_istable(lua, -1)) {
            lua_getfield(lua, -1, "x"); cameraRot.x = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            lua_getfield(lua, -1, "y"); cameraRot.y = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
            lua_getfield(lua, -1, "z"); cameraRot.z = static_cast<float>(lua_tonumber(lua, -1)); lua_pop(lua, 1);
        }
        lua_pop(lua, 1); // pop rot

        core::Camera* camera = &scene->camera;
        camera->transform.SetPosition(cameraPos);
        camera->Rotate(cameraRot);
        camera->UpdateCameraVectors();
        printf("position of camera set to (%f,%f,%f) \n", cameraPos.x, cameraPos.y, cameraPos.z);
    }
    lua_pop(lua, 1); //pop camera

    lua_pop(lua, 1);
    lua_close(lua);
}


int main()
{
    glfwInit();
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow *window = glfwCreateWindow(g_width, g_height, "LearnOpenGL", NULL, NULL);
    if (window == NULL) {
        printf("Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }

    glfwSwapInterval(VSyncEnabled ? 1 : 0); // 1 = Enable VSync, 0 = Disable VSync

    inputHandler.SetCamera(&activeScene->camera);
    inputHandler.SetWindow(window);
    inputHandler.SetupCallBacks();

    activeScene->camera.UpdateCameraVectors();

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    //Setup platforms
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 400");

    glEnable(GL_DEPTH_TEST);
    glFrontFace(GL_CCW);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const GLuint modelVertexShader = generateShader("shaders/modelVertex.vs", GL_VERTEX_SHADER);
    const GLuint fragmentShader = generateShader("shaders/fragment.fs", GL_FRAGMENT_SHADER);
    const GLuint textureShader = generateShader("shaders/texture.fs", GL_FRAGMENT_SHADER);

    const GLuint lightVertexShader = generateShader("shaders/LightVertex.vs", GL_VERTEX_SHADER);
    const GLuint lightFragmentShader = generateShader("shaders/LightFragment.fs", GL_FRAGMENT_SHADER);
    //frame buffer shaders
    const GLuint fbVertexShader = generateShader("shaders/vertex.vs", GL_VERTEX_SHADER);
    const GLuint fbFragmentShader = generateShader("shaders/fbFragment.fs", GL_FRAGMENT_SHADER);

    postProcessingHandler.SetShaders(fbVertexShader, fbFragmentShader);

    int success;
    char infoLog[512];
    const unsigned int modelShaderProgram = glCreateProgram();
    glAttachShader(modelShaderProgram, modelVertexShader);
    glAttachShader(modelShaderProgram, fragmentShader);
    glLinkProgram(modelShaderProgram);
    glGetProgramiv(modelShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(modelShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }
    const unsigned int textureShaderProgram = glCreateProgram();
    glAttachShader(textureShaderProgram, modelVertexShader);
    glAttachShader(textureShaderProgram, textureShader);
    glLinkProgram(textureShaderProgram);
    glGetProgramiv(textureShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(textureShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }
    const unsigned int lightShaderProgram = glCreateProgram();
    glAttachShader(lightShaderProgram, lightVertexShader);
    glAttachShader(lightShaderProgram, lightFragmentShader);
    glLinkProgram(lightShaderProgram);
    glGetProgramiv(lightShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(lightShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }

    //framebuffer program
    const unsigned int frameBufferShaderProgram = glCreateProgram();
    glAttachShader(frameBufferShaderProgram, fbVertexShader);
    glAttachShader(frameBufferShaderProgram, fbFragmentShader);
    glLinkProgram(frameBufferShaderProgram);
    glGetProgramiv(frameBufferShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(frameBufferShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }


    glDeleteShader(modelVertexShader);
    glDeleteShader(fragmentShader);
    glDeleteShader(textureShader);

    glDeleteShader(lightVertexShader);
    glDeleteShader(lightFragmentShader);

    glDeleteShader(fbVertexShader);
    glDeleteShader(fbFragmentShader);

#pragma region load models ---
    core::Mesh quad = core::Mesh::generateQuad();
    core::Model quadModel({quad});
    quadModel.SetName("quad");
    modelMap["quad"] = &quadModel;
    core::Model suz = core::AssimpLoader::loadModel("models/nonormalmonkey.obj");
    suz.SetName("suz");
    modelMap["suz"] = &suz;
    core::Model box = core::AssimpLoader::loadModel("models/RandoCubeForRenderingEnginesSmooth.obj");
    box.SetName("box");
    modelMap["box"] = &box;
    core::Model LTS = core::AssimpLoader::loadModel("models/LightTestSphere.obj");
    LTS.SetName("LTS");
    modelMap["LTS"] = &LTS;
    core::Model TestCube = core::AssimpLoader::loadModel("models/Cube.obj");
    TestCube.SetName("TestCube");
    modelMap["TestCube"] = &TestCube;
    core::LightObject LO("lightObject",lightPos, lightColor, 10.0f, &LTS);

    //Diffuse maps
    core::Texture NoDiffuse("textures/diffuse/None.png");
    NoDiffuse.name = "NoDiffuse";
    core::Texture ConcreteWallDiffuse("textures/diffuse/ConcreteWall_diffuse.png");
    ConcreteWallDiffuse.name = "ConcreteWallDiffuse";
    core::Texture EarthCrackDiffuse("textures/diffuse/EarthCrackDiffuse.png");
    EarthCrackDiffuse.name = "EarthCrackDiffuse";
    core::Texture HexagonPattern_Diffuse("textures/diffuse/HexagonPattern_Diffuse.png");
    HexagonPattern_Diffuse.name = "HexagonPattern_Diffuse";
    core::Texture IceDiffuse("textures/diffuse/IceDiffuse.png");
    IceDiffuse.name = "IceDiffuse";
    core::Texture RippleDiffuse("textures/diffuse/RippleDiffuse.png");
    RippleDiffuse.name = "RippleDiffuse";
    core::Texture WoodDiffuse("textures/diffuse/WoodDiffuse.png");
    WoodDiffuse.name = "WoodDiffuse";
    core::Texture CMGatoDiffuse("textures/diffuse/CMGaTo_crop.png");
    CMGatoDiffuse.name = "CMGaToDiffuse";
    core::Texture SpeakerDiffuse("textures/diffuse/SpeakerDiffuse.png");
    SpeakerDiffuse.name = "SpeakerDiffuse";
    DiffuseMaps = { &NoDiffuse, &ConcreteWallDiffuse, &EarthCrackDiffuse, &HexagonPattern_Diffuse, &IceDiffuse, &RippleDiffuse, &WoodDiffuse, &CMGatoDiffuse, &SpeakerDiffuse };
    core::Texture* ActiveDiffuseMap;

    ActiveDiffuseMap = &NoDiffuse; //0
    // ActiveDiffuseMap = &ConcreteWallDiffuse; //1
    // ActiveDiffuseMap = &EarthCrackDiffuse; //2
    // ActiveDiffuseMap = &HexagonPattern_Diffuse; //3
    // ActiveDiffuseMap = &IceDiffuse; //4
    // ActiveDiffuseMap = &RippleDiffuse; //5
    // ActiveDiffuseMap = &WoodDiffuse; //6
    // ActiveDiffuseMap = &CMGatoDiffuse; //7
    // ActiveDiffuseMap = &SpeakerDiffuse; //8

    //Normal maps
    core::Texture NoNormal("textures/normals/NoneNormal.png");
    NoNormal.name = "NoNormal";
    core::Texture ConcreteWallNormal("textures/normals/ConcreteWall_normal.png");
    ConcreteWallNormal.name = "ConcreteWallNormal";
    core::Texture EarthCrackNormal("textures/normals/EarthCrackNormal.png");
    EarthCrackNormal.name = "EarthCrackNormal";
    core::Texture HexagonPattern_Normal("textures/normals/HexagonPattern_Normal.png");
    HexagonPattern_Normal.name = "HexagonPattern_Normal";
    core::Texture IceNormal("textures/normals/IceNormals.png");
    IceNormal.name = "IceNormal";
    core::Texture RippleNormal("textures/normals/RippleNormal.png");
    RippleNormal.name = "RippleNormal";
    core::Texture WoodNormal("textures/normals/WoodNormals.png");
    WoodNormal.name = "WoodNormal";
    core::Texture CMGTGatoNormal("textures/normals/CMGaTo_crop_normal.png");
    CMGTGatoNormal.name = "CMGaToNormal";
    NormalMaps = { &NoNormal, &ConcreteWallNormal, &EarthCrackNormal, &HexagonPattern_Normal, &IceNormal, &RippleNormal, &WoodNormal, &CMGTGatoNormal };
    core::Texture* ActiveNormalMap;

    ActiveNormalMap = &NoNormal; //0
    // ActiveNormalMap = &ConcreteWallNormal; //1
    // ActiveNormalMap = &EarthCrackNormal; //2
    // ActiveNormalMap = &HexagonPattern_Normal; //3
    // ActiveNormalMap = &IceNormal; //4
    // ActiveNormalMap = &RippleNormal; //5
    // ActiveNormalMap = &WoodNormal; //6
    // ActiveNormalMap = &CMGTGatoNormal; //7

    quadModel.material.SetDiffuseMap(&NoDiffuse);
    quadModel.material.SetNormalMap(&NoNormal);
    suz.material.SetDiffuseMap(&NoDiffuse);
    suz.material.SetNormalMap(&NoNormal);
    box.material.SetDiffuseMap(&NoDiffuse);
    box.material.SetNormalMap(&NoNormal);
    LTS.material.SetDiffuseMap(&NoDiffuse);
    LTS.material.SetNormalMap(&NoNormal);
    TestCube.material.SetDiffuseMap(&NoDiffuse);
    TestCube.material.SetNormalMap(&NoNormal);

#pragma  endregion

    if (loadLuaExtras) {
        LuaStuff();
    }

    LoadSceneFromLua("Scene1.lua", &scene1, modelMap, &LO);
    LoadSceneFromLua("Scene2.lua", &scene2, modelMap, &LO);
    LoadSceneFromLua("Scene3.lua", &scene3, modelMap, &LO);

    scene2.GetLight("LightObject1")->SetIntensity(5);

    for (const auto &model : scene1.modelList) {
        if (model->material.GetDiffuseMap() == nullptr) {
            model->material.SetDiffuseMap(ActiveDiffuseMap);
        }
        if (model->material.GetNormalMap() == nullptr) {
            model->material.SetNormalMap(ActiveNormalMap);
        }
    }
    for (const auto &model : scene2.modelList) {
        if (model->material.GetDiffuseMap() == nullptr) {
            model->material.SetDiffuseMap(ActiveDiffuseMap);
        }
        if (model->material.GetNormalMap() == nullptr) {
            model->material.SetNormalMap(ActiveNormalMap);
        }
    }
    for (const auto &model : scene3.modelList) {
        if (model->material.GetDiffuseMap() == nullptr) {
            model->material.SetDiffuseMap(ActiveDiffuseMap);
        }
        if (model->material.GetNormalMap() == nullptr) {
            model->material.SetNormalMap(ActiveNormalMap);
        }
    }

    core::Mesh screenQuad = core::Mesh::generateQuad();
    core::Model screenQuadModel({screenQuad});


    glm::vec4 clearColor = glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    glClearColor(clearColor.r,
                 clearColor.g, clearColor.b, clearColor.a);

    // GLint colorMultUniformLocation = glGetUniformLocation(modelShaderProgram, "colorMult");

    postProcessingHandler.SetShaderProgram(frameBufferShaderProgram);
    postProcessingHandler.SetUniforms();

    postProcessingHandler.CreateFrameBuffer();

    double currentTime = glfwGetTime();
    double finishFrameTime = 0.0;
    float rotationStrength = 100.0f;
    double Xpos, Ypos;

    while (!glfwWindowShouldClose(window)) {
        postProcessingHandler.ScenePass();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        MainImGui();
        ImGuiObjectSpawner(DiffuseMaps[0], NormalMaps[0], &LO);

        processInput(window);
        glfwGetCursorPos(window, &Xpos, &Ypos);

        if (activeScene->id == scene1.id) {
            auto S1Monke = scene1.GetModel("Monke");
            if (S1Monke->active) {
                S1Monke->transform.Rotate(glm::vec3(0.0f, rotationStrength * deltaTime, 0.0f));
            }
            auto S1Monke2 =  scene1.GetModel("Monke2");
            if (S1Monke2->active) {
                S1Monke2->transform.Rotate(glm::vec3(0.0f, rotationStrength * deltaTime, 0.0f));
                S1Monke2->transform.RotateAround(glm::vec3(0.0f, rotationStrength * deltaTime, 0.0f), glm::vec3(3.0f, 0.0f, 0.0f));
            }
            auto S1Cube = scene1.GetModel("Cube");
            if (S1Cube->active) {
               S1Cube->transform.RotateAround(glm::vec3(0.0f, rotationStrength * deltaTime, rotationStrength * deltaTime), glm::vec3(5.0f, 0.0f, 2.0f));
            }
        }
        else if (activeScene->id == scene2.id) {
            auto S2Light1 = scene2.GetLight("LightObject1");
            if (S2Light1->active) {
                S2Light1->animTime += deltaTime;
                // S2Light1->transform.Translate(glm::vec3(0,sin(currentTime),0) * 0.005f);
                S2Light1->transform.SetPosition(glm::vec3(0.0, sin(S2Light1->animTime) * 4 - 1.5f, 5.0));
            }
        }

        //first model(monke)
        model_renderer.SetModelShaderProgram(modelShaderProgram);

        for (const auto &model : activeScene->modelList) {
            if (model->active) {
                model_renderer.DrawModel(*model, model->material.GetSpecularIntensity());
            }
        }

        model_renderer.SetModelShaderProgram(lightShaderProgram);

        for (const auto &light : activeScene->lightList) {
            if (light->active) {
                model_renderer.DrawLight(*light);
            }
        }

        postProcessingHandler.EffectPass(screenQuadModel);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
        finishFrameTime = glfwGetTime();
        deltaTime = static_cast<float>(finishFrameTime - currentTime);
        currentTime = finishFrameTime;

        frameCount++;
        fpsCheckTime += deltaTime;
        if (fpsCheckTime >= 1.0f)
        {
            fps = static_cast<int>(frameCount/fpsCheckTime);
            frameCount = 0;
            fpsCheckTime -= 1.0f;
        }
    }

    postProcessingHandler.DeleteFrameBuffers();
    glDeleteProgram(modelShaderProgram);
    glDeleteProgram(textureShaderProgram);
    glDeleteProgram(lightShaderProgram);
    glDeleteProgram(frameBufferShaderProgram);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}