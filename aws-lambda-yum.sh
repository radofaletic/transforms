#!/bin/sh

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
wget https://nchc.dl.sourceforge.net/project/lzmautils/xz-5.2.3.tar.gz
tar zxf xz-5.2.3.tar.gz; cd xz-5.2.3;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --disable-static --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf xz-5.2.3;

# LibTIFF
wget ftp://download.osgeo.org/libtiff/tiff-4.0.8.tar.gz;
tar zxf tiff-4.0.8.tar.gz; cd tiff-4.0.8;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --disable-static --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf tiff-4.0.8;

# WebP
wget https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-0.6.0.tar.gz;
tar zxf libwebp-0.6.0.tar.gz; cd libwebp-0.6.0;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --disable-static --prefix=/home/ec2-user/sinogram/libraries;
make; make install;
cd ..; rm -rf libwebp-0.6.0;

# JasPer
wget http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.12.tar.gz;
tar zxf jasper-2.0.12.tar.gz; cd jasper-2.0.12;
mv CMakeLists.txt CMakeLists.txt.orig; sed '3d' CMakeLists.txt.orig > CMakeLists.txt; # need to remove a line that causes build problems
mkdir aws; cd aws;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib cmake -D CMAKE_BUILD_TYPE=Release -D CMAKE_INSTALL_PREFIX=/home/ec2-user/sinogram/libraries -D CMAKE_INSTALL_LIBDIR=/home/ec2-user/sinogram/libraries/lib ..;
make; make install;
cd ../..; rm -rf jasper-2.0.12;

# GraphicsMagick
wget https://nchc.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.26/GraphicsMagick-1.3.26.tar.xz;
tar Jxf GraphicsMagick-1.3.26.tar.xz; cd GraphicsMagick-1.3.26;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib ./configure --prefix=/home/ec2-user/sinogram/libraries --with-quantum-depth=16 --enable-shared --disable-static --with-x=no;
make; make install;
cd ..; rm -rf GraphicsMagick-1.3.26;

# OpenCV
wget https://codeload.github.com/opencv/opencv/tar.gz/3.3.0; mv 3.3.0 opencv-3.3.0.tar.gz;
tar zxf opencv-3.3.0.tar.gz; cd opencv-3.3.0; mkdir aws; cd aws;
CPPFLAGS=-I/home/ec2-user/sinogram/libraries/include LDFLAGS=-L/home/ec2-user/sinogram/libraries/lib cmake -D CMAKE_BUILD_TYPE=RELEASE -D ENABLE_CXX11=ON -D BUILD_opencv_calib3d=OFF -D BUILD_opencv_features2d=OFF -D BUILD_opencv_dnn=OFF -D BUILD_opencv_flann=OFF -D BUILD_opencv_hal=OFF -D BUILD_opencv_highgui=OFF -D BUILD_opencv_imgcodecs=OFF -D BUILD_opencv_ml=OFF -D BUILD_opencv_objdetect=OFF -D BUILD_opencv_photo=OFF -D BUILD_opencv_shape=OFF -D BUILD_opencv_stitching=OFF -D BUILD_opencv_superres=OFF -D BUILD_opencv_ts=OFF -D BUILD_opencv_video=OFF -D BUILD_opencv_videoio=OFF -D BUILD_opencv_videostab=OFF -D BUILD_opencv_viz=OFF -D BUILD_opencv_python=OFF -D BUILD_opencv_python2=OFF -D BUILD_opencv_python3=OFF -D BUILD_DOCS=OFF -D BUILD_EXAMPLES=OFF -D BUILD_C_EXAMPLES=OFF -D BUILD_TESTS=OFF -D BUILD_PERF_TESTS=OFF -D BUILD_WITH_DEBUG_INFO=OFF -D CMAKE_INSTALL_PREFIX=/home/ec2-user/sinogram/libraries ..;
make; make install;
cd ../..; rm -rf opencv-3.3.0;

cd ..;
