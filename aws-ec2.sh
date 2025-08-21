#!/bin/sh

# This software can be built on any AWS Linux instance, including those using GPU hardware. AWS Deep Learning Base AMI is recommended if you want to use OpenCL or CUDA (https://aws.amazon.com/marketplace/pp/B07NMRZ463).

# by default all third-party libraries are installed in /usr/local

# update AWS Linux
echo 'export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/usr/local/lib64' >> .bash_profile;
sudo yum clean all; sudo yum update -y;
sudo reboot;


# install necessary dev tools
sudo yum install -y git ftp wget sed emacs make cmake pkgconfig libtool gcc gcc-c++ nasm zlib zlib-devel libpng libpng-devel libjpeg-turbo libjpeg-turbo-devel bzip2 bzip2-devel lcms2 lcms2-devel freetype freetype-devel expat expat-devel libxml2 libxml2-devel xz xz-libs xz-devel libtiff libtiff-devel jbigkit jbigkit-libs jbigkit-devel libwebp libwebp-devel jasper jasper-libs jasper-devel;


# GraphicsMagick
# http://www.graphicsmagick.org/
# note: a custom build is required, since the default pre-packaged builds are normally provided
#       using 8-bit colour channel scale rather than 16-bit
wget https://ixpeering.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.45/GraphicsMagick-1.3.45.tar.xz;
tar Jxf GraphicsMagick-1.3.45.tar.xz; cd GraphicsMagick-1.3.45;
./configure --with-quantum-depth=16 --enable-shared --enable-static;
make -j`nproc --all`;
sudo make install;
cd ..; rm -rf GraphicsMagick-1.3.45;


# OpenCV (this may take a long time to build if you are building the CUDA components, maybe an hour or two, depending on the number of hyper-threads available!)
# But… you don't need to install it if you are using one of the AWS Deep Learning AMIs.
# https://opencv.org/
wget https://codeload.github.com/opencv/opencv/tar.gz/refs/tags/4.12.0; mv 4.12.0 opencv-4.12.0.tar.gz;
wget https://codeload.github.com/opencv/opencv_contrib/tar.gz/refs/tags/4.12.0; mv 4.12.0 opencv_contrib-4.12.0.tar.gz;
tar zxf opencv_contrib-4.12.0.tar.gz;
tar zxf opencv-4.12.0.tar.gz;
cd opencv-4.12.0; mkdir aws; cd aws;
cmake \
    -D CUDA_TOOLKIT_ROOT_DIR=/usr/local/cuda \
    -D OPENCV_EXTRA_MODULES_PATH=../../opencv_contrib-4.12.0/modules \
    -D OPENCV_GENERATE_PKGCONFIG=ON \
    -D CMAKE_BUILD_TYPE=RELEASE \
    -D BUILD_DOCS=OFF \
    -D BUILD_EXAMPLES=OFF \
    -D BUILD_C_EXAMPLES=OFF \
    -D BUILD_TESTS=OFF \
    -D BUILD_PERF_TESTS=OFF \
    -D BUILD_WITH_DEBUG_INFO=OFF \
    -D BUILD_JAVA=OFF \
    -D WITH_1394=OFF \
    -D WITH_ADE=OFF \
    -D WITH_ARAVIS=OFF \
    -D WITH_AVFOUNDATION=OFF \
    -D WITH_CLP=OFF \
    -D WITH_EIGEN=OFF \
    -D WITH_FFMPEG=OFF \
    -D WITH_FREETYPE=OFF \
    -D WITH_GDAL=OFF \
    -D WITH_GDCM=OFF \
    -D WITH_GPHOTO2=OFF \
    -D WITH_GSTREAMER=OFF \
    -D WITH_HALIDE=OFF \
    -D WITH_IMGCODEC_HDR=OFF \
    -D WITH_IMGCODEC_PFM=OFF \
    -D WITH_IMGCODEC_PXM=OFF \
    -D WITH_IMGCODEC_SUNRASTER=OFF \
    -D WITH_INF_ENGINE=OFF \
    -D WITH_JASPER=OFF \
    -D WITH_JPEG=OFF \
    -D WITH_JULIA=OFF \
    -D WITH_LIBREALSENSE=OFF \
    -D WITH_MATLAP=OFF \
    -D WITH_MFX=OFF \
    -D WITH_NGRAPH=OFF \
    -D WITH_OPENEXR=OFF \
    -D WITH_OPENJPEG=OFF \
    -D WITH_OPENNI=OFF \
    -D WITH_OPENNI2=OFF \
    -D WITH_OPENVX=OFF \
    -D WITH_PLAIDML=OFF \
    -D WITH_PNG=OFF \
    -D WITH_PROTOBUF=OFF \
    -D WITH_PVAPI=OFF \
    -D WITH_QT=OFF \
    -D WITH_QUIRC=OFF \
    -D WITH_TIFF=OFF \
    -D WITH_VA=OFF \
    -D WITH_VA_INTEL=OFF \
    -D WITH_VTK=OFF \
    -D WITH_WEBP=OFF \
    -D WITH_XIMEA=OFF \
    -D WITH_ZLIB=OFF \
    -D BUILD_opencv_world=ON \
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
    -D BUILD_opencv_dnn=OFF \
    -D BUILD_opencv_dnn_objdetect=OFF \
    -D BUILD_opencv_dnn_superres=OFF \
    -D BUILD_opencv_dpm=OFF \
    -D BUILD_opencv_face=OFF \
    -D BUILD_opencv_freetype=OFF \
    -D BUILD_opencv_fuzzy=OFF \
    -D BUILD_opencv_gapi=OFF \
    -D BUILD_opencv_hal=OFF \
    -D BUILD_opencv_hdf=OFF \
    -D BUILD_opencv_hfs=OFF \
    -D BUILD_opencv_highgui=OFF \
    -D BUILD_opencv_img_hash=OFF \
    -D BUILD_opencv_intensity_transform=OFF \
    -D BUILD_opencv_java_bindings_generator=OFF \
    -D BUILD_opencv_js=OFF \
    -D BUILD_opencv_line_descriptor=OFF \
    -D BUILD_opencv_ml=OFF \
    -D BUILD_opencv_objc=OFF \
    -D BUILD_opencv_objdetect=OFF \
    -D BUILD_opencv_optflow=OFF \
    -D BUILD_opencv_ovis=OFF \
    -D BUILD_opencv_phase_unwrapping=OFF \
    -D BUILD_opencv_photo=OFF \
    -D BUILD_opencv_plot=OFF \
    -D BUILD_opencv_python=OFF \
    -D BUILD_opencv_python2=OFF \
    -D BUILD_opencv_python3=OFF \
    -D BUILD_opencv_python_bindings_generator=OFF \
    -D BUILD_opencv_quality=OFF \
    -D BUILD_opencv_rapid=OFF \
    -D BUILD_opencv_reg=OFF \
    -D BUILD_opencv_rgbd=OFF \
    -D BUILD_opencv_shape=OFF \
    -D BUILD_opencv_saliency=OFF \
    -D BUILD_opencv_sfm=OFF \
    -D BUILD_opencv_shape=OFF \
    -D BUILD_opencv_stereo=OFF \
    -D BUILD_opencv_stitching=OFF \
    -D BUILD_opencv_structured_light=OFF \
    -D BUILD_opencv_superres=OFF \
    -D BUILD_opencv_surface_matching=OFF \
    -D BUILD_opencv_text=OFF \
    -D BUILD_opencv_tracking=OFF \
    -D BUILD_opencv_ts=OFF \
    -D BUILD_opencv_videoio=OFF \
    -D BUILD_opencv_videostab=OFF \
    -D BUILD_opencv_viz=OFF \
    -D BUILD_opencv_xfeatures2d=OFF \
    -D BUILD_opencv_xobjdetect=OFF \
    -D BUILD_opencv_xphoto=OFF \
    ..;
make -j`nproc --all`; sudo make install;
cd ../..; rm -rf opencv-4.12.0 opencv_contrib-4.12.0;


# create new ssh key
ssh-keygen; # then need to copy ~/.ssh/id_rsa.pub to the Bitbucket console
cat ~/.ssh/id_rsa.pub;


#
# at this point, you need to set up git, and pull the code down into the ~ec2-user home directory
#
git clone git@github.com:radofaletic/transforms.git;
cd ~/transforms;
