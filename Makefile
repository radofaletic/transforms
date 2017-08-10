
# Makefiles for Rado Faletic’s sinogram routines
# February 2017
#
# Rado Faletič (rado.faletic@me.com), 9th August 2017
#

.SUFFIXES: .cpp .o .hpp

# additional available CXXFLAGS include
#  -DUSE_OPENCL in order to enable the OpenCL features of OpenCV, though tests show this is slower on a desktop Mac plus there seems to be a memory leak somewhere in the threading
#  -DUSE_CUDA in order to enable the CUDA GPU features of OpenCV (untested)

#CXXFLAGS = -std=c++11 -g -O0 -DDEBUG `./libraries/bin/GraphicsMagick++-config --cxxflags` # debugging
CXXFLAGS = -std=c++14 -O3 -DDEBUG `./libraries/bin/GraphicsMagick++-config --cxxflags` # macOS
#CXXFLAGS = -std=c++11 -O3 -DDEBUG -static `./libraries/bin/GraphicsMagick++-config --cxxflags` # Linux

CPPFLAGS = -I. -F ./libraries/opencv-3.2.0/macos `./libraries/bin/GraphicsMagick++-config --cppflags` # macOS
#CPPFLAGS = -I. `./libraries/bin/GraphicsMagick++-config --cppflags` # Linux

LDFLAGS = -L. `./libraries/bin/GraphicsMagick++-config --ldflags`

LDLIBS = -framework opencv2 -framework OpenCL -framework Accelerate `./libraries/bin/GraphicsMagick++-config --libs` # macOS
#LDLIBS = `./libraries/bin/GraphicsMagick++-config --libs` `./libraries/bin/xml2-config --libs` -lpthread # Linux

OBJS = imageHelpers.o radonTransform.o

default: radon

radon: $(OBJS)

imageHelpers.o: imageHelpers.hpp imageHelpers.cpp

radonTransform.o: imageHelpers.hpp radonTransform.hpp radonTransform.cpp

clean:
	/bin/rm -f *.o radon aws-lambda/radon
