#!/bin/sh

sudo bash;

yum update;

reboot;

sudo bash;

yum install ftp git gcc-c++ libtool cmake libstdc++-static glibc-static emacs zlib-devel zlib-static libpng-devel libpng-static libjpeg-turbo-devel libjpeg-turbo-static libtiff-devel libtiff-static giflib-devel cairo-devel GraphicsMagick;

exit;

mkdir libraries;
cd libraries;

wget http://www.bzip.org/1.0.6/bzip2-1.0.6.tar.gz;
tar zxf bzip2-1.0.6.tar.gz; cd bzip2-1.0.6;
make; make install PREFIX=/home/ec2-user/libraries; cd ..;

wget https://excellmedia.dl.sourceforge.net/project/lcms/lcms/2.8/lcms2-2.8.tar.gz;
tar zxf lcms2-2.8.tar.gz; cd lcms2-2.8;
./configure --prefix=/home/ec2-user/libraries;
make; make install; cd ..;

wget http://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.1.tar.gz;
tar zxf jbigkit-2.1.tar.gz; cd jbigkit-2.1;
make; cp libjbig/*.h ../include; cp libjbig/*.a ../lib; cd ..;

wget https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-0.6.0.tar.gz;
tar zxf libwebp-0.6.0.tar.gz; cd libwebp-0.6.0;
./configure --prefix=/home/ec2-user/libraries;
make; make install; cd ..;

wget https://excellmedia.dl.sourceforge.net/project/wvware/libwmf/0.2.8.4/libwmf-0.2.8.4.tar.gz;
tar zxf libwmf-0.2.8.4.tar.gz; cd libwmf-0.2.8.4;
./configure --prefix=/home/ec2-user/libraries --disable-heavy --without-expat --with-xml;
make; make install; cd ..;

wget https://excellmedia.dl.sourceforge.net/project/freetype/freetype2/2.7.1/freetype-2.7.1.tar.gz;
tar zxf freetype-2.7.1.tar.gz; cd freetype-2.7.1;
CPPFLAGS=-I/home/ec2-user/libraries/include LDFLAGS=-L/home/ec2-user/libraries/lib ./configure --prefix=/home/ec2-user/libraries --enable-shared=no;
make; make install; cd ..;

wget http://tukaani.org/xz/xz-5.2.3.tar.gz;
tar zxf xz-5.2.3.tar.gz; cd xz-5.2.3;
./configure --prefix=/home/ec2-user/libraries;
make; make install; cd ..;

wget ftp://anonymous:anonymous@xmlsoft.org/libxml2/libxml2-2.9.4.tar.gz;
tar zxf libxml2-2.9.4.tar.gz; cd libxml2-2.9.4;
CPPFLAGS=-I/home/ec2-user/libraries/include LDFLAGS=-L/home/ec2-user/libraries/lib ./configure --prefix=/home/ec2-user/libraries;
make; make install; cd ..;

wget https://excellmedia.dl.sourceforge.net/project/graphicsmagick/graphicsmagick/1.3.25/GraphicsMagick-1.3.25.tar.gz;
tar zxf GraphicsMagick-1.3.25.tar.gz; cd GraphicsMagick-1.3.25;
CPPFLAGS=-I/home/ec2-user/libraries/include LDFLAGS=-L/home/ec2-user/libraries/lib ./configure --prefix=/home/ec2-user/libraries --with-quantum-depth=16 --with-x=no;
make; make install; cd ..;

cd ..;
