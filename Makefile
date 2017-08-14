
# Makefiles for Rado Faletic’s sinogram routines
# February 2017
#
# Rado Faletič (rado.faletic@me.com), 14th August 2017
#

.SUFFIXES: .cpp .o .hpp

# additional available CXXFLAGS include
#  -DUSE_OPENCL in order to enable the OpenCL features of OpenCV, though tests show this is slower on a desktop Mac plus there seems to be a memory leak somewhere in the threading
#  -DUSE_CUDA in order to enable the CUDA GPU features of OpenCV (untested)

CXXFLAGS := -O3 -DDEBUG `./libraries/bin/GraphicsMagick++-config --cxxflags`
CXXFLAGS := -std=c++14 $(CXXFLAGS) # macOS
#CXXFLAGS := -std=c++11 -static $(CXXFLAGS) # Linux
#CXXFLAGS := -g -O0 $(CXXFLAGS) # debugging

CPPFLAGS := -I./libraries/include `./libraries/bin/GraphicsMagick++-config --cppflags`
CPPFLAGS := -F ./libraries/opencv-3.3.0/macos $(CPPFLAGS) # macOS

LDFLAGS := -L./libraries/lib `./libraries/bin/GraphicsMagick++-config --ldflags`
#LDFLAGS := -L./libraries/lib64 $(LDFLAGS) `pkg-config --static --libs-only-L ./libraries/lib/pkgconfig/opencv.pc` # Linux

LDLIBS := `./libraries/bin/GraphicsMagick++-config --libs`
LDLIBS := -framework opencv2 -framework OpenCL -framework Accelerate $(LDLIBS) # macOS
#LDLIBS := $(LDLIBS) `pkg-config --static --libs-only-l ./libraries/lib/pkgconfig/opencv.pc` # Linux

OBJS = imageHelpers.o radonTransform.o

default: radon

radon: $(OBJS)

imageHelpers.o: imageHelpers.hpp imageHelpers.cpp

radonTransform.o: imageHelpers.hpp radonTransform.hpp radonTransform.cpp

clean:
	/bin/rm -f *.o radon aws-lambda/radon
