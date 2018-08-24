#!/bin/sh

# by default all third-party libraries are installed in /usr/local

# set up git, and pull the code down into your Xcode directory
#
#cd your_Xcode_directory
#git clone git@bitbucket.org:radofaletic/transforms.git;

cd libraries;

# lzma-xz
# https://tukaani.org/xz
curl -O https://jaist.dl.sourceforge.net/project/lzmautils/xz-5.2.4.tar.xz;
tar Jxf xz-5.2.4.tar.xz; cd xz-5.2.4;
./configure; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf xz-5.2.4;

# JPEG
# http://ijg.org/
curl -O http://ijg.org/files/jpegsrc.v9c.tar.gz;
tar zxf jpegsrc.v9c.tar.gz; cd jpeg-9c;
./configure; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf jpeg-9c;

# PNG
# http://www.libpng.org/pub/png/pngcode.html
curl -O https://jaist.dl.sourceforge.net/project/libpng/libpng16/1.6.35/libpng-1.6.35.tar.gz;
tar zxf libpng-1.6.35.tar.gz; cd libpng-1.6.35;
./configure; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf libpng-1.6.35;

# LibTIFF
# http://www.simplesystems.org/libtiff
curl -O http://download.osgeo.org/libtiff/tiff-4.0.9.tar.gz;
tar zxf tiff-4.0.9.tar.gz; cd tiff-4.0.9;
./configure; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf tiff-4.0.9;

# GIFLIB
# https://sourceforge.net/projects/giflib
curl -O https://jaist.dl.sourceforge.net/project/giflib/giflib-5.1.4.tar.bz2;
tar zxf giflib-5.1.4.tar.bz2; cd giflib-5.1.4;
./configure; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf giflib-5.1.4;

# LCMS
# http://www.littlecms.com/
curl -O https://jaist.dl.sourceforge.net/project/lcms/lcms/2.9/lcms2-2.9.tar.gz;
tar zxf lcms2-2.9.tar.gz; cd lcms2-2.9;
./configure; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf lcms2-2.9;

# WebP
# http://downloads.webmproject.org/releases/webp
curl -O https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.0.0.tar.gz;
tar zxf libwebp-1.0.0.tar.gz; cd libwebp-1.0.0;
./configure --enable-libwebpmux --enable-libwebpdemux --enable-libwebpdecoder; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf libwebp-1.0.0;

# JasPer
# http://www.ece.uvic.ca/~frodo/jasper
curl -O http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.14.tar.gz
tar zxf jasper-2.0.14.tar.gz; cd jasper-2.0.14;
mkdir macos; cd macos;
cmake -D CMAKE_BUILD_TYPE=Release ..; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ../..; rm -rf jasper-2.0.14;

# GraphicsMagick
# http://www.graphicsmagick.org/
curl -O https://jaist.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.30/GraphicsMagick-1.3.30.tar.xz;
tar Jxf GraphicsMagick-1.3.30.tar.xz; cd GraphicsMagick-1.3.30;
./configure --with-quantum-depth=16 --enable-shared --enable-static; make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf GraphicsMagick-1.3.30;

# OpenCV
# https://opencv.org/
curl -O https://codeload.github.com/opencv/opencv/tar.gz/3.4.2; mv 3.4.2 opencv-3.4.2.tar.gz;
curl -O https://codeload.github.com/opencv/opencv_contrib/tar.gz/3.4.2; mv 3.4.2 opencv_contrib-3.4.2.tar.gz;
tar zxf opencv_contrib-3.4.2.tar.gz;
tar zxf opencv-3.4.2.tar.gz; cd opencv-3.4.2; mkdir macos; cd macos;
python ../platforms/osx/build_framework.py --contrib ../../opencv_contrib-3.4.2 .;
sudo mkdir /usr/local/Frameworks; sudo mv opencv2.framework /usr/local/Frameworks;
cd ../..; rm -rf opencv-3.4.2 opencv_contrib-3.4.2;

cd ..;
