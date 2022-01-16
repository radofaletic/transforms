#!/bin/sh

# by default all third-party libraries are installed in /usr/local

# set up git, and pull the code down into your Xcode directory
#
#cd your_Xcode_directory
#git clone git@bitbucket.org:radofaletic/transforms.git;

cd libraries;

# pkg-config
# http://pkg-config.freedesktop.org/
curl -O https://pkg-config.freedesktop.org/releases/pkg-config-0.29.2.tar.gz;
tar zxf pkg-config-0.29.2.tar.gz; cd pkg-config-0.29.2;
./configure --with-internal-glib;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf pkg-config-0.29.2;

# lzma-xz
# https://tukaani.org/xz
curl -O https://nchc.dl.sourceforge.net/project/lzmautils/xz-5.2.5.tar.xz;
tar Jxf xz-5.2.5.tar.xz; cd xz-5.2.5;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf xz-5.2.5;

# JPEG
# http://ijg.org/
curl -O http://ijg.org/files/jpegsrc.v9d.tar.gz;
tar zxf jpegsrc.v9d.tar.gz; cd jpeg-9d;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf jpeg-9d;

# PNG
# http://www.libpng.org/pub/png/pngcode.html
curl -O https://nchc.dl.sourceforge.net/project/libpng/libpng16/1.6.37/libpng-1.6.37.tar.gz;
tar zxf libpng-1.6.37.tar.gz; cd libpng-1.6.37;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf libpng-1.6.37;

# LibTIFF
# http://www.simplesystems.org/libtiff
curl -O https://download.osgeo.org/libtiff/tiff-4.3.0.tar.gz;
tar zxf tiff-4.3.0.tar.gz; cd tiff-4.3.0;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf tiff-4.3.0;

# LCMS
# http://www.littlecms.com/
curl -O https://ixpeering.dl.sourceforge.net/project/lcms/lcms/2.12/lcms2-2.12.tar.gz;
tar zxf lcms2-2.12.tar.gz; cd lcms2-2.12;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf lcms2-2.12;

# WebP
# http://downloads.webmproject.org/releases/webp
curl -O http://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.2.1.tar.gz;
tar zxf libwebp-1.2.1.tar.gz; cd libwebp-1.2.1;
./configure --enable-libwebpmux --enable-libwebpdemux --enable-libwebpdecoder;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf libwebp-1.2.1;

# JasPer
# https://github.com/jasper-software/jasper/releases
curl -O https://codeload.github.com/jasper-software/jasper/tar.gz/refs/tags/version-2.0.33
mv version-2.0.33 jasper-version-2.0.33.tar.gz
tar zxf jasper-version-2.0.33.tar.gz; cd jasper-version-2.0.33;
mkdir macos; cd macos;
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release ..;
make clean all -j`sysctl -n hw.ncpu`;
sudo make install;
cd ../..; rm -rf jasper-version-2.0.33;

# GraphicsMagick
# http://www.graphicsmagick.org/
curl -O https://jaist.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.37/GraphicsMagick-1.3.37.tar.xz;
tar Jxf GraphicsMagick-1.3.37.tar.xz; cd GraphicsMagick-1.3.37;
./configure --with-quantum-depth=16 --enable-shared --enable-static;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf GraphicsMagick-1.3.37;

# OpenCV
# https://opencv.org/
curl -O https://codeload.github.com/opencv/opencv/tar.gz/4.5.5; mv 4.5.5 opencv-4.5.5.tar.gz;
curl -O https://codeload.github.com/opencv/opencv_contrib/tar.gz/4.5.5; mv 4.5.5 opencv_contrib-4.5.5.tar.gz;
tar zxf opencv_contrib-4.5.5.tar.gz;
tar zxf opencv-4.5.5.tar.gz; cd opencv-4.5.5; mkdir macos; cd macos;
python ../platforms/osx/build_framework.py \
    --contrib ../../opencv_contrib-4.5.5 \
    --archs=arm64 \
    --macos_archs=arm64 \
    --disable=1394 \
    --disable=ADE \
    --disable=ARAVIS \
    --disable=AVFOUNDATION \
    --disable=CLP \
    --disable=CUDA \
    --disable=EIGEN \
    --disable=FFMPEG \
    --disable=FREETYPE \
    --disable=GDAL \
    --disable=GDCM \
    --disable=GPHOTO2 \
    --disable=GSTREAMER \
    --disable=HALIDE \
    --disable=IMGCODEC_HDR \
    --disable=IMGCODEC_PFM \
    --disable=IMGCODEC_PXM \
    --disable=IMGCODEC_SUNRASTER \
    --disable=INF_ENGINE \
    --disable=JASPER \
    --disable=JPEG \
    --disable=JULIA \
    --disable=LIBREALSENSE \
    --disable=MATLAP \
    --disable=MFX \
    --disable=NGRAPH \
    --disable=OPENJPEG \
    --disable=OPENNI \
    --disable=OPENNI2 \
    --disable=OPENVX \
    --disable=PLAIDML \
    --disable=PNG \
    --disable=PROTOBUF \
    --disable=PVAPI \
    --disable=QT \
    --disable=QUIRC \
    --disable=TIFF \
    --disable=VA \
    --disable=VA_INTEL \
    --disable=VTK \
    --disable=WEBP \
    --disable=XIMEA \
    --enable_nonfree \
    --macosx_deployment_target=12.0 \
    --without=aruco \
    --without=bgsegm \
    --without=bioinspired \
    --without=ccalib \
    --without=datasets \
    --without=dnn \
    --without=dnn_objdetect \
    --without=dnn_superres \
    --without=dpm \
    --without=face \
    --without=fuzzy \
    --without=gapi \
    --without=hfs \
    --without=highgui \
    --without=img_hash \
    --without=intensity_transform \
    --without=java_bindings_generator \
    --without=js \
    --without=line_descriptor \
    --without=ml \
    --without=objc \
    --without=objdetect \
    --without=optflow \
    --without=phase_unwrapping \
    --without=photo \
    --without=plot \
    --without=quality \
    --without=rapid \
    --without=reg \
    --without=rgbd \
    --without=saliency \
    --without=shape \
    --without=stereo \
    --without=stitching \
    --without=structured_light \
    --without=superres \
    --without=surface_matching \
    --without=text \
    --without=tracking \
    --without=videoio \
    --without=videostab \
    --without=xfeatures2d \
    --without=xobjdetect \
    --without=xphoto \
    .;
sudo mkdir /usr/local/Frameworks; sudo mv -f opencv2.framework /usr/local/Frameworks;
cd ../..; rm -rf opencv-4.5.5 opencv_contrib-4.5.5;


cd ..;

