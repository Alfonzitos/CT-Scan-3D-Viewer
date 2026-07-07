#include <glad/glad.h>
#include <glfw3.h>
#include <glfw3native.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

struct modelState
{
    glm::mat4 modelRotation;
    float x_cut_neg;
    float x_cut_pos;
    float y_cut_neg;
    float y_cut_pos;
    float z_cut_neg;
    float z_cut_pos;
    float opacity;
    float threshold;
    bool showBone;
};

class Input
{
public:
    Input(GLFWwindow *window);
    void handleMouse(float deltaX, float deltaY);
    modelState state{glm::mat4(1.0f),
                     0.0f,
                     1.0f,
                     0.0f,
                     1.0f,
                     0.0f,
                     1.0f,
                     0.08f,
                     0.1f,
                     0.0f};

private:
    GLFWwindow *window;
    glm::quat orientation = glm::quat(1, 0, 0, 0);
    float sensitivity = 0.005f;
};