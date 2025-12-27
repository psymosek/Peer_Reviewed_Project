# imageRotationNPP - Image Rotation with NPP

## Description

A NPP CUDA Sample that demonstrates how to use the NPP nppiRotate_8u_C1R_Ctx function to perform an image rotation for the images from the Miscellaneous Database from the USC Viberti Signal and Image Processing Institute image database (https://sipi.usc.edu/database/), for black and white TIFF images.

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
The Linux imageRotationNPP application is built using makefiles. To use the makefiles, change the current directory to the distribution directory you wish to build, and run make:
```
$ cd <distribution_directory>
$ make
```

## Command Line Arguments
imageRotationNPP input==<inputfilename> output=<outputfilename> angle=<angleindegrees>

The units of the angle argument is degrees.

If the inputfilename argument is not supplied, the default is data/boat.512.tiff
If the outputfilename argument is not supplied, the default is <inputfilename>_rotate.pgm
If the angle argument is not suppliek, the default is 30 degreees.

## References 
https://docs.nvidia.com/cuda/npp/index.html

