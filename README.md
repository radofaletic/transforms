# README #

version 0.7

This program produces a sinogram from any input image.

### What does this program do? ###

Very simply, this program produces a sinogram of any input image.

However, there are several enhancements and caveats to be aware of:

1. This program is capable of using (and producing) multi-colour images (greyscale, RGB and CMYK). Each colour channel is treated separately, and then recombined at the end.
2. However, note that in order to achieve acceptable results, any transparency is flattened prior to running the code, using alpha blending.
3. Each projection angle is achieved by rotating the original image. This, necessarily, introduces some interpolation artifacts. Sorry, no way around this without reverting to more complex (and expensive) algorithms — this one is already O(N³). We use the OpenCV algorithms which have proved far superior to GraphicsMagick in this regard (faster, and better quality). We also make available a `--highquality` run-time option, that doubles the resolution of the image prior to calculations, in an attempt to limit the production of artifacts, but at a significant computation cost, O(8×N³). Though in many cases the results of these higher resolution projections are not noteably different, and hence may be a waste of computation time (depending on the histogram of the original image).
4. Whilst the code does its best to utilise threading, it may still perform rather slow (especially for images in the megapixel range), especially on older computer with limited compute cores.

### Run-time options ###
    --input=<inputfile>
    --output=<outputfile>
    --normalise=<on|off>
    --harmonisedScaling=<on|off>
    --sinogram (turns off “normalise”)
    --highquality
    --thumbnail
    --gpu=<cuda|opencl|off>

### How to build the program ###

There’s a Makefile in the directory. Simply comment/uncomment the relevant `CXXFLAGS`, `CPPFLAGS` and `LDLIBS` definitions, and run “`make`”.

### Requirements ###

The GraphicsMagick (http://www.graphicsmagick.org/) library is required (for the Magick++ development tools), which itself depends on many other libraries (libpng, libjpeg, libtiff, giflib, libxml, etc.). Note that many pre-compiled versions of GraphicsMagick will be sub-optimal or unsuitable. You will most likely need to build a custom version of the library, in particular the library build should be configured with the `--with-quantum-depth=16 --enable-shared --enabled-static --with-x=no` options.

The OpenCV (http://www.opencv.org/) computer vision library is required, which itself may depend on numerous other libraries (libpng, libjpeg, libtiff, etc.) depending on the build platform.
To build on macOS, follow the same instructions as for iOS (https://docs.opencv.org/3.3.1/d5/da3/tutorial_ios_install.html) but with the last line replaced by “`python opencv/platforms/osx/build_framework.py macos`”.

The file `aws-ec2.sh` has a full shell script to prepare and build all relevant libraries on AWS Linux. A special version, `aws-lambda.sh`, is available for building as a AWS Lambda function. There is also a `macos.sh` script to assist with relevant libraries for macOS.

### Further information ###

Contact the author, Rado Faletič <radofaletic@gmail.com>
