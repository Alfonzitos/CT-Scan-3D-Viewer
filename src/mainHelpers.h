#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>
#include <string>
#include <iostream>

#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <commdlg.h>
#include <string>
#include <codecvt>

std::string selectFolder();

glm::vec3 screenToWorldRay(
    float mouseX, float mouseY,
    float viewportXpos, float viewportYpos,
    float viewportWidth, float viewportHeight,
    const glm::mat4 &view,
    const glm::mat4 &projection);


bool writeViewportToPng(GLuint fbo, int width, int height);
std::string getSaveFilepath();


void setupBoxVAOVBO(GLuint &boxVBO, GLuint &boxVAO, std::vector<float> &boxVerts);
void setupAxisVAOVBO(GLuint &axisVBO, GLuint &axisVAO, std::vector<float> &axisVerts);

void resizeFBO(GLuint tex, int w, int h);

void addVertex(std::vector<float> &vertices, float x, float y, float z);
void addSide(std::vector<float> &vertices, glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);
std::vector<float> buildBox(float x0, float x1, float y0, float y1, float z0, float z1);
