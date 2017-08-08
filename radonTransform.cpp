/*
 radonTransform.cpp
 
 A programme to create a radon transform from an image file, via rotating the input image and adding pixel values across each row
 
 Rado Faletič (rado.faletic@me.com), 8th August 2017
 */

#include <algorithm>
#include <cmath>
#include <future>
#include <iostream>
#include <limits>
#include <mutex>
#include <string>
#include <valarray>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "imageHelpers.hpp"
#include "radonTransform.hpp"

#ifndef M_PI
#define M_PI 3.14159265358979323846264338327950288
#endif

#ifndef M_PI_2
#define M_PI_2 1.57079632679489661923132169163975144
#endif

const double numericFloor = 1000.0 * std::numeric_limits<double>::epsilon();

/*
 add up all of the scalar colour values (for each channel) along each row of an image
 */
void rayTrace(const Matrix* originalImage,
              const std::size_t angle,
              cv::Mat* outputData,
#ifdef DEBUG
              std::mutex* m,
              std::size_t* counter,
              unsigned short int* percentage,
#endif
              const bool& normalise = true,
              const unsigned int& fullWidthFittedResolution = 0)
{
    const double rotationAngle = double(180 * angle) / double(originalImage->cols);
    Matrix* image = new Matrix;
    image->create(originalImage->rows, originalImage->cols, originalImage->type());
    *image = 0.0;
    cv::Mat* rotationMatrix = new cv::Mat(cv::getRotationMatrix2D(cv::Point2d(double(originalImage->cols) / 2.0, double(originalImage->rows) / 2.0), rotationAngle, 1.0));
    cv::warpAffine(*originalImage, *image, *rotationMatrix, cv::Size2d(image->cols, image->rows), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
    delete rotationMatrix;
    
    if (normalise && std::fmod(rotationAngle, 90.0) > numericFloor) {
        const double rotationAngleRadians = std::fmod(rotationAngle, 90.0) * M_PI / 180.0; // the calculations are the same for every 90°
        const double resolution = image->rows;
        
        const double sinAngle = std::sin(rotationAngleRadians);
        const double cosAngle = std::cos(rotationAngleRadians);
        const double tanAngle = std::tan(rotationAngleRadians);
        
        if (fullWidthFittedResolution) {
            const double fittedResolution = fullWidthFittedResolution;
            const double rotatedResolution = fittedResolution * (sinAngle + cosAngle);
            const double top = std::floor(0.5 * (resolution - rotatedResolution));
            const double bottom = std::ceil(resolution - 0.5 * (resolution - rotatedResolution));
            const double left = 0.5 * (resolution - rotatedResolution) + (fittedResolution * cosAngle);
            const double right = 0.5 * (resolution - rotatedResolution) + (fittedResolution * sinAngle);
            switch (image->channels()) {
                case 4:
                    for (auto row=0; row<image->rows; row++) {
                        const double rowD = row;
                        double normalisationFactor = fittedResolution;
                        if (top <= rowD && rowD <= bottom) {
                            normalisationFactor = rotatedResolution;
                            if (rowD < left) {
                                normalisationFactor -= (left - rowD) * tanAngle;
                            } else if (rowD > left) {
                                normalisationFactor -= (rowD - left) / tanAngle;
                            }
                            if (rowD < right) {
                                normalisationFactor -= (right - rowD) / tanAngle;
                            } else if (rowD > right) {
                                normalisationFactor -= (rowD - right) * tanAngle;
                            }
                        }
                        if (normalisationFactor < 0.0) {
                            normalisationFactor = 1.0;
                        } else {
                            normalisationFactor = fittedResolution / normalisationFactor;
                            if (normalisationFactor > std::sqrt(fittedResolution)) {
                                normalisationFactor = 1.0;
                            }
                        }
                        outputData->at<cv::Vec4d>(row, angle) = normalisationFactor * cv::sum(image->row(row));
                    }
                    break;
                case 3:
                    for (auto row=0; row<image->rows; row++) {
                        const double rowD = row;
                        double normalisationFactor = fittedResolution;
                        if (top <= rowD && rowD <= bottom) {
                            normalisationFactor = rotatedResolution;
                            if (rowD < left) {
                                normalisationFactor -= (left - rowD) * tanAngle;
                            } else if (rowD > left) {
                                normalisationFactor -= (rowD - left) / tanAngle;
                            }
                            if (rowD < right) {
                                normalisationFactor -= (right - rowD) / tanAngle;
                            } else if (rowD > right) {
                                normalisationFactor -= (rowD - right) * tanAngle;
                            }
                        }
                        if (normalisationFactor < 0.0) {
                            normalisationFactor = 1.0;
                        } else {
                            normalisationFactor = fittedResolution / normalisationFactor;
                            if (normalisationFactor > std::sqrt(fittedResolution)) {
                                normalisationFactor = 1.0;
                            }
                        }
                        cv::Vec3d& pixel = outputData->at<cv::Vec3d>(row, angle);
                        cv::Scalar sum = normalisationFactor * cv::sum(image->row(row));
                        pixel = { sum[0], sum[1], sum[2] };
                    }
                    break;
                case 1: default:
                    for (auto row=0; row<image->rows; row++) {
                        const double rowD = row;
                        double normalisationFactor = fittedResolution;
                        if (top <= rowD && rowD <= bottom) {
                            normalisationFactor = rotatedResolution;
                            if (rowD < left) {
                                normalisationFactor -= (left - rowD) * tanAngle;
                            } else if (rowD > left) {
                                normalisationFactor -= (rowD - left) / tanAngle;
                            }
                            if (rowD < right) {
                                normalisationFactor -= (right - rowD) / tanAngle;
                            } else if (rowD > right) {
                                normalisationFactor -= (rowD - right) * tanAngle;
                            }
                        }
                        if (normalisationFactor < 0.0) {
                            normalisationFactor = 1.0;
                        } else {
                            normalisationFactor = fittedResolution / normalisationFactor;
                            if (normalisationFactor > std::sqrt(fittedResolution)) {
                                normalisationFactor = 1.0;
                            }
                        }
                        outputData->at<double>(row, angle) = normalisationFactor * cv::sum(image->row(row))[0];
                    }
                    break;
            }
        } else {
            const double overhang = 0.5 * resolution * (sinAngle + cosAngle - 1);
            const double right1 = overhang / cosAngle;
            const double left2 = resolution - right1;
            const double left1 = overhang / sinAngle;
            const double right2 = resolution - left1;
            switch (image->channels()) {
                case 4:
                    for (auto row=0; row<image->rows; row++) {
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
                        outputData->at<cv::Vec4d>(row, angle) = normalisationFactor * cv::sum(image->row(row));
                    }
                    break;
                case 3:
                    for (auto row=0; row<image->rows; row++) {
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
                        cv::Vec3d& pixel = outputData->at<cv::Vec3d>(row, angle);
                        cv::Scalar sum = normalisationFactor * cv::sum(image->row(row));
                        pixel = { sum[0], sum[1], sum[2] };
                    }
                    break;
                case 1: default:
                    for (auto row=0; row<image->rows; row++) {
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
                        outputData->at<double>(row, angle) = normalisationFactor * cv::sum(image->row(row))[0];
                    }
                    break;
            }
        }
    } else {
        switch (image->channels()) {
            case 4:
                for (auto row=0; row<image->rows; row++) {
                    outputData->at<cv::Vec4d>(row, angle) = cv::sum(image->row(row));
                }
                break;
            case 3:
                for (auto row=0; row<image->rows; row++) {
                    cv::Vec3d& pixel = outputData->at<cv::Vec3d>(row, angle);
                    cv::Scalar sum = cv::sum(image->row(row));
                    pixel = { sum[0], sum[1], sum[2] };
                }
                break;
            case 1: default:
                for (auto row=0; row<image->rows; row++) {
                    outputData->at<double>(row, angle) = cv::sum(image->row(row))[0];
                }
                break;
        }
    }
    delete image;
#ifdef DEBUG
    std::lock_guard<std::mutex> lck{*m};
    //m->lock();
    const unsigned short newPercentage = 100 * (double((*counter)++) / double(originalImage->cols));
    if (newPercentage > *percentage) {
        *percentage = newPercentage;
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
    //m->unlock();
#endif
}


/*
 generate radon transform
 */
void radonTransform(const std::string& inputFilename,
                    std::string outputFilename,
                    const bool& normalise,
                    const bool& harmonisedScaling,
                    const bool& fullWidth,
                    const bool& highQuality,
                    const bool& thumbnail)
{
    const unsigned int thumbnailSize = 240;
    
    
    /*
     read image file
     */
    
#ifdef DEBUG
    std::cout << std::endl << "reading input image: “" << inputFilename << "”" << std::endl;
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
    std::cout << std::endl;
#endif
    
    /*
     getting ready
     */
#ifdef DEBUG
    std::cout << std::endl << "setting up…";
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
    *image = 0;
    unsigned int fittedResolution = 0;
    if (fullWidth) {
        fittedResolution = std::floor(std::sqrt(double(resolution * resolution) / 2.0));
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
                _OCV::resize(*tmpImage, *originalLoadedImage, originalLoadedImage->size(), 0, 0, cv::INTER_AREA);
            } else {
                _OCV::resize(*tmpImage, *originalLoadedImage, originalLoadedImage->size(), 0, 0, cv::INTER_CUBIC);
            }
            delete tmpImage;
        }
        const unsigned int padding = (resolution - fittedResolution) / 2;
        _OCV::copyMakeBorder(*originalLoadedImage, *image, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
        
        //originalLoadedImage->copyTo((*image)(cv::Rect(padding, padding, originalLoadedImage->cols, originalLoadedImage->rows)));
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
            _OCV::resize(*originalLoadedImage, *image, image->size(), 0, 0, cv::INTER_AREA);
        } else {
#ifdef DEBUG
            std::cout << " up";
#endif
            _OCV::resize(*originalLoadedImage, *image, image->size(), 0, 0, cv::INTER_CUBIC);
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
#if defined _WIN32 || defined __MACH__
    const auto nCores = std::thread::hardware_concurrency() - 1;
#else
    const auto nCores = std::thread::hardware_concurrency();
#endif
#ifdef DEBUG
    std::cout << std::endl << "performing ray tracing";
    std::cout << " with " << nCores << " thread" << (nCores == 1 ? "" : "s");
    std::cout << std::endl;
    if (thumbnail) {
        std::cout << " · creating thumbnail: ";
    } else if (fullWidth && !normalise) {
        std::cout << " · full projection width & no normalisation: ";
    } else if (!normalise) {
        std::cout << " · no normalisation: ";
    } else if (fullWidth) {
        std::cout << " · full projection width: ";
    }
    std::cout << "  0%";
    std::cout.flush();
    std::mutex m;
    std::size_t counter = 0;
    unsigned short int percentage = 0;
#endif
    std::vector< std::future<void> > rayTracers(nCores);
    for (auto angle=0; angle<resolution; angle++) {
        auto threadKey = angle % nCores;
        if (angle >= nCores) {
            rayTracers[threadKey].get();
        }
        
        rayTracers[threadKey] = std::async(std::launch::async,
                                           rayTrace,
                                           image,
                                           angle,
                                           outputData,
#ifdef DEBUG
                                           &m,
                                           &counter,
                                           &percentage,
#endif
                                           normalise,
                                           fittedResolution);
    }
    for (auto&& rayTracer : rayTracers) {
        rayTracer.get();
    }
#ifdef DEBUG
    std::cout << "\b\b\b\b100%… done" << std::endl;
#endif
    
    /*
     write image file
     */
    if (!outputFilename.size()) {
        outputFilename = inputFilename;
        std::size_t periodPosition = outputFilename.rfind(".");
        if (periodPosition != std::string::npos && inputFilename.size() - 5 <= periodPosition) {
            outputFilename = inputFilename.substr(0, periodPosition);
        }
        outputFilename += ".radon";
        if (thumbnail) {
            outputFilename += ".thumbnail";
        }
        if (imageFiletype == "JPEG" || imageFiletype == "JPG" || imageFiletype == "JBIG" || imageFiletype == "JP2" || imageFiletype == "JPC" || imageFiletype == "JNG" || imageFiletype == "MPEG" || imageFiletype == "MPG" || imageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else {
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
    
    writeImage(outputData, outputFilename, oCols, oRows, minOriginalPixelValue, maxOriginalPixelValue, harmonisedScaling);
    delete outputData;
#ifdef DEBUG
    std::cout << "done" << std::endl << std::endl;
#endif
}
