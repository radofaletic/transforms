#!/bin/sh

# set the home directory for your Xcode projects
HOME=/Users/rado

# set up git, and pull the code down into the $HOME/Xcode directory
#
#cd $HOME/Xcode
#git clone git@bitbucket.org:radofaletic/sinogram.git;

cd libraries;

# lzma-xz
curl -O https://nchc.dl.sourceforge.net/project/lzmautils/xz-5.2.3.tar.gz
tar zxf xz-5.2.3.tar.gz; cd xz-5.2.3;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf xz-5.2.3;

# JPEG
curl -O http://ijg.org/files/jpegsrc.v9b.tar.gz;
tar zxf jpegsrc.v9b.tar.gz; cd jpeg-9b;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf jpeg-9b;

# PNG
curl -O https://nchc.dl.sourceforge.net/project/libpng/libpng16/1.6.34/libpng-1.6.34.tar.gz;
tar zxf libpng-1.6.34.tar.gz; cd libpng-1.6.34;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf libpng-1.6.34;

# LibTIFF
curl -O ftp://download.osgeo.org/libtiff/tiff-4.0.8.tar.gz;
tar zxf tiff-4.0.8.tar.gz; cd tiff-4.0.8;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf tiff-4.0.8;

# GIFLIB
curl -O https://nchc.dl.sourceforge.net/project/giflib/giflib-5.1.4.tar.bz2;
tar zxf giflib-5.1.4.tar.bz2; cd giflib-5.1.4;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf giflib-5.1.4;

# LCMS
curl -O https://jaist.dl.sourceforge.net/project/lcms/lcms/2.9/lcms2-2.9.tar.gz;
tar zxf lcms2-2.9.tar.gz; cd lcms2-2.9;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf lcms2-2.9;

# WebP
curl -O https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-0.6.0.tar.gz
tar zxf libwebp-0.6.0.tar.gz; cd libwebp-0.6.0;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries;
make; make install;
cd ..; rm -rf libwebp-0.6.0;

# JasPer
curl -O http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.14.tar.gz
tar zxf jasper-2.0.14.tar.gz; cd jasper-2.0.14;
mkdir macos; cd macos;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib cmake -D CMAKE_BUILD_TYPE=Release -D CMAKE_INSTALL_PREFIX=$HOME/Xcode/TransForm/libraries -D CMAKE_INSTALL_LIBDIR=$HOME/Xcode/TransForm/libraries/lib ..;
make; make install;
cd ../..; rm -rf jasper-2.0.14;

# GraphicsMagick
curl -O https://nchc.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.26/GraphicsMagick-1.3.26.tar.gz;
tar zxf GraphicsMagick-1.3.26.tar.gz; cd GraphicsMagick-1.3.26;
CPPFLAGS=-I$HOME/Xcode/TransForm/libraries/include LDFLAGS=-L$HOME/Xcode/TransForm/libraries/lib ./configure --prefix=$HOME/Xcode/TransForm/libraries --with-quantum-depth=16 --enable-shared --enable-static --with-x=no;
make; make install;
cd ..; rm -rf GraphicsMagick-1.3.26;

# OpenCV
curl -O https://codeload.github.com/opencv/opencv/tar.gz/3.3.1; mv 3.3.1 opencv-3.3.1.tar.gz;
tar zxf opencv-3.3.1.tar.gz; cd opencv-3.3.1; mkdir macos; cd macos;
python ../platforms/osx/build_framework.py .;
mv opencv2.framework ../../lib; cd ../..; rm -rf opencv-3.3.1;

cd ..;
