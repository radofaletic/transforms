#!/bin/sh

# This software can be built on any AWS Linux instance, however it performs best when it can use GPU hardware. The AWS Deep Learning Base AMI is recommended if you want to use OpenCL or CUDA (https://aws.amazon.com/marketplace/pp/B077GFM7L7).

# by default all third-party libraries are installed in /usr/local

# update AWS Linux
echo 'export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/usr/local/lib64' >> .bash_profile
sudo yum clean all; sudo yum update -y;
sudo reboot;


# install necessary dev tools
sudo yum install -y git ftp wget sed emacs make cmake pkgconfig libtool gcc gcc-c++ nasm zlib zlib-devel libpng libpng-devel libjpeg-turbo libjpeg-turbo-devel giflib giflib-devel bzip2 bzip2-devel lcms2 lcms2-devel freetype freetype-devel expat expat-devel libxml2 libxml2-devel xz xz-libs xz-devel libtiff libtiff-devel jbigkit jbigkit-libs jbigkit-devel libwebp libwebp-devel jasper jasper-libs jasper-devel;


# GraphicsMagick
# http://www.graphicsmagick.org/
wget https://jaist.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.30/GraphicsMagick-1.3.30.tar.xz;
tar Jxf GraphicsMagick-1.3.30.tar.xz; cd GraphicsMagick-1.3.30;
./configure --with-quantum-depth=16 --enable-shared --enable-static; make -j`nproc --all`; sudo make install;
cd ..; rm -rf GraphicsMagick-1.3.30;


# OpenCV (this may take a long time to build if you are building the CUDA components, maybe an hour or two, depending on the number of hyper-threads available!)
# But… you don't need to install it if you are using one of the AWS Deep Learning AMIs.
# https://opencv.org/
wget https://codeload.github.com/opencv/opencv/tar.gz/3.4.2; mv 3.4.2 opencv-3.4.2.tar.gz;
wget https://codeload.github.com/opencv/opencv_contrib/tar.gz/3.4.2; mv 3.4.2 opencv_contrib-3.4.2.tar.gz;
tar zxf opencv_contrib-3.4.2.tar.gz;
tar zxf opencv-3.4.2.tar.gz;
cd opencv-3.4.2; mkdir aws; cd aws;
cmake -D CMAKE_BUILD_TYPE=RELEASE -D BUILD_DOCS=OFF -D BUILD_EXAMPLES=OFF -D BUILD_C_EXAMPLES=OFF -D BUILD_TESTS=OFF -D BUILD_PERF_TESTS=OFF -D BUILD_WITH_DEBUG_INFO=OFF -D OPENCV_EXTRA_MODULES_PATH=../../opencv_contrib-3.4.2/modules -D CUDA_TOOLKIT_ROOT_DIR=/usr/local/cuda ..;
make -j`nproc --all`; sudo make install;
cd ../..; rm -rf opencv-3.4.2 opencv_contrib-3.4.2;


# create new ssh key
ssh-keygen; # then need to copy ~/.ssh/id_rsa.pub to the Bitbucket console
cat ~/.ssh/id_rsa.pub;


#
# at this point, you need to set up git, and pull the code down into the ~ec2-user home directory
#
git clone git@bitbucket.org:radofaletic/transforms;
cd ~/transforms;
