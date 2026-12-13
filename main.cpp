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

//JJN Vars
float aspectRatio = float(g_width) / float(g_height);
core::Camera camera(aspectRatio);
glm::vec3 lightPos = glm::vec3(0.0f, 3.0f, 5.0f);
glm::vec4 lightColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
GLenum drawMode = GL_TRIANGLES;
float colorMult = 0.0f;
float deltaTime = 0.0f;
core::InputHandler inputHandler;
core::Scene scene1(0);
core::Scene scene2(1);
core::Scene scene3(2);
core::Scene* ActiveScene = &scene1;
core::modelRenderer model_renderer(0, ActiveScene,&camera, &drawMode);
//check renderdoc
//framebuffer
    unsigned int framebuffer;
    unsigned int textureColorbuffer;
    unsigned int rbo;
core::PostProcessing postProcessingHandler(framebuffer, textureColorbuffer, rbo, g_width, g_height);
std::vector<core::Texture*> NormalMaps;
std::map<std::string, core::Model*> modelMap;
std::map<std::string, core::Model*> Scene1Models;
std::map<std::string, core::LightObject*> Scene1LightObjects;
std::map<std::string, core::Model*> Scene2Models;
std::map<std::string, core::LightObject*> Scene2LightObjects;
std::map<std::string, core::Model*> Scene3Models;
std::map<std::string, core::LightObject*> Scene3LightObjects;

bool loadLua = true;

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
    camera.ChangeAspectRatio(aspectRatio);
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

void ImGuiTab(core::Model* model)
{
    if (ImGui::CollapsingHeader(model->GetName().c_str()))
    {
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
            ImGui::TreePop();
        }
        if (ImGui::TreeNode("Material")) {
            core::Texture* newNormalMap = model->material.GetNormalMap();

            if (ImGui::BeginCombo("##combo", newNormalMap->name.c_str())) // The second parameter is the label previewed before opening the combo.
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
            if (ImGui::ColorEdit3("_Color", &newColor[0])) {
                model->material.SetColor(newColor);
            }
            float newSpecularIntensity = model->material.GetSpecularIntensity();
            if (ImGui::InputFloat ("_Specular_Intensity", &newSpecularIntensity, 1)) {
                model->material.SetSpecularIntensity(newSpecularIntensity);
            }
            float newSmoothness = model->material.GetSmoothness();
            if (ImGui::InputFloat ("_Smoothness", &newSmoothness, 1)) {
                model->material.SetSmoothness(newSmoothness);
            }
            ImGui::TreePop();
        }
    }
}
void ImGuiTab(core::LightObject* lightObject)
{
    if (ImGui::CollapsingHeader(lightObject->GetName().c_str())) {
        if (lightObject->GetSelectedType() != 1) {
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
            if (ImGui::ColorEdit3("Light Color:", glm::value_ptr(newColor))) {
                lightObject->SetColor(newColor);
            }
            if (lightObject->GetSelectedType() == 0) {
                float newIntensity = lightObject->GetIntensity();
                if (ImGui::DragFloat("Light Intensity:", &newIntensity, 1, 0,1e6)) {
                    lightObject->SetIntensity(newIntensity);
                    lightObject->transform.SetScale(glm::vec3(newIntensity/10));
                }
            }
            ImGui::TreePop();
        }
        int newSelectedType = lightObject->GetSelectedType();
        if (ImGui::Combo("LightType", &newSelectedType, lightObject->lightTypes.data(), static_cast<int>(lightObject->lightTypes.size())))
        {
            // printf("%d", newSelectedType);
            lightObject->SetSelectedType(newSelectedType);
        }
        if (lightObject->GetSelectedType() != 0) {
            glm::vec3 newDirection = lightObject->GetDirection();
            if (ImGui::DragFloat3("Direction", value_ptr(newDirection)))
            {
                lightObject->SetDirection(newDirection);
            }
            if (lightObject->GetSelectedType() == 2) {
                glm::vec2 newCutOff = lightObject->GetCutOff();
                if (ImGui::DragFloat2("CutOff", value_ptr(newCutOff)))
                {
                    lightObject->SetCutOff(newCutOff);
                }
            }
        }
    }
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
    std::map<std::string, core::Model*>& models, core::LightObject* LO,
    std::map<std::string, core::Model*>& spawnedModels, std::map<std::string, core::LightObject*>& spawnedLightObjects)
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
                if (normalMapIndex != -1) {
                    object->material.SetNormalMap(NormalMaps[normalMapIndex]);
                }

                spawnedModels[modelName] = object;
            }

            lua_pop(lua, 1); //pop models[i]
        }
        lua_pop(lua, 1); // pop models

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

                if (LO != nullptr) {
                    auto object = scene->Instantiate(*LO);
                    object->SetName(lightObjectName);
                    object->SetColor(glm::vec4(r, g, b, a));
                    object->transform.SetPosition(glm::vec3(x, y, z));
                    object->transform.SetScale(glm::vec3(object->GetIntensity() / 10.0f));

                    spawnedLightObjects[lightObjectName] = object;
                }

                lua_pop(lua, 1);
            }
        }
    }

    lua_pop(lua, 2);
    lua_close(lua);
    //
    // core::LightObject* lightObject1 = scene1.Instantiate(*LO);
    // lightObject1->SetName("LightObject1");
    // lightObject1->SetColor(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    // lightObject1->transform.Translate(glm::vec3(5,0,0));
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


    inputHandler.SetCamera(&camera);
    inputHandler.SetWindow(window);
    inputHandler.SetupCallBacks();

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
    const GLint fbVertexShader = generateShader("shaders/vertex.vs", GL_VERTEX_SHADER);
    const GLint fbFragmentShader = generateShader("shaders/fbFragment.fs", GL_FRAGMENT_SHADER);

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

    glDeleteShader(fbVertexShader);
    glDeleteShader(fbFragmentShader);

#pragma region load models ---
    core::Mesh quad = core::Mesh::generateQuad();
    core::Texture cmgtGatoTexture("textures/CMGaTo_crop.png");
    core::Model quadModel({quad});
    modelMap["quad"] = &quadModel;
    core::Model suz = core::AssimpLoader::loadModel("models/nonormalmonkey.obj");
    modelMap["suz"] = &suz;
    core::Model box = core::AssimpLoader::loadModel("models/RandoCubeForRenderingEnginesSmooth.obj");
    modelMap["box"] = &box;
    core::Model LTS = core::AssimpLoader::loadModel("models/LightTestSphere.obj");
    modelMap["LTS"] = &LTS;
    core::Model TestCube = core::AssimpLoader::loadModel("models/Cube.obj");
    modelMap["TestCube"] = &TestCube;
    core::LightObject LO("lightObject",lightPos, lightColor, 10.0f, &LTS);

    core::Texture ConcreteWallNormal("textures/ConcreteWall_normal.png");
    ConcreteWallNormal.name = "ConcreteWallNormal";
    core::Texture EarthCrackNormal("textures/EarthCrackNormal.png");
    EarthCrackNormal.name = "EarthCrackNormal";
    core::Texture HexagonPattern_Normal("textures/HexagonPattern_Normal.png");
    HexagonPattern_Normal.name = "HexagonPattern_Normal";
    core::Texture IceNormal("textures/IceNormals.png");
    IceNormal.name = "IceNormal";
    core::Texture RippleNormal("textures/RippleNormal.png");
    RippleNormal.name = "RippleNormal";
    core::Texture WoodNormal("textures/WoodNormals.png");
    WoodNormal.name = "WoodNormal";
    core::Texture NoNormal("textures/None.png");
    NoNormal.name = "NoNormal";
    NormalMaps = { &ConcreteWallNormal, &EarthCrackNormal, &HexagonPattern_Normal, &IceNormal, &RippleNormal, &WoodNormal, &NoNormal };
    core::Texture* ActiveNormalMap;

    // ActiveNormalMap = &ConcreteWallNormal; //0
    // ActiveNormalMap = &EarthCrackNormal; //1
    // ActiveNormalMap = &HexagonPattern_Normal; //2
    // ActiveNormalMap = &IceNormal; //3
    ActiveNormalMap = &RippleNormal; //4
    // ActiveNormalMap = &WoodNormal; //5
    // ActiveNormalMap = &NoNormal; //6

#pragma  endregion

    if (loadLua) {
        // LuaStuff();
        LoadSceneFromLua("Scene1.lua", &scene1, modelMap, &LO, Scene1Models, Scene1LightObjects);
        LoadSceneFromLua("Scene2.lua", &scene2, modelMap, &LO, Scene2Models, Scene2LightObjects);
        LoadSceneFromLua("Scene3.lua", &scene3, modelMap, &LO, Scene3Models, Scene3LightObjects);

        Scene2LightObjects["LightObject1"]->SetIntensity(5);

        for (const auto &model : scene1.modelList) {
            if (model->material.GetNormalMap() == nullptr) {
                model->material.SetNormalMap(ActiveNormalMap);
            }
        }
        for (const auto &model : scene2.modelList) {
            if (model->material.GetNormalMap() == nullptr) {
                model->material.SetNormalMap(ActiveNormalMap);
            }
        }
        for (const auto &model : scene3.modelList) {
            if (model->material.GetNormalMap() == nullptr) {
                model->material.SetNormalMap(ActiveNormalMap);
            }
        }
    }
    else {
#pragma region Scene1 ---

    core::Model* quad = scene1.Instantiate(quadModel);
    quad->transform.Translate(glm::vec3(0,0,-5));
    quad->transform.Scale(glm::vec3(5, 5, 1));
    // quadModel.rotate(glm::vec3(0,0,1), glm::radians(180.0f));
    quad->SetName("QuadModel");

    core::Model* suzanne = scene1.Instantiate(suz);
    core::Model* suzanne2 = scene1.Instantiate(suz);
    suzanne->SetName("Monke");
    suzanne2->SetName("Monke2");
    suzanne->material.SetColor(glm::vec4(0.6f,.3f,0.0f,1.0f));
    suzanne2->material.SetColor(glm::vec4(0.6f,.3f,0.0f,1.0f));
    suzanne->material.SetSpecularIntensity(1e6);
    suzanne2->material.SetSpecularIntensity(1e6);

    core::Model* cube = scene1.Instantiate(box);
    cube->material.SetColor(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    cube->SetName("Cube");

    core::Model* lightTestSphere = scene1.Instantiate(LTS);
    core::Model* lightTestSphere2 = scene1.Instantiate(LTS);
    core::Model* lightTestSphere3 = scene1.Instantiate(LTS);
    core::Model* lightTestSphere4 = scene1.Instantiate(LTS);
    lightTestSphere->SetName("LightTestSphere");
    lightTestSphere2->SetName("LightTestSphere2");
    lightTestSphere3->SetName("LightTestSphere3");
    lightTestSphere4->SetName("LightTestSphere4");
    lightTestSphere->material.SetColor(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
    lightTestSphere2->material.SetColor(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
    lightTestSphere3->material.SetColor(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
    lightTestSphere4->material.SetColor(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));

    lightTestSphere->transform.Translate(glm::vec3(-8,0,1));
    lightTestSphere2->transform.Translate(glm::vec3(8,0,1));
    lightTestSphere3->transform.Translate(glm::vec3(0,8,1));
    lightTestSphere4->transform.Translate(glm::vec3(0,-8,1));

    core::LightObject* lightObject1 = scene1.Instantiate(LO);
    core::LightObject* lightObject2 = scene1.Instantiate(LO);
    core::LightObject* lightObject3 = scene1.Instantiate(LO);
    lightObject1->SetName("LightObject1");
    lightObject2->SetName("LightObject2");
    lightObject3->SetName("LightObject3");
    lightObject1->SetColor(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    lightObject1->transform.Translate(glm::vec3(5,0,0));
    lightObject1->transform.SetScale(glm::vec3(lightObject1->GetIntensity()/10));
    lightObject2->SetColor(glm::vec4(0.0f, 0.0f, 1.0f, 1.0f));
    lightObject2->transform.Translate(glm::vec3(-5,0,0));
    lightObject2->transform.SetScale(glm::vec3(lightObject2->GetIntensity()/10));
    lightObject3->transform.SetScale(glm::vec3(lightObject3->GetIntensity()/10));

    for (const auto &model : scene1.modelList) {
        if (model->material.GetNormalMap() == nullptr) {
            model->material.SetNormalMap(ActiveNormalMap);
        }
    }

#pragma endregion
#pragma region Scene2 ---
    core::Model* testingCube = scene2.Instantiate(TestCube);
    testingCube->SetName("TestCube");
    testingCube->transform.Translate(glm::vec3(-5,0,0));
    testingCube->material.SetColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    testingCube->material.SetNormalMap(&RippleNormal);

    core::Model* lightTestSphere5 = scene2.Instantiate(LTS);
    core::Model* lightTestSphere6 = scene2.Instantiate(LTS);
    core::Model* lightTestSphere7 = scene2.Instantiate(LTS);
    core::Model* lightTestSphere8 = scene2.Instantiate(LTS);
    core::Model* lightTestSphere9 = scene2.Instantiate(LTS);
    core::Model* lightTestSphere10 = scene2.Instantiate(LTS);
    core::Model* lightTestSphere11 = scene2.Instantiate(LTS);

    lightTestSphere5->SetName("LightTestSphere5");
    lightTestSphere6->SetName("LightTestSphere6");
    lightTestSphere7->SetName("LightTestSphere7");
    lightTestSphere8->SetName("LightTestSphere8");
    lightTestSphere9->SetName("LightTestSphere9");
    lightTestSphere10->SetName("LightTestSphere10");
    lightTestSphere11->SetName("LightTestSphere11");

    lightTestSphere5->material.SetColor(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
    lightTestSphere6->material.SetColor(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
    lightTestSphere7->material.SetColor(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
    lightTestSphere8->material.SetColor(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
    lightTestSphere9->material.SetColor(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
    lightTestSphere10->material.SetColor(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
    lightTestSphere11->material.SetColor(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));

    lightTestSphere5->transform.Translate(glm::vec3(-2,1,0));
    lightTestSphere6->transform.Translate(glm::vec3(2,1,0));
    lightTestSphere7->transform.Translate(glm::vec3(-3,-4,0));
    lightTestSphere8->transform.Translate(glm::vec3(-1.5,-4.5,0));
    lightTestSphere9->transform.Translate(glm::vec3(0,-5,0));
    lightTestSphere10->transform.Translate(glm::vec3(1.5,-4.5,0));
    lightTestSphere11->transform.Translate(glm::vec3(3,-4,0));

    core::LightObject* lightObject4 = scene2.Instantiate(LO);
    lightObject4->SetName("LightObject4");
    lightObject4->SetColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    lightObject4->SetIntensity(5);
    lightObject4->transform.Translate(glm::vec3(0,-1,5));
    lightObject4->transform.SetScale(glm::vec3(lightObject4->GetIntensity()/10));

    for (const auto &model : scene2.modelList) {
        if (model->material.GetNormalMap() == nullptr) {
            model->material.SetNormalMap(ActiveNormalMap);
        }
    }

#pragma endregion
    }

    core::Mesh screenQuad = core::Mesh::generateQuad();
    core::Model screenQuadModel({quad});

    camera.UpdateCameraVectors();

    glm::vec4 clearColor = glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    glClearColor(clearColor.r,
                 clearColor.g, clearColor.b, clearColor.a);

    // GLint colorMultUniformLocation = glGetUniformLocation(modelShaderProgram, "colorMult");

    GLint textureModelUniform = glGetUniformLocation(textureShaderProgram, "mvpMatrix");
    GLint textureUniform = glGetUniformLocation(textureShaderProgram, "text");

    postProcessingHandler.SetShaderProgram(frameBufferShaderProgram);
    postProcessingHandler.SetUniforms();

    postProcessingHandler.CreateFrameBuffer();

    double currentTime = glfwGetTime();
    double finishFrameTime = 0.0;
    float rotationStrength = 100.0f;
    double Xpos, Ypos;

    while (!glfwWindowShouldClose(window)) {

        postProcessingHandler.ScenePass();

        // // first pass of framebuffer
        // glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        // glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        // glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // we're not using the stencil buffer now
        // glEnable(GL_DEPTH_TEST);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Raw Engine v2");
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
            if (ActiveScene == &scene1) {
                ActiveScene = &scene2;
                model_renderer.SetActiveScene(ActiveScene);
            }
            else if (ActiveScene == &scene2) {
                ActiveScene = &scene3;
                model_renderer.SetActiveScene(ActiveScene);
            }
            else {
                ActiveScene = &scene1;
                model_renderer.SetActiveScene(ActiveScene);
            }
        }

        ImGui::BeginTabBar("Hierarchy");
        if (ImGui::BeginTabItem("Models")) {
            int i = 0;
            for (const auto& model : ActiveScene->modelList) {
                ImGui::PushID(i);
                ImGuiTab(model.get());
                ImGui::PopID();
                i++;
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Lighting")) {
            int i = 0;
            for (const auto& lightObject : ActiveScene->lightList) {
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

        processInput(window);
        glfwGetCursorPos(window, &Xpos, &Ypos);

        if (ActiveScene->id == scene1.id) {
            Scene1Models["Monke"]->transform.Rotate(glm::vec3(0.0f, rotationStrength * deltaTime, 0.0f));
            Scene1Models["Monke2"]->transform.Rotate(glm::vec3(0.0f, rotationStrength * deltaTime, 0.0f));
            Scene1Models["Monke2"]->transform.RotateAround(glm::vec3(0.0f, rotationStrength * deltaTime, 0.0f), glm::vec3(3.0f, 0.0f, 0.0f));
            Scene1Models["Cube"]->transform.RotateAround(glm::vec3(0.0f, rotationStrength * deltaTime, rotationStrength * deltaTime), glm::vec3(5.0f, 0.0f, 2.0f));

            glUseProgram(textureShaderProgram);
            glUniformMatrix4fv(textureModelUniform, 1, GL_FALSE, glm::value_ptr(camera.GetProjectionMatrix() * camera.GetViewMatrix() *  Scene1Models["QuadModel"]->transform.getTransformMatrix()));
            glActiveTexture(GL_TEXTURE0);
            glUniform1i(textureUniform, 0);
            glBindTexture(GL_TEXTURE_2D, cmgtGatoTexture.getId());
            Scene1Models["QuadModel"]->render(drawMode);
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
        }
        else if (ActiveScene->id == scene2.id) {
            // lightObject4->transform.Translate(glm::vec3(0,sin(currentTime),0) * 0.05f);
            // Scene2LightObjects["LightObject1"]->transform.Translate(glm::vec3(0,sin(currentTime),0) * 0.005f);
            Scene2LightObjects["LightObject1"]->transform.SetPosition(glm::vec3(0.0, sin(currentTime) * 4 - 1.5f, 5.0));
        }

        //first model(monke)
        model_renderer.SetModelShaderProgram(modelShaderProgram);

        for (const auto &model : ActiveScene->modelList) {
            model_renderer.DrawModel(*model, model->material.GetSpecularIntensity());
        }

        model_renderer.SetModelShaderProgram(lightShaderProgram);

        for (const auto &light : ActiveScene->lightList) {
            model_renderer.DrawLight(*light);
        }

        postProcessingHandler.EffectPass(screenQuadModel);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
        finishFrameTime = glfwGetTime();
        deltaTime = static_cast<float>(finishFrameTime - currentTime);
        currentTime = finishFrameTime;
    }

    glDeleteProgram(modelShaderProgram);
    glDeleteFramebuffers(1, &framebuffer);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}