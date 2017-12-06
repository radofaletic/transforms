/*
 radonTransform.cpp
 
 A programme to create a radon transform from an image file, via rotating the input image and adding pixel values across each row
 
 Rado Faletič (rado.faletic@me.com), 6th December 2017
 */


#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <valarray>
#include <vector>
#ifdef DEBUG
#include <thread>
#endif

#include <opencv2/core.hpp>
#include <opencv2/core/ocl.hpp>
#include <opencv2/imgproc.hpp>
#ifdef USE_CUDA
#include <opencv2/core/cuda.hpp>
#include <opencv2/cudaarithm.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/cudawarping.hpp>
#endif

#include "imageHelpers.hpp"
#include "opencv.hpp"
#include "radonTransform.hpp"


/*
 add up all of the scalar colour values (for each channel) along each row of an image
 */
void rayTrace(const Matrix* originalImage,
              const std::size_t angle,
              cv::Mat* outputData)
{
    const double rotationAngle = double(180 * angle) / double(originalImage->cols);
    Matrix* image = new Matrix;
    image->create(originalImage->rows, originalImage->cols, originalImage->type());
#ifdef USE_CUDA
    cv::Mat* rotationMatrix = new cv::Mat(cv::getRotationMatrix2D(cv::Point2d(double(originalImage->cols) / 2.0, double(originalImage->rows) / 2.0), rotationAngle, 1.0));
    cv::cuda::warpAffine(*originalImage, *image, *rotationMatrix, cv::Size2d(image->cols, image->rows), cv::INTER_CUBIC, cv::BORDER_CONSTANT);
    delete rotationMatrix;
#else
    *image = 0.0;
    Matrix* rotationMatrix = new Matrix((cv::getRotationMatrix2D(cv::Point2d(double(originalImage->cols) / 2.0, double(originalImage->rows) / 2.0), rotationAngle, 1.0)).getUMat(cv::ACCESS_READ));
    cv::warpAffine(*originalImage, *image, *rotationMatrix, cv::Size2d(image->cols, image->rows), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
    delete rotationMatrix;
#endif
    switch (image->channels()) {
        case 4:
            for (auto row=0; row<image->rows; row++) {
#ifdef USE_CUDA
                outputData->at<cv::Vec4d>(row, angle) = cv::cuda::sum(image->row(row));
#else
                outputData->at<cv::Vec4d>(row, angle) = cv::sum(image->row(row));
#endif
            }
            break;
        case 3:
            for (auto row=0; row<image->rows; row++) {
                cv::Vec3d& pixel = outputData->at<cv::Vec3d>(row, angle);
#ifdef USE_CUDA
                cv::Scalar sum = cv::cuda::sum(image->row(row));
#else
                cv::Scalar sum = cv::sum(image->row(row));
#endif
                pixel = { sum[0], sum[1], sum[2] };
            }
            break;
        case 1: default:
            for (auto row=0; row<image->rows; row++) {
#ifdef USE_CUDA
                outputData->at<double>(row, angle) = cv::cuda::sum(image->row(row))[0];
#else
                outputData->at<double>(row, angle) = cv::sum(image->row(row))[0];
#endif
            }
            break;
    }
    delete image;
}


/*
 considering each column to represent a projection along the rows of a rotate square, normalise with the proportional length of the intersected segment of the square
 */
void rotatedSquareNormalise(cv::Mat* image)
{
    //
    const double numericFloor = 1000.0 * std::numeric_limits<double>::epsilon();
#ifndef M_PI
    const double M_PI = 3.14159265358979323846264338327950288;
#endif
    cv::Mat* normalisation = new cv::Mat;
    normalisation->create(image->rows, image->cols, image->type());
    *normalisation = 1.0;
    for (auto angle=0; angle<normalisation->cols; angle++) {
        const double rotationAngle = double(180 * angle) / double(normalisation->cols);
        if (std::fmod(rotationAngle, 90.0) > numericFloor) {
            for (auto row=0; row<normalisation->rows; row++) {
                const double rotationAngleRadians = std::fmod(rotationAngle, 90.0) * M_PI / 180.0; // the calculations are the same for every 90°
                const double resolution = normalisation->rows;
                const double sinAngle = std::sin(rotationAngleRadians);
                const double cosAngle = std::cos(rotationAngleRadians);
                const double tanAngle = std::tan(rotationAngleRadians);
                const double overhang = 0.5 * resolution * (sinAngle + cosAngle - 1.0);
                const double right1 = overhang / cosAngle;
                const double left2 = resolution - right1;
                const double left1 = overhang / sinAngle;
                const double right2 = resolution - left1;
                const double rowD = row;
                double normalisationFactor = resolution;
                if (rowD < left1) {
                    normalisationFactor -= (left1 - rowD) * tanAngle;
                } else if (rowD > left2) {
                    normalisationFactor -= (rowD - left2) / tanAngle;
                }
                if (rowD < right1) {
                    normalisationFactor -= (right1 - rowD) / tanAngle;
                } else if (rowD > right2) {
                    normalisationFactor -= (rowD - right2) * tanAngle;
                }
                normalisationFactor = resolution / normalisationFactor;
                switch (normalisation->channels()) {
                    case 4:
                        normalisation->at<cv::Vec4d>(row, angle) = { normalisationFactor, normalisationFactor, normalisationFactor, normalisationFactor };
                        break;
                    case 3:
                        normalisation->at<cv::Vec3d>(row, angle) = { normalisationFactor, normalisationFactor, normalisationFactor };
                        break;
                    case 2:
                        normalisation->at<cv::Vec3d>(row, angle) = { normalisationFactor, normalisationFactor };
                        break;
                    case 1: default:
                        normalisation->at<double>(row, angle) = normalisationFactor;
                        break;
                }
            }
        } else {
            for (auto row=0; row<normalisation->rows; row++) {
                switch (normalisation->channels()) {
                    case 4:
                        normalisation->at<cv::Vec4d>(row, angle) = { 1.0, 1.0, 1.0, 1.0 };
                        break;
                    case 3:
                        normalisation->at<cv::Vec3d>(row, angle) = { 1.0, 1.0, 1.0 };
                        break;
                    case 2:
                        normalisation->at<cv::Vec3d>(row, angle) = { 1.0, 1.0 };
                        break;
                    case 1: default:
                        normalisation->at<double>(row, angle) = 1.0;
                        break;
                }
            }
        }
    }
    cv::Mat* originalImage = new cv::Mat(image->clone());
    cv::multiply(*originalImage, *normalisation, *image);
    delete originalImage;
    delete normalisation;
}


/*
 generate radon transform
 */
void radonTransform(const std::string& inputFilename,
                    std::string outputFilename,
                    const bool& normalise,
                    const bool& harmonisedScaling,
                    const bool& sinogram,
                    const bool& highQuality,
                    const bool& thumbnail)
{
    const unsigned int thumbnailSize = 240;
    
    
    /*
     set up OpenCL (or not)
     */
    
    if (cv::ocl::haveOpenCL()) {
#ifdef USE_OPENCL
        cv::ocl::setUseOpenCL(true);
#else
        cv::ocl::setUseOpenCL(false);
#endif
#ifdef DEBUG
        std::cout << "OpenCL is available…";
        if (cv::ocl::useOpenCL()) {
            std::cout << " using:" << std::endl;
            std::vector<cv::ocl::PlatformInfo> PlI;
            cv::ocl::getPlatfomsInfo(PlI);
            for (auto p=0; p<PlI.size(); p++) {
                std::cout << " · " << PlI[p].vendor() << " " << PlI[p].version() << " with:" << std::endl;
                auto OCLdeviceNumber = PlI[p].deviceNumber();
                for (auto d=0; d<PlI[p].deviceNumber(); d++) {
                    cv::ocl::Device OCLdevice;
                    PlI[p].getDevice(OCLdevice, d);
                    auto OCLtype = OCLdevice.type();
                    std::cout << "   " << (d + 1) << ". ";
                    switch (OCLdevice.type()) {
                        case cv::ocl::Device::TYPE_GPU:
                            std::cout << "(GPU) ";
                            break;
                        case cv::ocl::Device::TYPE_CPU:
                            std::cout << "(CPU) ";
                            break;
                        case cv::ocl::Device::TYPE_ACCELERATOR:
                            std::cout << "(accelerator) ";
                            break;
                        default:
                            std::cout << "(unknown type) ";
                            break;
                    }
                    std::cout << OCLdevice.name() << std::endl;
                }
            }
        } else {
            std::cout << " not using" << std::endl;
        }
        std::cout << std::endl;
    } else {
        std::cout << "OpenCL is not available" << std::endl << std::endl;
#endif
    }
    
    
    /*
     read image file
     */
    
#ifdef DEBUG
    std::cout << "reading input image: “" << inputFilename << "”" << std::endl;
#endif
    
    Matrix* originalLoadedImage = new Matrix;
    std::string imageFiletype = "PNG";
    std::valarray<unsigned short int> minOriginalPixelValue(65535, 1);
    std::valarray<unsigned short int> maxOriginalPixelValue((unsigned short int)0, 1);
    
    readImage(originalLoadedImage, inputFilename, imageFiletype, minOriginalPixelValue, maxOriginalPixelValue);
    
    if (originalLoadedImage->empty()) {
#ifdef DEBUG
        std::cout << " *error*" << std::endl;
#endif
        std::cerr << "could not read the file “" << inputFilename << "”\a" << std::endl;
        std::exit(EXIT_FAILURE);
    }
    
    unsigned short int oCols = originalLoadedImage->cols;
    unsigned short int oRows = originalLoadedImage->rows;
    
    if (harmonisedScaling) {
        minOriginalPixelValue.resize(originalLoadedImage->channels(), minOriginalPixelValue.min());
        maxOriginalPixelValue.resize(originalLoadedImage->channels(), maxOriginalPixelValue.max());
    }
#ifdef DEBUG
    std::cout << " · " << originalLoadedImage->cols << "×" << originalLoadedImage->rows << " " << imageFiletype << std::endl;
    std::cout << " · " << originalLoadedImage->channels() << " colour" << ((originalLoadedImage->channels() != 1) ? "s" : "") << std::endl;
    std::cout << " · colour range: ";
    if (!harmonisedScaling) {
        std::cout << "(";
        for (auto channel=0; channel<originalLoadedImage->channels(); channel++) {
            if (channel) {
                std::cout << ", ";
            }
            std::cout << minOriginalPixelValue[channel] / 65535.0;
        }
        std::cout << ") – (";
        for (auto channel=0; channel<originalLoadedImage->channels(); channel++) {
            if (channel) {
                std::cout << ", ";
            }
            std::cout << maxOriginalPixelValue[channel] / 65535.0;
        }
        std::cout << ")";
    } else {
        std::cout << "(" << minOriginalPixelValue[0] / 65535.0 << " – " << maxOriginalPixelValue[0] / 65535.0 << ") (harmonised scaling)";
    }
    std::cout << std::endl << std::endl;
#endif
    
    
    /*
     getting ready
     */
#ifdef DEBUG
    std::cout << "setting up…";
    if (thumbnail) {
        std::cout << " thumbnail";
    }
    if (highQuality) {
        std::cout << " with high-quality option";
    }
    std::cout << std::endl;
#endif
    bool thumbnailShrink = false;
    if (thumbnail && thumbnailSize < std::max(oCols, oRows)) {
        thumbnailShrink = (highQuality && std::max(oCols, oRows) <= 2 * thumbnailSize) ? false : true;
        if (oRows == oCols) {
            oCols = thumbnailSize;
            oRows = thumbnailSize;
        } else if (oRows > oCols) {
            oCols = std::ceil(double(thumbnailSize * oCols) / double(oRows));
            oRows = thumbnailSize;
        } else {
            oRows = std::ceil(double(thumbnailSize * oRows) / double(oCols));
            oCols = thumbnailSize;
        }
    }
    
    // stretch the image into a perfect square, and double the resolution if the high-quality option is enabled
    const unsigned int resolution = (highQuality) ? 2 * std::max(oCols, oRows) : std::max(oCols, oRows);
#ifdef DEBUG
    std::cout << " · setting resolution: " << resolution << std::endl;
#endif
    Matrix* image = new Matrix;
    image->create(resolution, resolution, originalLoadedImage->type());
#ifndef USE_CUDA
    *image = 0.0;
#endif
    if (sinogram) {
        unsigned int fittedResolution = std::floor(std::sqrt(double(resolution * resolution) / 2.0));
        if ((resolution - fittedResolution) % 2) {
            fittedResolution -= 1;
        }
#ifdef DEBUG
        std::cout << " · fitted resolution: " << fittedResolution;
#endif
        if (oCols != oRows || thumbnail || fittedResolution != resolution) {
            Matrix* tmpImage = new Matrix(originalLoadedImage->clone());
            originalLoadedImage->create(fittedResolution, fittedResolution, tmpImage->type());
            if (thumbnailShrink || (fittedResolution < oCols && fittedResolution < oRows)) {
#ifdef USE_CUDA
                cv::cuda::resize(*tmpImage, *originalLoadedImage, originalLoadedImage->size(), 0, 0, cv::INTER_AREA);
#else
                cv::resize(*tmpImage, *originalLoadedImage, originalLoadedImage->size(), 0, 0, cv::INTER_AREA);
#endif
            } else {
#ifdef USE_CUDA
                cv::cuda::resize(*tmpImage, *originalLoadedImage, originalLoadedImage->size(), 0, 0, cv::INTER_CUBIC);
#else
                cv::resize(*tmpImage, *originalLoadedImage, originalLoadedImage->size(), 0, 0, cv::INTER_CUBIC);
#endif
            }
            delete tmpImage;
        }
        const unsigned int padding = (resolution - fittedResolution) / 2;
#ifdef USE_CUDA
        cv::cuda::copyMakeBorder(*originalLoadedImage, *image, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
#else
        cv::copyMakeBorder(*originalLoadedImage, *image, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
#endif
#ifdef DEBUG
        std::cout << std::endl;
#endif
    } else if (oCols != oRows || thumbnail || highQuality) {
#ifdef DEBUG
        std::cout << " · resizing";
#endif
        if (thumbnailShrink) {
#ifdef DEBUG
            std::cout << " down";
#endif
#ifdef USE_CUDA
            cv::cuda::resize(*originalLoadedImage, *image, image->size(), 0, 0, cv::INTER_AREA);
#else
            cv::resize(*originalLoadedImage, *image, image->size(), 0, 0, cv::INTER_AREA);
#endif
        } else {
#ifdef DEBUG
            std::cout << " up";
#endif
#ifdef USE_CUDA
            cv::cuda::resize(*originalLoadedImage, *image, image->size(), 0, 0, cv::INTER_CUBIC);
#else
            cv::resize(*originalLoadedImage, *image, image->size(), 0, 0, cv::INTER_CUBIC);
#endif
        }
#ifdef DEBUG
        std::cout << std::endl;
#endif
    } else {
        originalLoadedImage->copyTo(*image);
    }
    delete originalLoadedImage;
    
    cv::Mat* outputData = new cv::Mat;
    switch (image->channels()) {
        case 4:
            outputData->create(resolution, resolution, CV_64FC4);
            break;
        case 3:
            outputData->create(resolution, resolution, CV_64FC3);
            break;
        case 1: default:
            outputData->create(resolution, resolution, CV_64FC1);
            break;
    }
    *outputData = 0.0;
    
    /*
     generate the sinogram values, angle-by-angle and row-by-row
     */
#ifdef DEBUG
    std::cout << std::endl << "performing ray tracing";
    std::cout << " (utilising " << std::thread::hardware_concurrency() << " compute core" << (std::thread::hardware_concurrency() == 1 ? "" : "s") << ")";
    std::cout << std::endl;
    if (thumbnail) {
        std::cout << " · creating thumbnail: ";
    } else if (sinogram) {
        std::cout << " · full sinogram width: ";
    }
    std::cout << "  0%";
    std::cout.flush();
    unsigned short int percentage = 0;
#endif
    for (auto angle=0; angle<resolution; angle++) {
        rayTrace(image, angle, outputData);
#ifdef DEBUG
        const unsigned short newPercentage = 100 * (double(angle) / double(resolution));
        if (newPercentage > percentage) {
            percentage = newPercentage;
            std::cout << "\b\b\b\b";
            if (newPercentage < 100) {
                std::cout << " ";
                if (newPercentage < 10) {
                    std::cout << " ";
                }
            }
            std::cout << newPercentage << "%";
            std::cout.flush();
        }
#endif
    }
#ifdef DEBUG
    std::cout << "\b\b\b\b100%… done" << std::endl;
#endif
    
    
    /*
     normalise the output image
     */
    if (normalise) {
        std::cout << "normalising the data…";
        std::cout.flush();
        rotatedSquareNormalise(outputData);
        std::cout << " done" << std::endl;
    }
    
    
    /*
     write image file
     */
    if (!outputFilename.length()) {
        outputFilename = inputFilename;
        std::size_t periodPosition = outputFilename.rfind(".");
        if (periodPosition != std::string::npos && inputFilename.size() - 5 <= periodPosition) {
            outputFilename = inputFilename.substr(0, periodPosition);
        }
        if (sinogram) {
            outputFilename += ".sinogram";
        } else {
            outputFilename += ".radon";
        }
        if (thumbnail) {
            outputFilename += ".thumbnail";
        }
        if (highQuality) {
            outputFilename += ".hq";
        }
        if (imageFiletype == "TIF" || imageFiletype == "TIFF" || imageFiletype == "BIGTIFF") {
            outputFilename += ".tiff";
        } else if (outputData->channels() == 4 || imageFiletype == "JPEG" || imageFiletype == "JPG" || imageFiletype == "JBIG" || imageFiletype == "JP2" || imageFiletype == "JPC" || imageFiletype == "JNG" || imageFiletype == "MPEG" || imageFiletype == "MPG" || imageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else  {
            outputFilename += ".png";
        }
    }
    
#ifdef DEBUG
    std::cout << std::endl << "writing output image: “" << outputFilename << "”… ";
    std::cout.flush();
#endif
    
    // resize output image back to original dimensions
    if (outputData->cols != oCols || outputData->rows != oRows) {
        cv::Mat* tmpImage = new cv::Mat(outputData->clone());
        outputData->create(oRows, oCols, tmpImage->type());
        cv::resize(*tmpImage, *outputData, outputData->size(), 0, 0, cv::INTER_AREA);
        delete tmpImage;
    }
    
    writeImage(outputData, outputFilename, minOriginalPixelValue, maxOriginalPixelValue, harmonisedScaling);
    delete outputData;
#ifdef DEBUG
    std::cout << "done" << std::endl << std::endl;
#endif
}
