/*
 imageHelpers.cpp
 
 Functions to assist with pre/post-processing image data.
 
 Rado Faletič (radofaletic@gmail.com), 17th December 2018
 */


#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <ctime>
#include <iostream>
#include <limits>
#include <string>
#include <valarray>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/core/ocl.hpp>
#include <opencv2/core/cuda.hpp>
#include <opencv2/imgproc.hpp>
#ifdef HAVE_CUDA
#include <opencv2/cudaarithm.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/cudawarping.hpp>
#endif
#include <Magick++.h>

#include "imageHelpers.hpp"





/*
 either set or determine the compute type, and return the value
 */
const computeType determineComputeType(const computeType& setComputeType, const unsigned int& resolution, std::vector<int>& devices)
{
    computeType theComputeType = computeType::CPU;
    
    if (cv::cuda::getCudaEnabledDeviceCount() > 0 && setComputeType == computeType::CUDA) {
#ifdef DEBUG
        const auto nDevices = cv::cuda::getCudaEnabledDeviceCount();
        if (nDevices > 0) {
            theComputeType = computeType::CUDA;
            std::cout << "Using " << nDevices << "× device" << ((nDevices > 1) ? "s" : "") << ":" << std::endl;
            for (auto i=0; i<nDevices; i++) {
                cv::cuda::printShortCudaDeviceInfo(i);
                devices.push_back(i);
            }
        }
#endif
    } else if (cv::ocl::haveOpenCL() && (setComputeType == computeType::OpenCL || setComputeType == computeType::unknown)) {
#ifdef DEBUG
        std::cout << "OpenCL is available…";
        std::vector<std::string> openclPlatforms;
        std::vector< std::vector<std::string> > openclDevices;
#endif
        std::vector<cv::ocl::PlatformInfo> PlI;
        cv::ocl::getPlatfomsInfo(PlI);
        for (auto p=0; p<PlI.size(); p++) {
#ifdef DEBUG
            openclPlatforms.push_back(PlI[p].vendor() + " " + PlI[p].version());
            openclDevices.push_back( { } );
#endif
            auto OCLdeviceNumber = PlI[p].deviceNumber();
            for (auto d=0; d<PlI[p].deviceNumber(); d++) {
                cv::ocl::Device OCLdevice;
                PlI[p].getDevice(OCLdevice, d);
                auto OCLtype = OCLdevice.type();
                switch (OCLdevice.type()) {
                        case cv::ocl::Device::TYPE_CPU: case cv::ocl::Device::TYPE_ACCELERATOR:
                        if (setComputeType == computeType::OpenCL) {
                            theComputeType = computeType::OpenCL;
#ifdef DEBUG
                            openclDevices[p].push_back(OCLdevice.name());
#endif
                        }
                        break;
                        case cv::ocl::Device::TYPE_GPU: case cv::ocl::Device::TYPE_DGPU: case cv::ocl::Device::TYPE_IGPU:
                        if (setComputeType != computeType::CPU && ((OCLdevice.imageSupport() && OCLdevice.singleFPConfig() > 0 && OCLdevice.image2DMaxHeight() >= resolution && OCLdevice.image2DMaxWidth() >= resolution) || setComputeType == computeType::OpenCL)) {
                            theComputeType = computeType::OpenCL;
#ifdef DEBUG
                            openclDevices[p].push_back(OCLdevice.name());
#endif
                        }
                        break;
                    default:
                        break;
                }
            }
        }
#ifdef DEBUG
        if (theComputeType == computeType::OpenCL) {
            std::cout << " using:" << std::endl;
            for (auto p=0; p<openclPlatforms.size(); p++) {
                std::cout << " · " << openclPlatforms[p] << std::endl;
                for (auto d=0; d<openclDevices[p].size(); d++) {
                    std::cout << "   - " << openclDevices[p][d] << std::endl;
                }
            }
        } else {
            if (openclPlatforms.size()) {
                std::cout << std::endl;
                for (auto p=0; p<openclPlatforms.size(); p++) {
                    std::cout << " · " << openclPlatforms[p] << std::endl;
                }
                std::cout << "… but none of these platforms are suitable." << std::endl;
            } else {
                std::cout << " but there are no platforms… this is wierd." << std::endl;
            }
        }
#endif
    }
    if (theComputeType == computeType::OpenCL) {
        cv::ocl::setUseOpenCL(true);
    } else {
        cv::ocl::setUseOpenCL(false);
    }
#ifdef DEBUG
    if (theComputeType == computeType::CPU) {
        std::cout << "Utilising CPU(s)." << std::endl;
    }
    std::cout << std::endl;
#endif
    
    return theComputeType;
}





/*
 using GraphicsMagick (Magick++):
 - read the image file
 - get the image type
 - find the maximum and minimum values in each colour channel
 - use alpha blending to flatten pixels with alpha transparency
 */
void readImage(cv::Mat& workingImage,
               const std::string& inputFilename,
               std::string& imageType,
               std::valarray<unsigned short int>& min,
               std::valarray<unsigned short int>& max)
{
#ifdef DEBUG
    std::cout << std::endl;
    std::cout << "reading input image: “" << inputFilename << "”" << std::endl;
#endif
    
    Magick::InitializeMagick(nullptr);
    Magick::Image image;
    image.quiet(false);
    image.read(inputFilename);
    imageType = image.magick();
    
    // convert to a useable linear colorspace
    switch (image.colorSpace()) {
            // convert these to straight RGB
        case Magick::UndefinedColorspace:
        case Magick::OHTAColorspace:
        case Magick::XYZColorspace:
        case Magick::YCCColorspace:
        case Magick::YIQColorspace:
        case Magick::YPbPrColorspace:
        case Magick::YUVColorspace:
        case Magick::sRGBColorspace:
        case Magick::HSLColorspace:
        case Magick::HWBColorspace:
        case Magick::LABColorspace:
        case Magick::CineonLogRGBColorspace:
        case Magick::Rec601YCbCrColorspace:
        case Magick::Rec709YCbCrColorspace:
            image.colorSpace(Magick::RGBColorspace);
            break;
            // convert these to grayscale
        case Magick::Rec601LumaColorspace:
        case Magick::Rec709LumaColorspace:
            image.colorSpace(Magick::GRAYColorspace);
            break;
            // leave these alone
        case Magick::RGBColorspace:
        case Magick::TransparentColorspace:
        case Magick::GRAYColorspace:
        case Magick::CMYKColorspace:
        default:
            break;
    }
    
    // get the number of colour channels and the matte/opacity
    unsigned short int nChannels = 1;
    bool matte = false;
    switch (image.type()) {
        case Magick::PaletteType:
        case Magick::TrueColorType:
            nChannels = 3;
            break;
        case Magick::PaletteMatteType:
        case Magick::TrueColorMatteType:
            nChannels = 3;
            matte = true;
            break;
        case Magick::BilevelType:
        case Magick::GrayscaleType:
            nChannels = 1;
            break;
        case Magick::GrayscaleMatteType:
            nChannels = 1;
            matte = true;
            break;
        case Magick::ColorSeparationType:
            nChannels = 4;
            break;
        case Magick::ColorSeparationMatteType:
            nChannels = 4;
            matte = true;
            break;
        default:
            break;
    }
    switch (image.orientation()) {
        case Magick::TopLeftOrientation:
            break;
        case Magick::TopRightOrientation:
            image.flop();
            break;
        case Magick::BottomRightOrientation:
            image.flip();
            image.flop();
            break;
        case Magick::BottomLeftOrientation:
            image.flip();
            break;
        case Magick::LeftTopOrientation:
            image.rotate(90);
            image.flip();
            break;
        case Magick::RightTopOrientation:
            image.rotate(90);
            break;
        case Magick::RightBottomOrientation:
            image.rotate(90);
            image.flop();
            break;
        case Magick::LeftBottomOrientation:
            image.rotate(270);
            break;
        case Magick::UndefinedOrientation: default:
            break;
    }
    
    // find the minimums and maximums in each colour channel, then flatten via alpha blending
    if (min.size() != nChannels) {
        min.resize(nChannels, MaxRGB);
    }
    if (max.size() != nChannels) {
        max.resize(nChannels, Magick::Quantum(0));
    }
    std::valarray<Magick::Quantum> backgroundColour(Magick::Quantum(0), nChannels);
    if (matte) {
        Magick::Color magickBackgroundColour = image.backgroundColor();
        for (auto channel=0; channel<nChannels; channel++) {
            switch (channel) {
                case 0:
                    backgroundColour[channel] = magickBackgroundColour.redQuantum();
                    break;
                case 1:
                    backgroundColour[channel] = magickBackgroundColour.greenQuantum();
                    break;
                case 2:
                    backgroundColour[channel] = magickBackgroundColour.blueQuantum();
                    break;
                case 3:
                    backgroundColour[channel] = magickBackgroundColour.alphaQuantum();
                    break;
            }
        }
    }
    image.modifyImage();
    const Magick::IndexPacket* imageIndexes = (matte && nChannels == 4) ? image.getConstIndexes() : nullptr;
    for (auto row=0; row<image.rows(); row++) {
        Magick::PixelPacket* rowPixels = image.getPixels(0, row, image.columns(), 1);
        for (auto column=0; column<image.columns(); column++) {
            Magick::Color pixelColour(*(rowPixels + column));
            for (auto channel=0; channel<nChannels; channel++) {
                bool transparent = false;
                Magick::Quantum colour;
                switch (channel) {
                    case 0:
                        colour = pixelColour.redQuantum();
                        break;
                    case 1:
                        colour = pixelColour.greenQuantum();
                        break;
                    case 2:
                        colour = pixelColour.blueQuantum();
                        break;
                    case 3:
                        colour = pixelColour.alphaQuantum();
                        break;
                }
                if (matte) {
                    // Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor
                    const Magick::Quantum opacityInt = (nChannels == 4) ? *(imageIndexes + row * image.columns() + column) : pixelColour.alphaQuantum();
                    if (opacityInt == TransparentOpacity) {
                        transparent = true;
                    } else {
                        const double opacity = double(opacityInt) / MaxRGBDouble;
                        colour = opacity * backgroundColour[channel] + (1.0 - opacity) * colour;
                    }
                }
                if (transparent) {
                    switch (channel) {
                        case 0:
                            pixelColour.redQuantum(backgroundColour[channel]);
                            break;
                        case 1:
                            pixelColour.greenQuantum(backgroundColour[channel]);
                            break;
                        case 2:
                            pixelColour.blueQuantum(backgroundColour[channel]);
                            break;
                        case 3:
                            pixelColour.alphaQuantum(backgroundColour[channel]);
                            break;
                    }
                } else {
                    min[channel] = std::min(min[channel], colour);
                    max[channel] = std::max(max[channel], colour);
                    switch (channel) {
                        case 0:
                            pixelColour.redQuantum(colour);
                            break;
                        case 1:
                            pixelColour.greenQuantum(colour);
                            break;
                        case 2:
                            pixelColour.blueQuantum(colour);
                            break;
                        case 3:
                            pixelColour.alphaQuantum(colour);
                            break;
                    }
                }
            }
            *(rowPixels + column) = pixelColour;
        }
    }
    image.syncPixels();
    
    switch (nChannels) {
        case 4:
            workingImage.create(image.rows(), image.columns(), CV_32FC4);
            break;
        case 3:
            workingImage.create(image.rows(), image.columns(), CV_32FC3);
            break;
        case 2:
            workingImage.create(image.rows(), image.columns(), CV_32FC2);
            break;
        default: case 1:
            workingImage.create(image.rows(), image.columns(), CV_32FC1);
            break;
    }
    
    for (auto row=0; row<image.rows(); row++) {
        const Magick::PixelPacket* rowPixels = image.getConstPixels(0, row, image.columns(), 1);
        for (auto column=0; column<image.columns(); column++) {
            const Magick::Color pixelColour(*(rowPixels + column));
            switch (nChannels) {
                case 4:
                    workingImage.at<cv::Vec4f>(row, column) = { (float)pixelColour.blueQuantum(), (float)pixelColour.greenQuantum(), (float)pixelColour.redQuantum(), (float)pixelColour.alphaQuantum() };
                    break;
                case 3:
                    workingImage.at<cv::Vec3f>(row, column) = { (float)pixelColour.blueQuantum(), (float)pixelColour.greenQuantum(), (float)pixelColour.redQuantum() };
                    break;
                default: case 1:
                    workingImage.at<float>(row, column) = (float)pixelColour.redQuantum();
                    break;
            }
        }
    }
    
    if (workingImage.empty()) {
#ifdef DEBUG
        std::cout << " *error*" << std::endl;
#endif
        std::cerr << "could not read the file “" << inputFilename << "”\a" << std::endl;
        std::exit(EXIT_FAILURE);
    }
}





/*
 write the image to file using GraphicsMagick (Magick++)
 - find the maxima and minima in each channel
 - determine the scaling and shifting values in order to recalibrate to OriginalPixelValue values
 - convert the cv::Mat pixel values to Magick::Image pixel values
 - set relevant metadata
 - write the image
 */
void writeImage(cv::Mat& image,
                const std::string& outputFilename,
                const std::valarray<unsigned short int>& minOriginalPixelValue,
                const std::valarray<unsigned short int>& maxOriginalPixelValue,
                const bool& harmonisedScaling)
{
#ifdef DEBUG
    std::cout << std::endl << "writing output image: “" << outputFilename << "”… ";
    std::cout.flush();
#endif
    const unsigned short int nChannels = image.channels();
    
    // find the min/max values for each channel in the output image
    std::valarray<double> minPixelValue(1.0, nChannels);
    std::valarray<double> maxPixelValue(0.0, nChannels);
    std::vector<cv::Mat>* imageChannel = new std::vector<cv::Mat>(nChannels);
    for (auto channel=0; channel<imageChannel->size(); channel++) {
        ((*imageChannel)[channel]).create(image.rows, image.cols, image.type());
    }
    cv::split(image, *imageChannel);
    for (auto channel=0; channel<nChannels; channel++) {
        cv::minMaxLoc((*imageChannel)[channel], &(minPixelValue[channel]), &(maxPixelValue[channel]));
        if (minOriginalPixelValue[channel] > 0 && minPixelValue[channel] == 0.0) {
            minPixelValue[channel] = maxPixelValue[channel];
            for (auto row=0; row<((*imageChannel)[channel]).rows; row++) {
                for (auto column=0; column<((*imageChannel)[channel]).cols; column++) {
                    double value = ((*imageChannel)[channel]).at<float>(row, column);
                    if (value > 0.0) {
                        minPixelValue[channel] = std::min(minPixelValue[channel], value);
                    }
                }
            }
        }
    }
    delete imageChannel;
    if (harmonisedScaling) {
        minPixelValue.resize(nChannels, minPixelValue.min());
        maxPixelValue.resize(nChannels, maxPixelValue.max());
    }
    
    // determine the linear algebra constants for each channel (i.e. outputImage = scale * image + shift)
    std::valarray<float> scale(1.0, nChannels);
    std::valarray<float> shift(0.0, nChannels);
    for (auto channel=0; channel<nChannels; channel++) {
        scale[channel] = (maxPixelValue[channel] != minPixelValue[channel]) ? ((double(maxOriginalPixelValue[channel]) - double(minOriginalPixelValue[channel])) / (maxPixelValue[channel] - minPixelValue[channel])) : 1.0;
        shift[channel] = double(minOriginalPixelValue[channel]) - scale[channel] * minPixelValue[channel];
    }
    
    // set up the GraphicsMagick output image, for writing to file
    Magick::InitializeMagick(nullptr);
    Magick::Image outputImage(Magick::Geometry(image.cols, image.rows), "black");
    switch (nChannels) {
        case 4:
            outputImage.colorSpace(Magick::CMYKColorspace);
            outputImage.type(Magick::ColorSeparationType);
            break;
        case 3:
            outputImage.colorSpace(Magick::RGBColorspace);
            outputImage.type(Magick::TrueColorType);
            break;
        case 1: default:
            outputImage.colorSpace(Magick::GRAYColorspace);
            outputImage.type(Magick::GrayscaleMatteType);
            break;
    }
    outputImage.quality(100);
    outputImage.modifyImage();
    
    // put the output data into the output image
    for (auto y=0; y<image.rows; y++) {
        Magick::PixelPacket* outputRowPixelCache = outputImage.getPixels(0, y, outputImage.columns(), 1);
        for (auto x=0; x<image.cols; x++) {
            Magick::Color pixelColour("black");
            if (nChannels == 4) {
                cv::Vec4d& colours = image.at<cv::Vec4d>(y, x);
                for (auto channel=0; channel<nChannels; channel++) {
                    float colour = scale[channel] * colours[channel] + shift[channel];
                    switch (channel) {
                        case 0:
                            pixelColour.blueQuantum(colour);
                            break;
                        case 1:
                            pixelColour.greenQuantum(colour);
                            break;
                        case 2:
                            pixelColour.redQuantum(colour);
                            break;
                        case 3:
                            pixelColour.alphaQuantum(colour);
                            break;
                        default:
                            break;
                    }
                }
            } else if (nChannels == 3) {
                cv::Vec3f& colours = image.at<cv::Vec3f>(y, x);
                for (auto channel=0; channel<nChannels; channel++) {
                    float colour = scale[channel] * colours[channel] + shift[channel];
                    switch (channel) {
                        case 0:
                            pixelColour.blueQuantum(colour);
                            break;
                        case 1:
                            pixelColour.greenQuantum(colour);
                            break;
                        case 2:
                            pixelColour.redQuantum(colour);
                            break;
                        default:
                            break;
                    }
                }
            } else {
                float colour = scale[0] * image.at<float>(y, x) + shift[0];
                pixelColour.redQuantum(colour);
                pixelColour.greenQuantum(colour);
                pixelColour.blueQuantum(colour);
            }
            *(outputRowPixelCache + x) = pixelColour;
        }
    }
    outputImage.syncPixels();
    
    // add meta-data
    std::time_t theTime = std::time(nullptr);
    char timeNow[20];
    std::strftime(timeNow, 20, "%F %T", std::gmtime(&theTime));
    
    char timeOffset[7];
    std::strftime(timeOffset, 7, "%z", std::gmtime(&theTime));
    if (timeOffset[1] == ':') {
        timeOffset[5] = timeOffset[3];
        timeOffset[4] = timeOffset[2];
        timeOffset[3] = timeOffset[1];
        timeOffset[2] = '0';
        timeOffset[1] = '0';
    } else if (timeOffset[2] == ':') {
        timeOffset[5] = timeOffset[4];
        timeOffset[4] = timeOffset[3];
        timeOffset[3] = timeOffset[2];
        timeOffset[2] = '0';
    }
    
    char yearNow[5];
    std::strftime(timeNow, 5, "%Y", std::gmtime(&theTime));
    std::string copyrightYearString = yearNow;
    copyrightYearString = "© " + copyrightYearString;
    
    outputImage.attribute("Software", std::string("TransForm"));
    outputImage.attribute("EXIF:Software", std::string("TransForm"));
    outputImage.attribute("EXIF:ImageWidth", std::to_string(outputImage.columns()));
    outputImage.attribute("EXIF:ImageLength", std::to_string(outputImage.rows()));
    outputImage.attribute("EXIF:Orientaton", std::string("0"));
    outputImage.attribute("EXIF:DateTime", timeNow);
    outputImage.attribute("EXIF:OffsetTime", timeOffset);
    outputImage.attribute("EXIF:DateTimeOriginal", timeNow);
    outputImage.attribute("EXIF:OffsetTimeOriginal", timeOffset);
    outputImage.attribute("EXIF:Copyright", copyrightYearString);
    
    // write the image to file
    outputImage.write(outputFilename);
    
#ifdef DEBUG
    std::cout << "done" << std::endl << std::endl;
#endif
}





/*
 reshapes an image into a perfect square
 */
void squarize(cv::OutputArray& image,
              const unsigned int& newSize,
              const unsigned int& padding)
{
    assert(!image.empty() && newSize);
    
    if (image.kind() == cv::_OutputArray::CUDA_GPU_MAT) {
        cv::cuda::GpuMat originalImage = image.getGpuMat();
        if (newSize != originalImage.rows || newSize != originalImage.cols) {
#ifdef DEBUG
            std::cout << "resizing";
#endif
            cv::cuda::GpuMat tmpImage(originalImage.clone());
            image.create(newSize, newSize, originalImage.type());
            originalImage = image.getGpuMat();
            if (newSize < std::max(tmpImage.rows, tmpImage.cols)) {
#ifdef DEBUG
                std::cout << " down to " << newSize << "×" << newSize;
#endif
#ifdef HAVE_CUDA
                cv::cuda::resize(tmpImage, originalImage, originalImage.size(), 0, 0, cv::INTER_AREA);
#endif
            } else {
#ifdef DEBUG
                std::cout << " up to " << newSize << "×" << newSize;
#endif
#ifdef HAVE_CUDA
                cv::cuda::resize(tmpImage, originalImage, originalImage.size(), 0, 0, cv::INTER_CUBIC);
#endif
            }
#ifdef DEBUG
            std::cout << std::endl;
#endif
            if (padding) {
#ifdef DEBUG
                std::cout << "padding " << padding << "+" << padding << "+" << padding << "+" << padding;
#endif
                originalImage = image.getGpuMat();
                cv::cuda::GpuMat tmpImage(originalImage.clone());
                image.create(originalImage.rows + padding + padding, originalImage.cols + padding + padding, originalImage.type());
                originalImage = image.getGpuMat();
#ifdef HAVE_CUDA
                cv::cuda::copyMakeBorder(tmpImage, originalImage, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
#endif
#ifdef DEBUG
                std::cout << std::endl;
#endif
            }
        }
    } else if (image.kind() == cv::_OutputArray::UMAT) {
        cv::UMat originalImage = image.getUMat();
        if (newSize != originalImage.rows || newSize != originalImage.cols) {
#ifdef DEBUG
            std::cout << "resizing";
#endif
            cv::UMat tmpImage(originalImage.clone());
            image.create(newSize, newSize, originalImage.type());
            originalImage = image.getUMat();
            if (newSize < std::max(tmpImage.rows, tmpImage.cols)) {
#ifdef DEBUG
                std::cout << " down to " << newSize << "×" << newSize;
#endif
                cv::resize(tmpImage, originalImage, originalImage.size(), 0, 0, cv::INTER_AREA);
            } else {
#ifdef DEBUG
                std::cout << " up to " << newSize << "×" << newSize;
#endif
                cv::resize(tmpImage, originalImage, originalImage.size(), 0, 0, cv::INTER_CUBIC);
            }
#ifdef DEBUG
            std::cout << std::endl;
#endif
        }
        if (padding) {
#ifdef DEBUG
            std::cout << "padding " << padding << "+" << padding << "+" << padding << "+" << padding;
#endif
            originalImage = image.getUMat();
            cv::UMat tmpImage(originalImage.clone());
            image.create(originalImage.rows + padding + padding, originalImage.cols + padding + padding, originalImage.type());
            originalImage = image.getUMat();
            cv::copyMakeBorder(tmpImage, originalImage, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
#ifdef DEBUG
            std::cout << std::endl;
#endif
        }
    } else {
        cv::Mat originalImage = image.getMat();
        if (newSize != originalImage.rows || newSize != originalImage.cols) {
#ifdef DEBUG
            std::cout << "resizing";
#endif
            cv::Mat tmpImage(originalImage.clone());
            image.create(newSize, newSize, originalImage.type());
            originalImage = image.getMat();
            if (newSize < std::max(tmpImage.rows, tmpImage.cols)) {
#ifdef DEBUG
                std::cout << " down to " << newSize << "×" << newSize;
#endif
                cv::resize(tmpImage, originalImage, originalImage.size(), 0, 0, cv::INTER_AREA);
            } else {
#ifdef DEBUG
                std::cout << " up to " << newSize << "×" << newSize;
#endif
                cv::resize(tmpImage, originalImage, originalImage.size(), 0, 0, cv::INTER_CUBIC);
#ifdef DEBUG
                std::cout << std::endl;
#endif
            }
        }
        if (padding) {
#ifdef DEBUG
            std::cout << "padding " << padding << "+" << padding << "+" << padding << "+" << padding;
#endif
            originalImage = image.getMat();
            cv::Mat tmpImage(originalImage.clone());
            image.create(originalImage.rows + padding + padding, originalImage.cols + padding + padding, originalImage.type());
            originalImage = image.getMat();
            cv::copyMakeBorder(tmpImage, originalImage, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
#ifdef DEBUG
            std::cout << std::endl;
#endif
        }
    }
}





/*
 creates a matrix to use as a mask, to account for rotation cutting
 */
cv::Mat rotationNormalizationMatrix(const unsigned int& rows,
                                    const unsigned int& cols,
                                    const int& type,
                                    const bool& inverse)
{
    const double numericFloor = 1000.0 * std::numeric_limits<float>::epsilon();
    cv::Mat normalization(rows, cols, type, 1.0);
    for (auto angle=0; angle<normalization.cols; angle++) {
        const double rotationAngle = double(180 * angle) / double(normalization.cols);
        if (std::fmod(rotationAngle, 90.0) > numericFloor) {
            for (auto row=0; row<normalization.rows; row++) {
                const double rotationAngleRadians = std::fmod(rotationAngle, 90.0) * CV_PI / 180.0; // the calculations are the same for every 90°
                const double yResolution = normalization.rows;
                const double sinAngle = std::sin(rotationAngleRadians);
                const double cosAngle = std::cos(rotationAngleRadians);
                const double tanAngle = std::tan(rotationAngleRadians);
                const double overhang = 0.5 * yResolution * (sinAngle + cosAngle - 1.0);
                const double right1 = overhang / cosAngle;
                const double left2 = yResolution - right1;
                const double left1 = overhang / sinAngle;
                const double right2 = yResolution - left1;
                const double rowD = row;
                double normalizationFactor = yResolution;
                if (rowD < left1) {
                    normalizationFactor -= (left1 - rowD) * tanAngle;
                } else if (rowD > left2) {
                    normalizationFactor -= (rowD - left2) / tanAngle;
                }
                if (rowD < right1) {
                    normalizationFactor -= (right1 - rowD) / tanAngle;
                } else if (rowD > right2) {
                    normalizationFactor -= (rowD - right2) * tanAngle;
                }
                normalizationFactor = (inverse) ? (normalizationFactor / yResolution) : (yResolution / normalizationFactor);
                switch (normalization.channels()) {
                    case 4:
                        normalization.at<cv::Vec4f>(row, angle) = { (float)normalizationFactor, (float)normalizationFactor, (float)normalizationFactor, (float)normalizationFactor };
                        break;
                    case 3:
                        normalization.at<cv::Vec3f>(row, angle) = { (float)normalizationFactor, (float)normalizationFactor, (float)normalizationFactor };
                        break;
                    case 2:
                        normalization.at<cv::Vec2f>(row, angle) = { (float)normalizationFactor, (float)normalizationFactor };
                        break;
                    case 1: default:
                        normalization.at<float>(row, angle) = (float)normalizationFactor;
                        break;
                }
            }
        } else {
            for (auto row=0; row<normalization.rows; row++) {
                switch (normalization.channels()) {
                    case 4:
                        normalization.at<cv::Vec4f>(row, angle) = { 1.0, 1.0, 1.0, 1.0 };
                        break;
                    case 3:
                        normalization.at<cv::Vec3f>(row, angle) = { 1.0, 1.0, 1.0 };
                        break;
                    case 2:
                        normalization.at<cv::Vec2f>(row, angle) = { 1.0, 1.0 };
                        break;
                    case 1: default:
                        normalization.at<float>(row, angle) = 1.0;
                        break;
                }
            }
        }
    }
    return normalization;
}





/*
 take the first proportion of rows and shift them to the end of the image, and optionally flip them horizontally
 */
void rowShift(cv::OutputArray& image,
              const double& proportion,
              const bool& flip)
{
    cv::Mat outputImage = image.getMat();
    cv::Mat inputImage(outputImage.clone());
    const unsigned int slice = std::ceil(proportion * inputImage.rows);
    for (auto y=0; y<inputImage.rows; y++) {
        auto shifter = y + slice;
        if (shifter >= outputImage.rows) {
            cv::Mat row = inputImage.row(y);
            if (flip) {
                cv::flip(row, inputImage.row(y), 1);
            }
            shifter = shifter % outputImage.rows;
            inputImage.row(y).copyTo(outputImage.row(shifter));
        } else {
            inputImage.row(y).copyTo(outputImage.row(shifter));
        }
    }
}





/*
 By considering each quarter of the image’s rows, squeeze the row by an amount according to the quadratic of the position from the quarter row.
 This function can be used to recify the skewing that is present in OpenCV’s FastHoughTransform function.
 y = a × x² + b × x
 */
void quadraticRowSqueeze(cv::OutputArray& image,
                         const double& a,
                         const double& b,
                         const double& c,
                         const double& aScale)
{
    cv::Mat outputImage = image.getMat();
    
    const unsigned int yQuarter = std::ceil(double(outputImage.rows) / 4.0);
    const unsigned int yHalf = std::ceil(double(outputImage.rows) / 2.0);
    const unsigned int yThreeQuarters = std::ceil(double(outputImage.rows) * 3.0 / 4.0);
    for (auto y=0; y<outputImage.rows; y++) {
        unsigned int yDistance = 0;
        if (0 < y && y <= yQuarter) {
            yDistance = y;
        } else if (yQuarter < y && y < yHalf) {
            yDistance = yHalf - y;
        } else if (yHalf < y && y < yThreeQuarters) {
            yDistance = y - yHalf;
        } else if (yThreeQuarters <= y && y < outputImage.rows - 1) {
            yDistance = outputImage.rows - 1 - y;
        }
        if (yDistance) {
            const double yScale = double(yDistance) / double(outputImage.rows);
            const double xScale = a * yScale * yScale + b * yScale + c;
            const unsigned int newCols = aScale * double(outputImage.cols) / (2.0 * xScale);
            const unsigned int newPadding = std::floor(double(outputImage.cols - newCols) / 2.0);
            cv::Mat tmpRow(1, newCols, outputImage.type());
            cv::resize(outputImage.row(y), tmpRow, tmpRow.size(), 0, 0, cv::INTER_AREA);
            outputImage.row(y) = 0.0;
            cv::copyMakeBorder(tmpRow, outputImage.row(y), 0, 0, newPadding, outputImage.cols - newCols - newPadding, cv::BORDER_CONSTANT, 0.0);
        }
    }
}
