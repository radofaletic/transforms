
# Makefiles for Rado Faletič’s image transform routines
#
# Rado Faletič (rado.faletic@me.com), 21st November 2018
#

.SUFFIXES: .cpp .o .hpp

# additional available CXXFLAGS include
#  -DHAVE_CUDA in order to enable the CUDA GPU features of OpenCV, only to be used where CUDA is installed and relevant GPUs are available

UNAME := $(shell uname)

ifeq ($(UNAME), Linux) # Linux

RELATIVE_PREFIX := /usr/local
#RELATIVE_PREFIX := ./libraries
CXXFLAGS := -std=c++11 -fopenmp -D_GLIBCXX_PARALLEL -O3 -DDEBUG `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --cxxflags` -Wl,-rpath,'$(RELATIVE_PREFIX)/lib'
CPPFLAGS := -I$(RELATIVE_PREFIX)/include `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --cppflags` `pkg-config --cflags-only-I $(RELATIVE_PREFIX)/lib64/pkgconfig/opencv4.pc`
LDFLAGS := -L$(RELATIVE_PREFIX)/lib64 -L$(RELATIVE_PREFIX)/lib `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --ldflags` `pkg-config --libs-only-L $(RELATIVE_PREFIX)/lib64/pkgconfig/opencv4.pc`
LDLIBS := `$(RELATIVE_PREFIX)/bin/GraphicsMagick++-config --libs` `pkg-config --libs-only-l $(RELATIVE_PREFIX)/lib64/pkgconfig/opencv4.pc`


else
ifeq ($(UNAME), Darwin) # macOS

CXX := clang++
CXXFLAGS := -std=c++17 -O3 -DDEBUG `GraphicsMagick++-config --cxxflags`
CPPFLAGS := `GraphicsMagick++-config --cppflags` `pkg-config --cflags-only-I opencv4`
LDFLAGS := `GraphicsMagick++-config --ldflags` `pkg-config --libs-only-L opencv4`
LDLIBS := -framework OpenCL -framework Accelerate `GraphicsMagick++-config --libs` `pkg-config --libs-only-l opencv4`
# CPPFLAGS := -F /usr/local/Frameworks `GraphicsMagick++-config --cppflags`
# LDFLAGS := `GraphicsMagick++-config --ldflags`
# LDLIBS := -framework OpenCL -framework Accelerate -framework opencv2 `GraphicsMagick++-config --libs`

endif

endif

OBJS = imageHelpers.o

default: fourier hough radon backprojection

fourier: $(OBJS)

hough: $(OBJS)

radon: $(OBJS)

backprojection: $(OBJS)

back: backprojection

imageHelpers.o: imageHelpers.hpp imageHelpers.cpp

clean:
	/bin/rm -f *.o fourier hough radon backprojection
