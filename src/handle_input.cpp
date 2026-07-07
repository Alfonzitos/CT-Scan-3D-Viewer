#include "handle_input.h"

Input::Input(GLFWwindow *window)
{
    Input::window = window;
}

void Input::handleMouse(float deltaX, float deltaY)
{

    if (!(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS))
    {
        return;
    }

    float yawAngle = deltaX * sensitivity;
    float pitchAngle = deltaY * sensitivity;

    // world up remains constant
    const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

    // Takes a local right vector(1,0,0) and moves it into world space by multiplying with orientation(complete camera info)
    // pitching about(the cameras current right vector in world space) gives side to side moving 
    glm::vec3 localRight = orientation * glm::vec3(1.0f, 0.0f, 0.0f);

    glm::quat qYaw = glm::angleAxis(yawAngle, worldUp);
    glm::quat qPitch = glm::angleAxis(pitchAngle, localRight);

    orientation = glm::normalize(qPitch * qYaw * orientation);

    state.modelRotation = glm::toMat4(orientation);
}
