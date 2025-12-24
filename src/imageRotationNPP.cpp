/* Copyright (c) 2019, NVIDIA CORPORATION. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *  * Neither the name of NVIDIA CORPORATION nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#if defined(WIN32) || defined(_WIN32) || defined(WIN64) || defined(_WIN64)
#define WINDOWS_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#pragma warning(disable : 4819)
#endif

#include <Exceptions.h>
#include <ImageIO.h>
#include <ImagesCPU.h>
#include <ImagesNPP.h>

#include <string.h>
#include <fstream>
#include <iostream>

#include <cuda_runtime.h>
#include <npp.h>

#include <helper_cuda.h>
#include <helper_string.h>
#include <nppi_geometry_transforms.h>
#include <nppi_data_exchange_and_initialization.h>
#include <cmath>
#include <tiff.h>
#include <tiffio.h>

bool printfNPPinfo(int argc, char *argv[])
{
    const NppLibraryVersion *libVer = nppGetLibVersion();

    printf("NPP Library Version %d.%d.%d\n", libVer->major, libVer->minor,
           libVer->build);

    int driverVersion, runtimeVersion;
    cudaDriverGetVersion(&driverVersion);
    cudaRuntimeGetVersion(&runtimeVersion);

    printf("  CUDA Driver  Version: %d.%d\n", driverVersion / 1000,
           (driverVersion % 100) / 10);
    printf("  CUDA Runtime Version: %d.%d\n", runtimeVersion / 1000,
           (runtimeVersion % 100) / 10);

    // Min spec is SM 1.0 devices
    bool bVal = checkCudaCapabilities(1, 0);
    return bVal;
}

int main(int argc, char *argv[])
{
    printf("%s Starting...\n\n", argv[0]);
 
    std::string sFilename;
    char *filePath;
    int deviceCount;
    double angle = 30.0; // Rotation angle in degrees

    // check for activated CUDA devices
    checkCudaErrors(cudaGetDeviceCount(&deviceCount));

    if (deviceCount == 0) {
        std::cerr << "No CUDA-capable devices found." << std::endl;
        return EXIT_FAILURE;
    }
    
    // parse input arguments
    if (printfNPPinfo(argc, argv) == false)
    {
        exit(EXIT_SUCCESS);
    }

    if (checkCmdLineFlag(argc, (const char **)argv, "input"))
    {
        getCmdLineArgumentString(argc, (const char **)argv, "input", &filePath);
    }
    else
    {
        filePath = sdkFindFilePath("../data/boat.512.tiff", argv[0]);
    }

    if (filePath)
    {
        sFilename = filePath;
    }
    else
    {
        sFilename = "../data/boat.512.tiff";
    }
    std::string sResultFilename = sFilename;

    std::string::size_type dot = sResultFilename.rfind('.');

    if (dot != std::string::npos)
    {
        sResultFilename = sResultFilename.substr(0, dot);
    }

    sResultFilename += "_rotate.pgm";

    if (checkCmdLineFlag(argc, (const char **)argv, "output"))
    {
        char *outputFilePath;
        getCmdLineArgumentString(argc, (const char **)argv, "output",
                                    &outputFilePath);
        sResultFilename = outputFilePath;
    }

    if (checkCmdLineFlag(argc, (const char **)argv, "angle"))
    {
        char *string_angle;
        getCmdLineArgumentString(argc, (const char **)argv, "angle",
                                    &string_angle);
        sscanf(string_angle,"%lf",&angle);
    }

    // check if input image exists and can be loaded into memory
    TIFF* tiff = TIFFOpen(sFilename.c_str(), "r");
    if (!tiff) {
        std::cerr << "Could not open TIFF image: " << sFilename << std::endl;
        return 1;
    }

    unsigned int width, height;
    TIFFGetField(tiff, TIFFTAG_IMAGEWIDTH, &width);
+   TIFFGetField(tiff, TIFFTAG_IMAGELENGTH, &height);
    unsigned short samplesPerPixel, bitsPerSample;
    TIFFGetField(tiff, TIFFTAG_SAMPLESPERPIXEL, &samplesPerPixel);
    TIFFGetField(tiff, TIFFTAG_BITSPERSAMPLE, &bitsPerSample);

    if (samplesPerPixel != 1 || bitsPerSample != 8) {
        std::cerr << "Only 8-bit, 1-channel images are supported by imageRotationNPP." 
          << std::endl;
        TIFFClose(tiff);
        return 1;
    }

    // Allocate host memory to hold the image data (RGBA format after ReadRGBAImage)
    // libtiff's TIFFReadRGBAImage converts to 32-bit RGBA data by default, even if source is RGB
    size_t numPixels = width * height;

    int device = 0;
    cudaGetDevice(&device);

    cudaDeviceProp prop{};
    cudaGetDeviceProperties(&prop, device);
    NppStreamContext nppStreamContext;
    nppStreamContext.nCudaDeviceId = device;
    nppStreamContext.hStream = 0;
    nppStreamContext.nMultiProcessorCount = prop.multiProcessorCount;
    nppStreamContext.nMaxThreadsPerMultiProcessor = prop.maxThreadsPerMultiProcessor;
    nppStreamContext.nMaxThreadsPerBlock = prop.maxThreadsPerBlock;
    nppStreamContext.nSharedMemPerBlock = prop.sharedMemPerBlock;
    nppStreamContext.nCudaDevAttrComputeCapabilityMajor = prop.major;
    nppStreamContext.nCudaDevAttrComputeCapabilityMinor = prop.minor;
    /*std::cout << " nppStreamContext.hStream = " << " " << nppStreamContext.hStream << std::endl;
    std::cout << " nppStreamContext.nCudaDeviceId = " << " " << nppStreamContext.nCudaDeviceId << std::endl;
    std::cout << " nppStreamContext.nMultiProcessorCount = " << " " << nppStreamContext.nMultiProcessorCount << std::endl;
    std::cout << " nppStreamContext.nMaxThreadsPerMultiProcessor = " << " " << nppStreamContext.nMaxThreadsPerMultiProcessor << std::endl;
    std::cout << " nppStreamContext.nMaxThreadsPerBlock = " << " " << nppStreamContext.nMaxThreadsPerBlock << std::endl;
    std::cout << " nppStreamContext.nSharedMemPerBlock = " << " " << nppStreamContext.nSharedMemPerBlock << std::endl;
    std::cout << " nppStreamContext.nCudaDevAttrComputeCapabilityMajor = " << " " << nppStreamContext.nCudaDevAttrComputeCapabilityMajor << std::endl;
    std::cout << " nppStreamContext.nCudaDevAttrComputeCapabilityMinor = " << " " << nppStreamContext.nCudaDevAttrComputeCapabilityMinor << std::endl;*/


    try
    {  
        npp::ImageCPU_8u_C1 oHostSrc((int)width, (int)height);

        uint32_t * raster = (uint32_t *) malloc(numPixels*sizeof(uint32_t));
        if( raster != NULL ) {
            int err =
              TIFFReadRGBAImageOriented(tiff, width, height, raster, ORIENTATION_TOPLEFT, 0);
            if( err != 1) {
                printf("TIFFReadRGBAImageOriented error\n\n");
                TIFFClose(tiff);
                exit(EXIT_FAILURE);
            }
            unsigned char * d_ptr = oHostSrc.data();
            for (size_t i = 0; i < numPixels; ++i) {
                d_ptr[i] = (int) TIFFGetR(raster[i]);
            }
        }
        free(raster);
        TIFFClose(tiff);

        // declare a device image and copy construct from the host image,
        // i.e. upload host to device
        npp::ImageNPP_8u_C1 oDeviceSrc(oHostSrc);
        std::cout << "Copied image from host to device " << std::endl;
        // create struct with the ROI size
        NppiSize oSrcSize = {(int)oDeviceSrc.width(), (int)oDeviceSrc.height()};

        // Calculate the bounding box of the rotated image
        NppiRect iNPPiRect, oNPPiRect;
        iNPPiRect.x = 0;
        iNPPiRect.y = 0;
        iNPPiRect.width = (int) oDeviceSrc.width();
        iNPPiRect.height = (int) oDeviceSrc.height();
        double aBoundingBox[2][2];
        double nShiftX = 0;
        double nShiftY = 0;
        NPP_CHECK_NPP(nppiGetRotateBound(iNPPiRect, aBoundingBox, angle, nShiftX, nShiftY));
        //std::cout << " aBoundingBox = " << aBoundingBox[0][0] << " " << aBoundingBox[0][1] << " " <<
        //aBoundingBox[1][0] << " " << aBoundingBox[1][1] << std::endl;

        // allocate device image for the rotated image
        npp::ImageNPP_8u_C1 oDeviceDst((int) ceil(std::max(aBoundingBox[0][0],aBoundingBox[1][0]) - 
            std::min(aBoundingBox[0][0],aBoundingBox[1][0])),
            (int) ceil(std::max(aBoundingBox[0][1],aBoundingBox[1][1]) - 
            std::min(aBoundingBox[0][1],aBoundingBox[1][1])));

        oNPPiRect.x = 0;
        oNPPiRect.y = 0;
        oNPPiRect.width = (int) ceil(std::max(aBoundingBox[0][0],aBoundingBox[1][0]) - 
            std::min(aBoundingBox[0][0],aBoundingBox[1][0]));
        oNPPiRect.height = (int) ceil(std::max(aBoundingBox[0][1],aBoundingBox[1][1]) - 
            std::min(aBoundingBox[0][1],aBoundingBox[1][1]));
        //std::cout << " oNPPiRect = " << oNPPiRect.x << " " << oNPPiRect.y << " " << oNPPiRect.width << " " << oNPPiRect.height << std::endl;
        //std::cout << " oDeviceDst = " << oDeviceDst.width() << " " << oDeviceDst.height() << " " << oDeviceDst.pitch() << " " << std::endl;

        // calculate translations required to place rotated image entirely in output ROI
        if( std::min(aBoundingBox[0][0],aBoundingBox[1][0]) < 0 ) {
            nShiftX = abs(std::min(aBoundingBox[0][0],aBoundingBox[1][0]));
        }
        if( std::min(aBoundingBox[0][1],aBoundingBox[1][1]) < 0 ) {
            nShiftY = abs(std::min(aBoundingBox[0][1],aBoundingBox[1][1]));
        }
        //std::cout << " nShiftX = " << nShiftX << " nShiftY = " << nShiftY << std::endl;
        // run the rotation
        NPP_CHECK_NPP(nppiRotate_8u_C1R_Ctx(
            oDeviceSrc.data(), oSrcSize, oDeviceSrc.pitch(), iNPPiRect,
            oDeviceDst.data(), oDeviceDst.pitch(), oNPPiRect, angle, nShiftX, nShiftY,
            NPPI_INTER_NN, nppStreamContext));

        // declare a host image for the result
        npp::ImageCPU_8u_C1 oHostDst(oDeviceDst.size());
        
        // and copy the device result data into it
        oDeviceDst.copyTo(oHostDst.data(), oHostDst.pitch());

        saveImage(sResultFilename, oHostDst);
        std::cout << "Saved image: " << sResultFilename << std::endl;

        nppiFree(oDeviceSrc.data());
        nppiFree(oDeviceDst.data());

    }
    catch (npp::Exception &rException)
    {
        std::cerr << "Program error! The following exception occurred: \n";
        std::cerr << rException << std::endl;
        std::cerr << "Aborting." << std::endl;

        exit(EXIT_FAILURE);
    }
    catch (...)
    {
        std::cerr << "Program error! An unknown type of exception occurred. \n";
        std::cerr << "Aborting." << std::endl;

        exit(EXIT_FAILURE);
        return -1;
    }
    cudaError_t err = cudaDeviceReset();

    if (err != cudaSuccess)
    {
        fprintf(stderr, "Failed to deinitialize the device! error=%s\n", cudaGetErrorString(err));
        exit(EXIT_FAILURE);
    }
    return 0;
}
