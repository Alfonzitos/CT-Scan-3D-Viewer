#include "mainHelpers.h"
#define MAX_FILEPATH 300

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

bool writeViewportToPng(GLuint fbo, int width, int height)
{

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    std::string targetFilepath = getSaveFilepath();
    if (targetFilepath.empty())
    {
        return false;
    }

    std::vector<unsigned char> pixels(width * height * 3); // times three for all three color channels
    glPixelStorei(GL_PACK_ALIGNMENT, 1);                   // no padding between rows
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::vector<unsigned char> flipped(width * height * 3);

    for (int y = 0; y < height; y++)
    {
        memcpy(
            &flipped[y * width * 3],
            &pixels[(height - 1 - y) * width * 3],
            width * 3);
    }

    return static_cast<bool>(stbi_write_png(
                                 targetFilepath.c_str(),
                                 width,
                                 height,
                                 3,
                                 flipped.data(),
                                 width * 3) != 0);
}

std::string getSaveFilepath()
{

    char tempResult[MAX_FILEPATH] = {0};

    OPENFILENAME ofn;
    LPOPENFILENAME loFN = &ofn;
    memset(loFN, 0, sizeof(OPENFILENAME));

    loFN->lStructSize = sizeof(OPENFILENAME);
    loFN->lpstrFile = tempResult;
    loFN->nMaxFile = MAX_FILEPATH;

    loFN->lpstrDefExt = "png";
    loFN->Flags = OFN_PATHMUSTEXIST;

    bool tempbool = GetSaveFileNameA(loFN);
    if (tempbool)
        return std::string(tempResult);
    else
    {
        return std::string("");
    }
}

std::string selectFolder()
{
    // https://learn.microsoft.com/en-us/windows/win32/shell/common-file-dialog
    std::string result;

    HRESULT hRes = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    IFileOpenDialog *dialog = nullptr;
    hRes = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&dialog));

    if (FAILED(hRes))
    {
        return "";
    }

    dialog->SetOptions(FOS_PICKFOLDERS | FOS_PATHMUSTEXIST | FOS_FORCEFILESYSTEM);

    hRes = dialog->Show(0);
    if (FAILED(hRes))
    {
        return "";
    }

    IShellItem *item = nullptr;
    hRes = dialog->GetResult(&item);

    PWSTR path = nullptr;
    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
    {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> myconv;
        result = myconv.to_bytes(path);
        CoTaskMemFree(path);
    }

    item->Release();
    dialog->Release();
    if (SUCCEEDED(hRes))
        CoUninitialize();
    std::cout << result << std::endl;
    return result;
}

glm::vec3 screenToWorldRay(
    float mouseX, float mouseY,
    float viewportXpos, float viewportYpos,
    float viewportWidth, float viewportHeight,
    const glm::mat4 &view,
    const glm::mat4 &projection)
{

    float xFromLeft = mouseX - viewportXpos; // pixeldiff from left
    float yFromTop = mouseY - viewportYpos;  // pixeldiff from top

    // translating to between 0 and 1
    float x01 = xFromLeft / viewportWidth;
    float y01 = yFromTop / viewportHeight;

    // mapping [0,1] to NDC[-1,1]
    float xNDC = (2 * x01) - 1;
    float yNDC = 1 - (2 * y01); // y-axis flipped,
                                // 0 is top in glfw but bottom in openGL

    // vector between camera and near plane of frustum
    glm::vec4 rayClip(xNDC, yNDC, -1.0f, 1.0f); // -1.0f is near plane in viewing frustum, 4th arg (1.0f) makes it a homogenous coordinate??

    // undoes projection space to view space
    glm::vec4 rayEye = glm::inverse(projection) * rayClip;

    // rayEye.x and y is now view space coordinates
    rayEye = glm::vec4(rayEye.x, rayEye.y, -1.0f, 0.0f);

    // unnormalize world space
    rayEye = glm::inverse(view) * rayEye;

    glm::vec3 rayWorld = glm::normalize(rayEye);
    return rayWorld;
}

void setupBoxVAOVBO(GLuint &boxVBO, GLuint &boxVAO, std::vector<float> &boxVerts)
{
    // VBO
    glGenBuffers(1, &boxVBO);
    glBindBuffer(GL_ARRAY_BUFFER, boxVBO);
    glBufferData(GL_ARRAY_BUFFER, boxVerts.size() * sizeof(float), boxVerts.data(), GL_STATIC_DRAW);

    // VAO
    glGenVertexArrays(1, &boxVAO);
    glBindVertexArray(boxVAO);

    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // texcoord (uvw)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

void setupAxisVAOVBO(GLuint &axisVBO, GLuint &axisVAO, std::vector<float> &axisVerts)
{
    // VBO
    glGenBuffers(1, &axisVBO);
    glBindBuffer(GL_ARRAY_BUFFER, axisVBO);
    glBufferData(GL_ARRAY_BUFFER, axisVerts.size() * sizeof(float), axisVerts.data(), GL_STATIC_DRAW);

    // VAO
    glGenVertexArrays(1, &axisVAO);
    glBindVertexArray(axisVAO);

    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

void addVertex(std::vector<float> &vertices, float x, float y, float z)
{
    vertices.push_back(x);
    vertices.push_back(y);
    vertices.push_back(z);

    // again for color coords
    vertices.push_back(x);
    vertices.push_back(y);
    vertices.push_back(z);
}

void addSide(std::vector<float> &vertices, glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3)
{
    // tri 1
    addVertex(vertices, p0.x, p0.y, p0.z);
    addVertex(vertices, p1.x, p1.y, p1.z);
    addVertex(vertices, p2.x, p2.y, p2.z);

    // tri 2
    addVertex(vertices, p2.x, p2.y, p2.z);
    addVertex(vertices, p3.x, p3.y, p3.z);
    addVertex(vertices, p0.x, p0.y, p0.z);
}

std::vector<float> buildBox(float x0, float x1, float y0, float y1, float z0, float z1)
{
    // takes axises start and end points
    // build vertice array with texture coordinates, assuming tex coords = real coords
    std::vector<float> vertices;
    vertices.reserve(36 * 6);

    addSide(vertices,
            {x0, y0, z0},
            {x0, y1, z0},
            {x0, y1, z1},
            {x0, y0, z1});

    addSide(vertices,
            {x1, y0, z0},
            {x1, y0, z1},
            {x1, y1, z1},
            {x1, y1, z0});

    addSide(vertices,
            {x0, y0, z0},
            {x0, y0, z1},
            {x1, y0, z1},
            {x1, y0, z0});

    addSide(vertices,
            {x0, y1, z0},
            {x1, y1, z0},
            {x1, y1, z1},
            {x0, y1, z1});

    addSide(vertices,
            {x0, y0, z0},
            {x1, y0, z0},
            {x1, y1, z0},
            {x0, y1, z0});

    addSide(vertices,
            {x0, y0, z1},
            {x0, y1, z1},
            {x1, y1, z1},
            {x1, y0, z1});

    return vertices;
}

void resizeFBO(GLuint tex, int w, int h)
{
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}