
# Makefiles for Rado Faletic’s sinogram routines
# February 2017
#
# Rado Faletič (rado.faletic@me.com), 14th June 2017
#

.SUFFIXES: .cpp .o .h

#CXXFLAGS = -std=c++11 -g -O0 -DDEBUG `./libraries/bin/GraphicsMagick++-config --cxxflags` # debugging
CXXFLAGS = -std=c++14 -O3 -DDEBUG `./libraries/bin/GraphicsMagick++-config --cxxflags` # macOS
#CXXFLAGS = -std=c++11 -O3 -DDEBUG -static `./libraries/bin/GraphicsMagick++-config --cxxflags` # Linux

CPPFLAGS = -I. `./libraries/bin/GraphicsMagick++-config --cppflags`

LDFLAGS = -L. `./libraries/bin/GraphicsMagick++-config --ldflags`

LDLIBS = `./libraries/bin/GraphicsMagick++-config --libs` # macOS
#LDLIBS = `./libraries/bin/GraphicsMagick++-config --libs` `./libraries/bin/xml2-config --libs` -lpthread # Linux

OBJS = magickhelpers.o projections.o

default: sinogram

sinogram: $(OBJS)

magickhelpers.o: magickhelpers.cpp magickhelpers.hpp

projections.o: magickhelpers.hpp projections.cpp projections.hpp

clean:
	/bin/rm -f *.o sinogram aws-lambda/sinogram
