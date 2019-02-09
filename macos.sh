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
curl -O https://excellmedia.dl.sourceforge.net/project/lzmautils/xz-5.2.4.tar.xz;
tar Jxf xz-5.2.4.tar.xz; cd xz-5.2.4;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf xz-5.2.4;

# JPEG
# http://ijg.org/
curl -O http://ijg.org/files/jpegsrc.v9c.tar.gz;
tar zxf jpegsrc.v9c.tar.gz; cd jpeg-9c;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf jpeg-9c;

# PNG
# http://www.libpng.org/pub/png/pngcode.html
curl -O https://excellmedia.dl.sourceforge.net/project/libpng/libpng16/1.6.36/libpng-1.6.36.tar.gz;
tar zxf libpng-1.6.36.tar.gz; cd libpng-1.6.36;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf libpng-1.6.36;

# LibTIFF
# http://www.simplesystems.org/libtiff
curl -O http://download.osgeo.org/libtiff/tiff-4.0.10.tar.gz;
tar zxf tiff-4.0.10.tar.gz; cd tiff-4.0.10;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf tiff-4.0.10;

# GIFLIB
# https://sourceforge.net/projects/giflib
curl -O https://excellmedia.dl.sourceforge.net/project/giflib/giflib-5.1.4.tar.bz2;
tar zxf giflib-5.1.4.tar.bz2; cd giflib-5.1.4;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf giflib-5.1.4;

# LCMS
# http://www.littlecms.com/
curl -O https://excellmedia.dl.sourceforge.net/project/lcms/lcms/2.9/lcms2-2.9.tar.gz;
tar zxf lcms2-2.9.tar.gz; cd lcms2-2.9;
./configure;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf lcms2-2.9;

# WebP
# http://downloads.webmproject.org/releases/webp
curl -O https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.0.2.tar.gz;
tar zxf libwebp-1.0.2.tar.gz; cd libwebp-1.0.2;
./configure --enable-libwebpmux --enable-libwebpdemux --enable-libwebpdecoder;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ..; rm -rf libwebp-1.0.2;

# JasPer
# http://www.ece.uvic.ca/~frodo/jasper
curl -O http://www.ece.uvic.ca/~frodo/jasper/software/jasper-2.0.14.tar.gz
tar zxf jasper-2.0.14.tar.gz; cd jasper-2.0.14;
mkdir macos; cd macos;
cmake -D CMAKE_BUILD_TYPE=Release ..;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ../..; rm -rf jasper-2.0.14;

# GraphicsMagick
# http://www.graphicsmagick.org/
curl -O https://excellmedia.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.31/GraphicsMagick-1.3.31.tar.xz;
tar Jxf GraphicsMagick-1.3.31.tar.xz; cd GraphicsMagick-1.3.31;
./configure --with-quantum-depth=16 --enable-shared --enable-static;
make -j`sysctl -n hw.ncpu`; sudo make install;
cd ..; rm -rf GraphicsMagick-1.3.31;

# OpenCV
# https://opencv.org/
curl -O https://codeload.github.com/opencv/opencv/tar.gz/4.0.1; mv 4.0.1 opencv-4.0.1.tar.gz;
curl -O https://codeload.github.com/opencv/opencv_contrib/tar.gz/4.0.1; mv 4.0.1 opencv_contrib-4.0.1.tar.gz;
tar zxf opencv_contrib-4.0.1.tar.gz;
tar zxf opencv-4.0.1.tar.gz; cd opencv-4.0.1; mkdir macos; cd macos;
# python ../platforms/osx/build_framework.py --contrib ../../opencv_contrib-4.0.1 .;
# sudo mkdir /usr/local/Frameworks; sudo mv opencv2.framework /usr/local/Frameworks;
cmake \
    -D CMAKE_OSX_ARCHITECTURES=x86_64 \
    -D OPENCV_EXTRA_MODULES_PATH=../../opencv_contrib-4.0.1/modules \
    -D OPENCV_GENERATE_PKGCONFIG=ON \
    -D CMAKE_BUILD_TYPE=RELEASE \
    -D BUILD_DOCS=OFF \
    -D BUILD_EXAMPLES=OFF \
    -D BUILD_C_EXAMPLES=OFF \
    -D BUILD_TESTS=OFF \
    -D BUILD_PERF_TESTS=OFF \
    -D BUILD_WITH_DEBUG_INFO=OFF \
    -D BUILD_JAVA=OFF \
    -D BUILD_opencv_java_bindings_generator=OFF \
    -D WITH_1394=OFF \
    -D WITH_AVFOUNDATION=OFF \
    -D WITH_GSTREAMER=OFF \
    -D WITH_IMGCODEC_HDR=OFF \
    -D WITH_IMGCODEC_PFM=OFF \
    -D WITH_IMGCODEC_PXM=OFF \
    -D WITH_IMGCODEC_SUNRASTER=OFF \
    -D WITH_JASPER=OFF \
    -D WITH_JPEG=OFF \
    -D WITH_OPENEXR=OFF \
    -D WITH_PNG=OFF \
    -D WITH_TIFF=OFF \
    -D WITH_WEBP=OFF \
    -D WITH_ZLIB=OFF \
    -D WITH_FFMPEG=OFF \
    -D WITH_MATLAB=OFF \
    -D BUILD_opencv_world=ON \
    -D BUILD_opencv_python=OFF \
    -D BUILD_opencv_python2=OFF \
    -D BUILD_opencv_python3=OFF \
    -D BUILD_opencv_python_bindings_generator=OFF \
    -D BUILD_opencv_videoio=OFF \
    -D BUILD_opencv_highgui=OFF \
    -D BUILD_opencv_video=OFF \
    -D BUILD_opencv_objdetect=OFF \
    -D BUILD_opencv_dnn=OFF \
    -D BUILD_opencv_ml=OFF \
    -D BUILD_opencv_photo=OFF \
    -D BUILD_opencv_stitching=OFF \
    -D BUILD_opencv_gapi=OFF \
    -D BUILD_opencv_apps=OFF \
    -D BUILD_opencv_aruco=OFF \
    -D BUILD_opencv_bgsegm=OFF \
    -D BUILD_opencv_bioinspired=OFF \
    -D BUILD_opencv_ccalib=OFF \
    -D BUILD_opencv_cnn_3dobj=OFF \
    -D BUILD_opencv_cudabgsegm=OFF \
    -D BUILD_opencv_cudacodec=OFF \
    -D BUILD_opencv_cudafeatures2d=OFF \
    -D BUILD_opencv_cudalegacy=OFF \
    -D BUILD_opencv_cudaobjdetect=OFF \
    -D BUILD_opencv_cudaoptflow=OFF \
    -D BUILD_opencv_cudastereo=OFF \
    -D BUILD_opencv_cvv=OFF \
    -D BUILD_opencv_datasets=OFF \
    -D BUILD_opencv_dnn_objdetect=OFF \
    -D BUILD_opencv_dpm=OFF \
    -D BUILD_opencv_face=OFF \
    -D BUILD_opencv_freetype=OFF \
    -D BUILD_opencv_fuzzy=OFF \
    -D BUILD_opencv_hal=OFF \
    -D BUILD_opencv_hdf=OFF \
    -D BUILD_opencv_hfs=OFF \
    -D BUILD_opencv_img_hash=OFF \
    -D BUILD_opencv_js=OFF \
    -D BUILD_opencv_line_descriptor=OFF \
    -D BUILD_opencv_optflow=OFF \
    -D BUILD_opencv_ovis=OFF \
    -D BUILD_opencv_phase_unwrapping=OFF \
    -D BUILD_opencv_plot=OFF \
    -D BUILD_opencv_reg=OFF \
    -D BUILD_opencv_rgbd=OFF \
    -D BUILD_opencv_shape=OFF \
    -D BUILD_opencv_saliency=OFF \
    -D BUILD_opencv_sfm=OFF \
    -D BUILD_opencv_shape=OFF \
    -D BUILD_opencv_stereo=OFF \
    -D BUILD_opencv_structured_light=OFF \
    -D BUILD_opencv_superres=OFF \
    -D BUILD_opencv_surface_matching=OFF \
    -D BUILD_opencv_text=OFF \
    -D BUILD_opencv_tracking=OFF \
    -D BUILD_opencv_ts=OFF \
    -D BUILD_opencv_videostab=OFF \
    -D BUILD_opencv_viz=OFF \
    -D BUILD_opencv_xfeatures2d=OFF \
    -D BUILD_opencv_xobjdetect=OFF \
    -D BUILD_opencv_xphoto=OFF \
    ..;
make -j`sysctl -n hw.ncpu`;
sudo make install;
cd ../..; rm -rf opencv-4.0.1 opencv_contrib-4.0.1;


cd ..;

