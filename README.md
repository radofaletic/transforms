# README #

version 0.3

This program (code-named ‘TransForm’) produces a sinogram from any input image.

### What does this program do? ###

Very simply, this program produces a sinogram of any input image.

However, there are several enhancements and caveats to be aware of

1. This program is capable of using (and producing) multi-colour images. Each colour channel is treated separately, and then recombined at the end.
2. However, not that in order to achieve acceptable results, any transparency is flattened prior to running the code.
3. Each projection angle is achieved by rotating the original image. This, necessarily, introduces artifacts. Sorry, no way around this without reverting to more complex (and expensive) algorithms.
4. Whilst the code does its best to utilise threading, it can still be rather slow (especially for images in the megapixel range).

### How to build the program ###

There’s a Makefile in the directory. Simply comment/uncomment the relevant CXXFLAGS and LDLIBS definitions, and run ‘make’.

### Requirements ###

The GraphicsMagick (http://www.graphicsmagick.org/) library is required (for the Magick++ development tools), which itself depends on many other libraries.

### Further information ###

Contact the author, Rado Faletič <radofaletic@gmail.com>
