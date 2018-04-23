#!/bin/sh

# by default all third-party libraries are installed in /usr/local

# set up git, and pull the code down into the $HOME/Xcode directory
#
#cd $HOME/Xcode
#git clone git@bitbucket.org:radofaletic/sinogram.git;

cd libraries;

# lzma-xz
curl -O https://jaist.dl.sourceforge.net/project/lzmautils/xz-5.2.3.tar.gz
tar zxf xz-5.2.3.tar.gz; cd xz-5.2.3;
./configure; make;
sudo make install;
cd ..; rm -rf xz-5.2.3;

# JPEG
curl -O http://ijg.org/files/jpegsrc.v9c.tar.gz;
tar zxf jpegsrc.v9c.tar.gz; cd jpeg-9c;
./configure; make;
sudo make install;
cd ..; rm -rf jpeg-9c;

# PNG
curl -O https://jaist.dl.sourceforge.net/project/libpng/libpng16/1.6.34/libpng-1.6.34.tar.gz;
tar zxf libpng-1.6.34.tar.gz; cd libpng-1.6.34;
./configure; make;
sudo make install;
cd ..; rm -rf libpng-1.6.34;

# LibTIFF
curl -O http://download.osgeo.org/libtiff/tiff-4.0.9.tar.gz;
tar zxf tiff-4.0.9.tar.gz; cd tiff-4.0.9;
./configure; make;
sudo make install;
cd ..; rm -rf tiff-4.0.9;

# GIFLIB
curl -O https://jaist.dl.sourceforge.net/project/giflib/giflib-5.1.4.tar.bz2;
tar zxf giflib-5.1.4.tar.bz2; cd giflib-5.1.4;
./configure; make;
sudo make install;
cd ..; rm -rf giflib-5.1.4;

# LCMS
curl -O https://jaist.dl.sourceforge.net/project/lcms/lcms/2.9/lcms2-2.9.tar.gz;
tar zxf lcms2-2.9.tar.gz; cd lcms2-2.9;
./configure; make;
sudo make install;
cd ..; rm -rf lcms2-2.9;

# WebP
curl -O https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-0.6.1.tar.gz;
tar zxf libwebp-0.6.1.tar.gz; cd libwebp-0.6.1;
./configure --enable-libwebpmux --enable-libwebpdemux --enable-libwebpdecoder; make;
sudo make install;
cd ..; rm -rf libwebp-0.6.1;

# JasPer
curl -O http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.14.tar.gz
tar zxf jasper-2.0.14.tar.gz; cd jasper-2.0.14;
mkdir macos; cd macos;
cmake -D CMAKE_BUILD_TYPE=Release ..; make;
sudo make install;
cd ../..; rm -rf jasper-2.0.14;

# GraphicsMagick
curl -O https://jaist.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.28/GraphicsMagick-1.3.28.tar.xz;
tar Jxf GraphicsMagick-1.3.28.tar.xz; cd GraphicsMagick-1.3.28;
./configure --with-quantum-depth=16 --enable-shared --enable-static; make;
sudo make install;
cd ..; rm -rf GraphicsMagick-1.3.28;

# OpenCV
curl -O https://codeload.github.com/opencv/opencv/tar.gz/3.4.1; mv 3.4.1 opencv-3.4.1.tar.gz;
curl -O https://codeload.github.com/opencv/opencv_contrib/tar.gz/3.4.1; mv 3.4.1 opencv_contrib-3.4.1.tar.gz;
tar zxf opencv_contrib-3.4.1.tar.gz;
tar zxf opencv-3.4.1.tar.gz; cd opencv-3.4.1; mkdir macos; cd macos;
python ../platforms/osx/build_framework.py --contrib ../../opencv_contrib-3.4.1 .;
sudo mkdir /usr/local/Frameworks; sudo mv opencv2.framework /usr/local/Frameworks;
cd ../..; rm -rf opencv-3.4.1 opencv_contrib-3.4.1;

cd ..;
