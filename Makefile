
# Makefiles for Rado Faletic’s sinogram routines
# February 2017
#
# Rado Faletič (rado.faletic@me.com), 28th November 2017
#

.SUFFIXES: .cpp .o .hpp

# additional available CXXFLAGS include
#  -DUSE_OPENCL in order to enable the OpenCL features of OpenCV, though tests show this is much slower on a desktop Mac
#  -DUSE_CUDA in order to enable the CUDA GPU features of OpenCV (untested)

CXXFLAGS := -O3 -DDEBUG `./libraries/bin/GraphicsMagick++-config --cxxflags`
CPPFLAGS := -I./libraries/include `./libraries/bin/GraphicsMagick++-config --cppflags`
LDFLAGS := -L./libraries/lib `./libraries/bin/GraphicsMagick++-config --ldflags`
LDLIBS := `./libraries/bin/GraphicsMagick++-config --libs`

UNAME := $(shell uname)

ifeq ($(UNAME), Linux) # Linux
CXXFLAGS := -std=c++11 -fopenmp -D_GLIBCXX_PARALLEL $(CXXFLAGS) -Wl,-rpath,'./libraries/lib'
LDFLAGS := $(LDFLAGS) `pkg-config --libs-only-L ./libraries/lib/pkgconfig/opencv.pc`
LDLIBS := $(LDLIBS) `pkg-config --libs-only-l ./libraries/lib/pkgconfig/opencv.pc`
else
ifeq ($(UNAME), Darwin) # macOS
CXXFLAGS := -std=c++14 $(CXXFLAGS)
CPPFLAGS := -F ./libraries/lib $(CPPFLAGS)
LDLIBS := -framework opencv2 -framework OpenCL -framework Accelerate -rpath './libraries/lib' $(LDLIBS)
endif
endif

OBJS = imageHelpers.o radonTransform.o

default: radon

radon: $(OBJS)

imageHelpers.o: opencv.hpp imageHelpers.hpp imageHelpers.cpp

radonTransform.o: opencv.hpp imageHelpers.hpp radonTransform.hpp radonTransform.cpp

clean:
	/bin/rm -f *.o radon
