
# Makefiles for Rado Faletic’s sinogram routines
# February 2017
#
# Rado Faletič (rado.faletic@me.com), 5th December 2017
#

.SUFFIXES: .cpp .o .hpp

# additional available CXXFLAGS include
#  -DUSE_OPENCL in order to enable the OpenCL features of OpenCV, though tests show this is much slower on a 2010 iMac
#  -DUSE_CUDA in order to enable the CUDA GPU features of OpenCV (untested)

UNAME := $(shell uname)

ifeq ($(UNAME), Linux) # Linux

RELATIVE_PREFIX := /usr/local
#RELATIVE_PREFIX := ./libraries
CXXFLAGS := -std=c++11 -fopenmp -D_GLIBCXX_PARALLEL -O3 -DDEBUG `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --cxxflags` -Wl,-rpath,'$(RELATIVE_PREFIX)/lib'
CPPFLAGS := -I$(RELATIVE_PREFIX)/include `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --cppflags` `pkg-config --cflags-only-I $(RELATIVE_PREFIX)/lib/pkgconfig/opencv.pc`
LDFLAGS := -L$(RELATIVE_PREFIX)/lib `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --ldflags` `pkg-config --libs-only-L $(RELATIVE_PREFIX)/lib/pkgconfig/opencv.pc`
LDLIBS := `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --libs` `pkg-config --libs-only-l $(RELATIVE_PREFIX)/lib/pkgconfig/opencv.pc`


else
ifeq ($(UNAME), Darwin) # macOS

CXX := clang++
CXXFLAGS := -std=c++14 -O3 -DDEBUG `GraphicsMagick++-config --cxxflags`
CPPFLAGS := -F /usr/local/Frameworks `GraphicsMagick++-config --cppflags`
LDFLAGS := `GraphicsMagick++-config --ldflags`
LDLIBS := -framework opencv2 -framework OpenCL -framework Accelerate `GraphicsMagick++-config --libs`

endif

endif

OBJS = imageHelpers.o radonTransform.o

default: radon

radon: $(OBJS)

imageHelpers.o: opencv.hpp imageHelpers.hpp imageHelpers.cpp

radonTransform.o: opencv.hpp imageHelpers.hpp radonTransform.hpp radonTransform.cpp

clean:
	/bin/rm -f *.o radon
