#include "handle_dicom.h"
#include "itkImage.h"
#include "itkImageSeriesReader.h"
#include "itkGDCMImageIO.h"
#include "itkGDCMSeriesFileNames.h"

#define PIXELTYPE signed short

Dicom::Dicom(void)
{
}

CTRetVal Dicom::read_CT_DICOM(std::string foldername)
{
    CTRetVal retval;

    if (foldername == "")
    {
        retval.readSucess = false;
        return retval;
    }

    std::vector<int> data;
    // Check file exists
    struct stat buf;
    bool folder_exists = !stat(foldername.c_str(), &buf); // returns 0 on success
    if (!folder_exists)
    {
        std::cout << "FOLDER DOES NOT EXIST" << std::endl;
        retval.readSucess = false;
        return retval;
    }

    auto namesGenerator = itk::GDCMSeriesFileNames::New();
    namesGenerator->SetDirectory(foldername);
    auto fileUIDs = namesGenerator->GetSeriesUIDs();

    if (fileUIDs.size() > 1)
    {
        std::cout << "Several series in folder, ambiguous parameters" << std::endl;
        retval.readSucess = false;
        return retval;
    }

    if (fileUIDs.empty())
    {
        std::cout << "No DICOM series found in folder" << std::endl;
        retval.readSucess = false;
        return retval;
    }
    auto fileNames = namesGenerator->GetFileNames(fileUIDs.front());

    typedef itk::Image<PIXELTYPE, 3> imageType;
    auto gdcmIO /*dicom understanding obj*/ = itk::GDCMImageIO::New();

    typedef itk::ImageSeriesReader<imageType> readerType;
    auto reader = readerType::New();

    reader->SetImageIO(gdcmIO);

    reader->SetFileNames(fileNames);
    reader->ForceOrthogonalDirectionOff(); // to make sure we force angle to be perpendicular if CT-scan was made at an angle

    try
    {
        reader->Update(); // reads in data
    }
    catch (itk::ExceptionObject &err)
    {
        std::cout << "Failed to read DICOM series: " << err << std::endl;
        retval.readSucess = false;
        return retval;
    }

    auto volumeRead = reader->GetOutput();
    if (!volumeRead)
    {
        std::cout << "Reader returned null image output" << std::endl;
        retval.readSucess = false;
        return retval;
    }

    auto entireRegion = volumeRead->GetLargestPossibleRegion(); // entire image/3d volume

    auto index = entireRegion.GetIndex();
    auto size = entireRegion.GetSize();

    auto spacing = volumeRead->GetSpacing();

    PIXELTYPE *src = volumeRead->GetBufferPointer();

    auto totalVoxelCount = size[0] * size[1] * size[2];
    std::vector<float> volumeData(totalVoxelCount);

    std::vector<float> temp;
    temp.reserve(totalVoxelCount);
    for (size_t i = 0; i < totalVoxelCount; i++)
    {
        temp.push_back(static_cast<float>(src[i]));
        volumeData[i] = static_cast<float>(src[i]);
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_3D, texture);

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, size[0], size[1], size[2], 0, GL_RED, GL_FLOAT, volumeData.data());

    glBindTexture(GL_TEXTURE_3D, 0);

    float physX = size[0] * spacing[0];
    float physY = size[1] * spacing[1];
    float physZ = size[2] * spacing[2];

    retval.texture = texture;

    // real world physical size per voxel in the different axises
    retval.physXYZ = glm::vec3(physX, physY, physZ);

    // number of voxels per axis
    retval.dims = glm::ivec3(size[0], size[1], size[2]);
    retval.readSucess = true;

    return retval;
}
