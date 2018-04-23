#!/bin/sh

# by default all third-party libraries are installed in ~/sinogram/libraries
PREFIX=/home/ec2-user/sinogram/libraries

# install necessary dev tools
sudo yum install git ftp sed emacs make cmake pkgconfig libtool gcc gcc-c++ nasm zlib-devel libpng-devel libjpeg-turbo-devel giflib-devel bzip2-devel lcms2-devel freetype-devel expat-devel libxml2-devel;

# create new ssh key
ssh-keygen; # then need to copy ~/.ssh/id_rsa.pub to the Bitbucket console

#
# at this point, you need to set up git, and pull the code down into the ~ec2-user home directory
#
git clone git@bitbucket.org:radofaletic/sinogram.git;

cd ~/sinogram; mkdir libraries; cd libraries;

# lzma-xz
wget https://jaist.dl.sourceforge.net/project/lzmautils/xz-5.2.3.tar.gz
tar zxf xz-5.2.3.tar.gz; cd xz-5.2.3;
CPPFLAGS=-I$(PREFIX)/libraries/include LDFLAGS=-L$(PREFIX)/lib ./configure --disable-static --prefix=$(PREFIX);
make; make install;
cd ..; rm -rf xz-5.2.3;

# LibTIFF
wget http://download.osgeo.org/libtiff/tiff-4.0.9.tar.gz;
tar zxf tiff-4.0.9.tar.gz; cd tiff-4.0.9;
CPPFLAGS=-I$(PREFIX)/include LDFLAGS=-L$(PREFIX)/lib ./configure --disable-static --prefix=$(PREFIX);
make; make install;
cd ..; rm -rf tiff-4.0.9;

# WebP
wget https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-0.6.1.tar.gz;
tar zxf libwebp-0.6.1.tar.gz; cd libwebp-0.6.1;
CPPFLAGS=-I$(PREFIX)/include LDFLAGS=-L$(PREFIX)/lib ./configure --enable-libwebpmux --enable-libwebpdemux --enable-libwebpdecoder --disable-static --prefix=$(PREFIX);
make; make install;
cd ..; rm -rf libwebp-0.6.1;

# JasPer
wget http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.14.tar.gz;
tar zxf jasper-2.0.14.tar.gz; cd jasper-2.0.14;
mv CMakeLists.txt CMakeLists.txt.orig; sed '3d' CMakeLists.txt.orig > CMakeLists.txt; # need to remove a line that causes build problems
mkdir aws; cd aws;
CPPFLAGS=-I$(PREFIX)/include LDFLAGS=-L$(PREFIX)/lib cmake -D CMAKE_BUILD_TYPE=Release -D CMAKE_INSTALL_PREFIX=$(PREFIX) -D CMAKE_INSTALL_LIBDIR=$(PREFIX)/lib ..;
make; make install;
cd ../..; rm -rf jasper-2.0.14;

# GraphicsMagick
wget https://jaist.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.28/GraphicsMagick-1.3.28.tar.xz;
tar Jxf GraphicsMagick-1.3.28.tar.xz; cd GraphicsMagick-1.3.28;
CPPFLAGS=-I$(PREFIX)/include LDFLAGS=-L$(PREFIX)/lib ./configure --prefix=$(PREFIX) --with-quantum-depth=16 --enable-shared --disable-static;
make; make install;
cd ..; rm -rf GraphicsMagick-1.3.28;

# OpenCV
wget https://codeload.github.com/opencv/opencv/tar.gz/3.4.1; mv 3.4.1 opencv-3.4.1.tar.gz;
wget https://codeload.github.com/opencv/opencv_contrib/tar.gz/3.4.1; mv 3.4.1 opencv_contrib-3.4.1.tar.gz;
tar zxf opencv_contrib-3.4.1.tar.gz;
tar zxf opencv-3.4.1.tar.gz;
cd opencv-3.4.1; mkdir aws; cd aws;

CPPFLAGS=-I$(PREFIX)/include LDFLAGS=-L$(PREFIX)/lib cmake -D CMAKE_BUILD_TYPE=RELEASE -D BUILD_opencv_calib3d=OFF -D BUILD_opencv_features2d=OFF -D BUILD_opencv_dnn=OFF -D BUILD_opencv_flann=OFF -D BUILD_opencv_hal=OFF -D BUILD_opencv_highgui=OFF -D BUILD_opencv_imgcodecs=OFF -D BUILD_opencv_ml=OFF -D BUILD_opencv_objdetect=OFF -D BUILD_opencv_photo=OFF -D BUILD_opencv_shape=OFF -D BUILD_opencv_stitching=OFF -D BUILD_opencv_superres=OFF -D BUILD_opencv_ts=OFF -D BUILD_opencv_video=OFF -D BUILD_opencv_videoio=OFF -D BUILD_opencv_videostab=OFF -D BUILD_opencv_viz=OFF -D BUILD_opencv_python=OFF -D BUILD_opencv_python2=OFF -D BUILD_opencv_python3=OFF -D BUILD_DOCS=OFF -D BUILD_EXAMPLES=OFF -D BUILD_C_EXAMPLES=OFF -D BUILD_TESTS=OFF -D BUILD_PERF_TESTS=OFF -D BUILD_WITH_DEBUG_INFO=OFF -D OPENCV_EXTRA_MODULES_PATH=../../opencv_contrib-3.4.1/modules -D CMAKE_INSTALL_PREFIX=$(PREFIX) ..;
make -j5; make install;
cd ../..; rm -rf opencv-3.4.1 opencv_contrib-3.4.1;

cd ..;
