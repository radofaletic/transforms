# README #

version 0.6

This program produces a sinogram from any input image.

### What does this program do? ###

Very simply, this program produces a sinogram of any input image.

However, there are several enhancements and caveats to be aware of

1. This program is capable of using (and producing) multi-colour images. Each colour channel is treated separately, and then recombined at the end.
2. However, note that in order to achieve acceptable results, any transparency is flattened prior to running the code.
3. Each projection angle is achieved by rotating the original image. This, necessarily, introduces some interpolation artifacts. Sorry, no way around this without reverting to more complex (and expensive) algorithms — this one is already O(N³). The `--highquality` run-time option attempts to limit the production of artifacts, but at a significant computation cost, O(8×N³), and the results are not noteably better.
4. Whilst the code does its best to utilise threading, it can still be rather slow (especially for images in the megapixel range).

### Run-time options ###
    --input=<inputfile>
    --output=<outputfile>
    --normalise=<on|off>
    --harmonisedScaling=<on|off>
    --fullwidth (turns off “normalise”)
    --highquality
    --thumbnail (turns off “highquality”)

### How to build the program ###

There’s a Makefile in the directory. Simply comment/uncomment the relevant `CXXFLAGS` and `LDLIBS` definitions, and run “`make`”.

### Requirements ###

The GraphicsMagick (http://www.graphicsmagick.org/) library is required (for the Magick++ development tools), which itself depends on many other libraries (libpng, libjpeg, libtiff, libxml, etc.). Note that many pre-compiled versions of GraphicsMagick will be sub-optimal or unsuitable. You will most likely need to build a custom version of the library, in particular the library build should be configured with the `--with-quantum-depth=16` and `--with-x=no` options.

The OpenCV (http://www.opencv.org/) computer vision library is required, which itself depends on numerous other libraries (libpng, libjpeg, libtiff, etc.).
To build on macOS, follow the same instructions as for iOS but with the last line replaced by “`python opencv/platforms/osx/build_framework.py macos`”.

### Further information ###

Contact the author, Rado Faletič <radofaletic@gmail.com>
