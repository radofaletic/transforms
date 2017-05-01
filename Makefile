
# Makefiles for Rado Faletic’s sinogram projection routines
# February 2017
#
# Rado Faletič (rado.faletic@me.com), 21st March 2017
#

.SUFFIXES: .cpp .o .h

#CXXFLAGS = -std=c++11 -g -O0 -DDEBUG `../libraries/bin/GraphicsMagick++-config --cxxflags` # debugging
CXXFLAGS = -std=c++11 -O3 -DDEBUG `../libraries/bin/GraphicsMagick++-config --cxxflags`

CPPFLAGS = -I. `../libraries/bin/GraphicsMagick++-config --cppflags`

LDFLAGS = -L. `../libraries/bin/GraphicsMagick++-config --ldflags`

LDLIBS = `../libraries/bin/GraphicsMagick++-config --libs` # macOS
#LDLIBS = `../libraries/bin/GraphicsMagick++-config --libs` `../libraries/bin/xml2-config --libs` -lpthread # Linux

OBJS = file.o geometry.o sinogram.o

default: main

main: $(OBJS)

file.o: file.cpp file.h

geometry.o: geometry.cpp geometry.h

sinogram.o: sinogram.cpp sinogram.h file.h geometry.h

clean:
	/bin/rm -f *.o
