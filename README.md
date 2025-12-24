# imageRotationNPP - Image Rotation with NPP

## Description

A NPP CUDA Sample that demonstrates how to use NPP nppiRotate_8u_C1R_Ctx function to perform an image rotation for the images from the miscellaneous Database images, after they are mapped to black and white TIFF images, from the USC Viberti Signal and Image Processing Institute image database (https://sipi.usc.edu/database/)

## Key Concepts

Performance Strategies, Image Processing, NPP Library

## Supported SM Architectures

[SM 3.5 ](https://developer.nvidia.com/cuda-gpus)  [SM 3.7 ](https://developer.nvidia.com/cuda-gpus)  [SM 5.0 ](https://developer.nvidia.com/cuda-gpus)  [SM 5.2 ](https://developer.nvidia.com/cuda-gpus)  [SM 6.0 ](https://developer.nvidia.com/cuda-gpus)  [SM 6.1 ](https://developer.nvidia.com/cuda-gpus)  [SM 7.0 ](https://developer.nvidia.com/cuda-gpus)  [SM 7.2 ](https://developer.nvidia.com/cuda-gpus)  [SM 7.5 ](https://developer.nvidia.com/cuda-gpus)  [SM 8.0 ](https://developer.nvidia.com/cuda-gpus)  [SM 8.6 ](https://developer.nvidia.com/cuda-gpus)

## Supported OSes

Linux
[CUDA Toolkit 13.1]
## Supported CPU Architecture

x86_64

## CUDA APIs involved

## Dependencies needed to build/run
[FreeImage](https://freeimage.sourceforge.io), [tiff-4.7.1](https://download.osgeo.org/libtiff), [NPP](https://developer.nvidia.com/cuda-downloads)

## Prerequisites

Download and install the [CUDA Toolkit 13.1](https://developer.nvidia.com/cuda-downloads) for your corresponding platform.
Make sure the dependencies mentioned in [Dependencies]() section above are installed.

## Build and Run

### Linux
The Linux samples are built using makefiles. To use the makefiles, change the current directory to the sample directory you wish to build, and run make:
```
$ cd <sample_dir>
$ make
```

## References (for more details)

