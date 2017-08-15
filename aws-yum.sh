#!/bin/sh

# update AWS Linux
sudo bash;
yum clean all; yum update -y;
reboot;

# install necessary tools
sudo yum install ftp git gcc-c++ libtool cmake libstdc++-static glibc-static emacs libpng-devel libpng-static libjpeg-turbo-devel libjpeg-turbo-static libtiff-devel libtiff-static zlib-devel zlib-static freetype freetype-devel cairo cairo-devel;

#
# at this point, you need to set up git, and pull the code down into the ~ec2-user directory
#

cd sinogram; mkdir libraries; cd libraries;

# bzip2
wget http://www.bzip.org/1.0.6/bzip2-1.0.6.tar.gz;
tar zxf bzip2-1.0.6.tar.gz; cd bzip2-1.0.6;
make; make install PREFIX=/home/ec2-user/sinogram/libraries;
cd ..; rm -rf bzip2-1.0.6;

# XZ
wget https://nchc.dl.sourceforge.net/project/lzmautils/xz-5.2.3.tar.gz
tar zxf xz-5.2.3.tar.gz; cd xz-5.2.3;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf xz-5.2.3;

# LCMS
wget https://nchc.dl.sourceforge.net/project/lcms/lcms/2.8/lcms2-2.8.tar.gz;
tar zxf lcms2-2.8.tar.gz; cd lcms2-2.8;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf lcms2-2.8;

# giblib
wget https://nchc.dl.sourceforge.net/project/giflib/giflib-5.1.4.tar.bz2;
tar jxf giflib-5.1.4.tar.bz2; cd giflib-5.1.4;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf giflib-5.1.4;

# jbigkit
wget http://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.1.tar.gz;
tar zxf jbigkit-2.1.tar.gz; cd jbigkit-2.1;
make; cp libjbig/*.h ../include; cp libjbig/*.a ../lib;
cd ..; rm -rf jbigkit-2.1;

# WebP
wget https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-0.6.0.tar.gz;
tar zxf libwebp-0.6.0.tar.gz; cd libwebp-0.6.0;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf libwebp-0.6.0;

# freetype
wget http://download.savannah.gnu.org/releases/freetype/freetype-2.8.tar.gz;
tar zxf freetype-2.8.tar.gz; cd freetype-2.8;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries --disable-shared;
make; make install;
cd ..; rm -rf freetype-2.8;

# libXML
wget ftp://anonymous:anonymous@xmlsoft.org/libxml2/libxml2-2.9.4.tar.gz;
tar zxf libxml2-2.9.4.tar.gz; cd libxml2-2.9.4;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf libxml2-2.9.4;

# expat
wget https://nchc.dl.sourceforge.net/project/expat/expat/2.2.3/expat-2.2.3.tar.bz2;
tar jxf expat-2.2.3.tar.bz2; cd expat-2.2.3;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf expat-2.2.3;

# JasPer
wget http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.12.tar.gz;
tar zxf jasper-2.0.12.tar.gz; cd jasper-2.0.12;
mv CMakeLists.txt CMakeLists.txt.orig; sed '3d' CMakeLists.txt.orig > CMakeLists.txt; # need to fix a line
mkdir aws; cd aws;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib cmake -D CMAKE_BUILD_TYPE=Release -D JAS_ENABLE_SHARED=OFF -D JAS_ENABLE_OPENGL=OFF -D CMAKE_INSTALL_PREFIX=/home/ec2-user/sinogram/libraries ..;
make; make install;
cd ../..; rm -rf jasper-2.0.12;

# GraphicsMagick
wget ftp://ftp.graphicsmagick.org/pub/GraphicsMagick/1.3/GraphicsMagick-1.3.26.tar.gz;
tar zxf GraphicsMagick-1.3.26.tar.gz; cd GraphicsMagick-1.3.26;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS="-L/home/ec2-user/sinogram/libraries/lib64 -L/home/ec2-user/sinogram/libraries/lib" ./configure --prefix=/home/ec2-user/sinogram/libraries --with-quantum-depth=16 --with-x=no;
make; make install;
cd ..; rm -rf GraphicsMagick-1.3.26;

# OpenCV
wget https://codeload.github.com/opencv/opencv/tar.gz/3.3.0; mv 3.3.0 opencv-3.3.0.tar.gz;
tar zxf opencv-3.3.0.tar.gz; cd opencv-3.3.0; mkdir aws; cd aws;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS="-L/home/ec2-user/sinogram/libraries/lib64 -L/home/ec2-user/sinogram/libraries/lib" cmake -D CMAKE_BUILD_TYPE=RELEASE -D ENABLE_CXX11=ON -D BUILD_SHARED_LIBS=OFF -D BUILD_opencv_calib3d=OFF -D BUILD_opencv_features2d=OFF -D BUILD_opencv_dnn=OFF -D BUILD_opencv_flann=OFF -D BUILD_opencv_hal=OFF -D BUILD_opencv_highgui=OFF -D BUILD_opencv_imgcodecs=OFF -D BUILD_opencv_ml=OFF -D BUILD_opencv_objdetect=OFF -D BUILD_opencv_photo=OFF -D BUILD_opencv_shape=OFF -D BUILD_opencv_stitching=OFF -D BUILD_opencv_superres=OFF -D BUILD_opencv_ts=OFF -D BUILD_opencv_video=OFF -D BUILD_opencv_videoio=OFF -D BUILD_opencv_videostab=OFF -D BUILD_opencv_viz=OFF -D BUILD_opencv_python=OFF -D BUILD_opencv_python2=OFF -D BUILD_opencv_python3=OFF -D BUILD_DOCS=OFF -D BUILD_EXAMPLES=OFF -D BUILD_C_EXAMPLES=OFF -D BUILD_TESTS=OFF -D BUILD_PERF_TESTS=OFF -D BUILD_WITH_DEBUG_INFO=OFF -D CMAKE_INSTALL_PREFIX=/home/ec2-user/sinogram/libraries ..;
make; make install;
cd ../..; rm -rf opencv-3.3.0;

cd ..;
