#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <cstring>
#include <filesystem>

#include <glad/glad.h>
#include <glfw3.h>
#include <glfw3native.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "sys/stat.h"

struct CTRetVal
{
    bool readSucess;
    GLuint texture;
    glm::vec3 physXYZ;
    glm::ivec3 dims;
};

class Dicom
{

public:
    Dicom(void);

    CTRetVal read_CT_DICOM(std::string foldername);

private:
};