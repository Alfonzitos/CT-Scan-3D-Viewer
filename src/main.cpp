#include <glad/glad.h>
#include <glfw3.h>
#include <glfw3native.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <vector>
#include <algorithm>
#include <codecvt>

#include "shader.h"
#include "handle_input.h"
#include "handle_dicom.h"
#include "mainHelpers.h"

#include <stb_image_write.h>

#include <filesystem>

#define INITIAL_WIDTH 800
#define INITIAL_HEIGHT 600

#define openGLProportionX 0.7
#define openGLProportionY 1
#define openGLDisplacementX 0.3
#define openGLDisplacementY 0.0

#define BGCOLOR 0.1f, 0.1f, 0.15f, 1.0f
#define BGCOLORVIEWPORT 0.0f, 0.0f, 0.0f, 1.0f

GLFWwindow *programInit();

std::vector<float> axisVerts =
    {
        // positions         // colors
        0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,  // start  x
        10.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // end x

        0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f,  // start y
        0.0f, 10.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, // end y

        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, // start  z
        0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 1.0f, 1.0f // end z
};

int main()
{
    GLFWwindow *window = programInit();
    Input input(window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    (void)io;

    ImGui::StyleColorsDark();
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = ImVec4(BGCOLOR);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 430");

    std::string shaderRoot = std::string(SIM_PROJECT_ROOT) + "/src/shaders/";

    Shader volumeShader(
        shaderRoot + "marching.vs",
        shaderRoot + "marching.fs");

    Shader lineShader(
        shaderRoot + "axis.vs",
        shaderRoot + "axis.fs");

    Shader sideViewShader(
        shaderRoot + "normalScan.vs",
        shaderRoot + "normalScan.fs");

    // unit box
    std::vector<float> boxVerts = buildBox(0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);

    // rendering box
    GLuint boxVBO;
    GLuint boxVAO;
    // helper func to clean up main
    setupBoxVAOVBO(boxVBO, boxVAO, boxVerts);

    // direction axises
    GLuint axisVBO;
    GLuint axisVAO;
    // helper func to clean up main
    setupAxisVAOVBO(axisVBO, axisVAO, axisVerts);

    GLuint miniFBO = 0;
    GLuint miniTex = 0;
    GLuint sideViewVAO = 0;

    int miniWidth = 1;
    int miniHeight = 1;

    int sideViewAxis = 2;
    float sideViewSlice = 0.5f;

    const char *sideViewNames[] =
        {
            "Sagittal",
            "Frontal",
            "Axial"};

    glGenFramebuffers(1, &miniFBO);

    glGenTextures(1, &miniTex);
    glBindTexture(GL_TEXTURE_2D, miniTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, miniWidth, miniHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindFramebuffer(GL_FRAMEBUFFER, miniFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, miniTex, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glGenVertexArrays(1, &sideViewVAO);

    GLuint largeFbo = 0;
    GLuint colorTex = 0;
    int renderWidth = INITIAL_WIDTH * openGLProportionX;
    int renderHeight = INITIAL_HEIGHT * openGLProportionY;
    int savedViewportW = renderWidth;
    int savedViewportH = renderHeight;

    glGenFramebuffers(1, &largeFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, largeFbo);

    // color texture
    glGenTextures(1, &colorTex);
    glBindTexture(GL_TEXTURE_2D, colorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, renderWidth, renderHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex, 0);

    glm::vec3 camPos(glm::vec3(0.0f, 0.0f, 3.0f));
    glm::vec3 camTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 camUp = glm::vec3(0.0f, 1.0f, 0.0f);

    Dicom dicomObj;
    std::string selectedFolder;
    bool hasReadFirst = false;
    bool reloadFolder = false;
    CTRetVal retval = dicomObj.read_CT_DICOM("");

    // main loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());

        int currentWinW, currentWinH;
        glfwGetWindowSize(window, &currentWinW, &currentWinH);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowSize(ImVec2(currentWinW * (1 - openGLProportionX), currentWinH * 1), ImGuiCond_Always);

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);

        ImGui::Begin("Controls", nullptr,
                     ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoCollapse);

        ImGui::TextWrapped("Folder: %s", selectedFolder.empty() ? "No folder selected" : selectedFolder.c_str());
        
        if (ImGui::Button("Load DICOM Folder"))
        {
            selectedFolder = selectFolder();
            if (!selectedFolder.empty())
                reloadFolder = true;
        }
        if (ImGui::Button("Save view to PNG"))
        {

            bool res = writeViewportToPng(largeFbo, savedViewportW, savedViewportH);
            if (!res)
            {
                std::cout << "user canceled saving file" << std::endl;
            }
        }

        ImGui::Separator();
        ImGui::Text("Cut Planes");

        ImGui::SliderFloat("X Min", &input.state.x_cut_neg, 0.0f, 1.0f);
        ImGui::SliderFloat("X Max", &input.state.x_cut_pos, 0.0f, 1.0f);
        ImGui::Separator();
        ImGui::SliderFloat("Y Min", &input.state.y_cut_neg, 0.0f, 1.0f);
        ImGui::SliderFloat("Y Max", &input.state.y_cut_pos, 0.0f, 1.0f);
        ImGui::Separator();
        ImGui::SliderFloat("Z Min", &input.state.z_cut_neg, 0.0f, 1.0f);
        ImGui::SliderFloat("Z Max", &input.state.z_cut_pos, 0.0f, 1.0f);

        ImGui::Separator();
        ImGui::SliderFloat("Opacity", &input.state.opacity, 0.0f, 1.0f);
        ImGui::SliderFloat("Density Cutoff", &input.state.threshold, 0.0f, 0.5f);

        ImGui::Separator();
        ImGui::Checkbox("Highlight High Density Areas", &input.state.showBone);

        ImGui::Separator();

        float width = ImGui::GetContentRegionAvail().x;
        float buttonSize = ImGui::GetFrameHeight();
        float textWidth = ImGui::CalcTextSize("Change Angle").x;

        if (ImGui::ArrowButton("##left", ImGuiDir_Left))
        {
            sideViewAxis--;
            if (sideViewAxis < 0)
                sideViewAxis = 2;
        }

        ImGui::SameLine();
        ImGui::SetCursorPosX((width - ImGui::CalcTextSize(sideViewNames[sideViewAxis]).x) * 0.5f);
        ImGui::Text("%s", sideViewNames[sideViewAxis]);

        ImGui::SameLine();
        ImGui::SetCursorPosX(width - buttonSize);

        if (ImGui::ArrowButton("##right", ImGuiDir_Right))
        {
            sideViewAxis++;
            if (sideViewAxis > 2)
                sideViewAxis = 0;
        }
        ImGui::SliderFloat("Slice", &sideViewSlice, 0.0f, 1.0f);

        if (reloadFolder)
        {
            retval = dicomObj.read_CT_DICOM(selectedFolder);
            reloadFolder = false;
        }

        if (!retval.readSucess)
        {
            ImGui::Separator();

            ImVec2 sideViewportSize = ImGui::GetContentRegionAvail();
            sideViewportSize.x = std::max(1.0f, sideViewportSize.x);
            sideViewportSize.y = std::max(1.0f, sideViewportSize.y);

            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(BGCOLORVIEWPORT));
            ImGui::BeginChild("##emptySideViewport", sideViewportSize, false);
            ImGui::EndChild();
            ImGui::PopStyleColor();

            ImGui::End();

            ImGui::Render();

            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            int fbW, fbH;
            glfwGetFramebufferSize(window, &fbW, &fbH);
            glViewport(0, 0, fbW, fbH);

            glClearColor(BGCOLORVIEWPORT);
            glClear(GL_COLOR_BUFFER_BIT);

            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        ImGui::Separator();

        ImVec2 sideViewportSize = ImGui::GetContentRegionAvail();

        int sideW = std::max(1, (int)sideViewportSize.x);
        int sideH = std::max(1, (int)sideViewportSize.y);

        if (sideW != miniWidth || sideH != miniHeight)
        {
            miniWidth = sideW;
            miniHeight = sideH;

            glBindTexture(GL_TEXTURE_2D, miniTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, miniWidth, miniHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, miniFBO);
        glViewport(0, 0, miniWidth, miniHeight);

        glDisable(GL_DEPTH_TEST);
        glClearColor(BGCOLORVIEWPORT);
        glClear(GL_COLOR_BUFFER_BIT);

        sideViewShader.use();

        sideViewShader.setUniInt("volumeTex", 0);
        sideViewShader.setUniInt("axis", sideViewAxis);
        sideViewShader.setUniFloat("slice", sideViewSlice);

        sideViewShader.setUniFloat("windowMin", -1000.0f);
        sideViewShader.setUniFloat("windowMax", 1000.0f);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_3D, retval.texture);

        glBindVertexArray(sideViewVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ImGui::Image(
            (ImTextureID)(intptr_t)miniTex,
            sideViewportSize,
            ImVec2(0, 1),
            ImVec2(1, 0));

        ImGui::End();

        ImGui::SetNextWindowSize(ImVec2(currentWinW * openGLProportionX, currentWinH * openGLProportionY), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(currentWinW * openGLDisplacementX, currentWinH * openGLDisplacementY));
        ImGui::Begin("CT View", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove);

        ImVec2 viewportSize = ImGui::GetContentRegionAvail();

        int vpW = std::max(1, (int)viewportSize.x);
        int vpH = std::max(1, (int)viewportSize.y);

        savedViewportW = vpW;
        savedViewportH = vpH;

        resizeFBO(colorTex, vpW, vpH);

        glBindFramebuffer(GL_FRAMEBUFFER, largeFbo);

        glEnable(GL_DEPTH_TEST);
        glViewport(0, 0, vpW, vpH);

        glClearColor(BGCOLORVIEWPORT);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 model;
        glm::mat4 view;
        glm::mat4 projection;

        view = glm::lookAt(camPos, camTarget, camUp);

        projection = glm::perspective(glm::radians(45.0f),
                                      (float)vpW / (float)vpH,
                                      0.1f, 100.0f);

        // preserve physical aspect ratio
        float maxDim = std::max(retval.physXYZ[0], std::max(retval.physXYZ[1], retval.physXYZ[2]));
        glm::vec3 scale = (retval.physXYZ / maxDim) * glm::vec3(2.0f);

        // put center of box at 0,0,0, scale, then rotate
        glm::mat4 T = glm::translate(glm::mat4(1.0f), glm::vec3(-0.5f, -0.5f, -0.5f));
        glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);
        glm::mat4 R = input.state.modelRotation;

        model = R * S * T; // changing coordinate system to world space

        volumeShader.use();

        volumeShader.setUniInt("volumeTex", 0);

        volumeShader.setUniFloat("stepSize", 0.002f);                  // derived from 1/512 which is amount of x/y planes
        volumeShader.setUniFloat("opacityScale", input.state.opacity); // changing opacity => contrast ish
        volumeShader.setUniFloat("threshold", input.state.threshold);

        volumeShader.setUniMat4("model", model);
        volumeShader.setUniMat4("view", view);
        volumeShader.setUniMat4("projection", projection);

        volumeShader.setUniFloat("xCutNeg", input.state.x_cut_neg);
        volumeShader.setUniFloat("xCutPos", input.state.x_cut_pos);
        volumeShader.setUniFloat("yCutNeg", input.state.y_cut_neg);
        volumeShader.setUniFloat("yCutPos", input.state.y_cut_pos);
        volumeShader.setUniFloat("zCutNeg", input.state.z_cut_neg);
        volumeShader.setUniFloat("zCutPos", input.state.z_cut_pos);

        volumeShader.setUniFloat("showBone", input.state.showBone);

        glm::mat4 invModel = glm::inverse(model); // converts the cubes world coordinates to local coords [0,1]^3
        glm::mat4 invView = glm::inverse(view);   // camera is no longer at 0,0,0 but at real coords due to inverting the view matrix

        glm::vec3 cameraWorld = glm::vec3(invView * glm::vec4(0, 0, 0, 1)); // 0,0,0 vec4 is the current camera position in "view space",
                                                                            // Taking inverse view of 0,0,0 gives cameras world coordinates

        glm::vec3 cameraObj = glm::vec3(invModel * glm::vec4(cameraWorld, 1)); // shifts "world camera" coords into
                                                                               // the cubes local space/coordinates,
                                                                               // applying the inverse model matrix to the camera
                                                                               // puts it relative the object when object is at 0,0,0

        volumeShader.setUniVec3("cameraPosObj", cameraObj);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_3D, retval.texture);

        glBindVertexArray(boxVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        int axisSize = 140;
        int padding = 10;

        glViewport(padding, padding, axisSize, axisSize);

        glm::mat4 axisView =
            glm::lookAt(glm::vec3(0.0f, 0.0f, 3.0f),  // camera position
                        glm::vec3(0.0f, 0.0f, 0.0f),  // look at origin
                        glm::vec3(0.0f, 1.0f, 0.0f)); // up

        // axis cam, small perspective => depth
        glm::mat4 axisProjection =
            glm::perspective(glm::radians(10.0f), 1.0f, 0.1f, 10.0f);

        glm::mat4 axisModel = input.state.modelRotation;
        axisModel = glm::scale(axisModel, glm::vec3(0.03f)); // because axis is length 50

        lineShader.use();
        lineShader.setUniMat4("model", axisModel);
        lineShader.setUniMat4("view", axisView);
        lineShader.setUniMat4("projection", axisProjection);

        glLineWidth(3.0f);
        glBindVertexArray(axisVAO);
        glDrawArrays(GL_LINES, 0, 6);

        glViewport(0, 0, currentWinW, currentWinH);

        ImVec2 imagePos = ImGui::GetCursorScreenPos();

        ImGui::Image((ImTextureID)(intptr_t)colorTex,
                     viewportSize,
                     ImVec2(0, 1), // flip vertically cuz openGL
                     ImVec2(1, 0));

        bool viewportHovered = ImGui::IsItemHovered();
        if (viewportHovered)
        {
            if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
            {
                ImVec2 deltaMouse = io.MouseDelta;
                input.handleMouse(deltaMouse.x, deltaMouse.y);
            }
            if (io.MouseWheel != 0.0f)
            {

                float mouseX = io.MousePos.x;
                float mouseY = io.MousePos.y;

                glm::vec3 rayDir = screenToWorldRay(
                    mouseX, mouseY,
                    imagePos.x, imagePos.y,
                    viewportSize.x, viewportSize.y,
                    view, projection);

                float zoomAmount = io.MouseWheel * 0.2f;

                camPos += rayDir * zoomAmount;
                camTarget += rayDir * zoomAmount;
            }
        }

        ImGui::End();

        // Render dearimgui to default framebuffer
        ImGui::Render();

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    return 0;
}

GLFWwindow *programInit()
{
    // GLFW & GLAD SETUP
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(INITIAL_WIDTH, INITIAL_HEIGHT, "CT SCAN 3D VIEW", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "GLFWWindow creation failed" << std::endl;
        glfwTerminate();
        exit(-1);
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)(glfwGetProcAddress)))
    {
        std::cout << "GLAD initialization failed" << std::endl;
        exit(-1);
    }
    glViewport(0, 0, INITIAL_WIDTH, INITIAL_HEIGHT);
    return window;
}
