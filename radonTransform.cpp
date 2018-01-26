/*
 radonTransform.cpp
 
 A programme to create a radon transform from an image file, via rotating the input image and adding pixel values across each row
 
 Rado Faletič (rado.faletic@me.com), 26th January 2018
 */


#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <valarray>
#include <vector>
#ifdef DEBUG
#include <chrono>
#include <ctime>
#endif

#include <opencv2/core.hpp>
#include <opencv2/core/cuda.hpp>
#include <opencv2/core/ocl.hpp>
#include <opencv2/imgproc.hpp>
#ifdef USE_CUDA
#include <opencv2/cudaarithm.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/cudawarping.hpp>
#endif

#include "imageHelpers.hpp"
#include "radonTransform.hpp"


/* ==================================================
 generate radon transform
 ================================================== */
void radonTransform(const std::string& inputFilename,
                    std::string outputFilename,
                    const bool& normalise,
                    const bool& harmonisedScaling,
                    const bool& sinogram,
                    const bool& highQuality,
                    const bool& thumbnail,
                    const std::string& forceGPU)
{
    const unsigned int thumbnailSize = 240;
    
    const bool forceCUDA = (forceGPU == "CUDA");
    const bool forceOpenCL = (forceGPU == "OpenCL");
    const bool forceCPU = (forceGPU == "CPU");
    
    
    /* ==================================================
     read image file
     ================================================== */
    
#ifdef DEBUG
    std::cout << std::endl;
    std::cout << "reading input image: “" << inputFilename << "”" << std::endl;
#endif
    
    std::string imageFiletype = "PNG";
    std::valarray<unsigned short int> minOriginalPixelValue((unsigned short int)65535, 1);
    std::valarray<unsigned short int> maxOriginalPixelValue((unsigned short int)0, 1);
    
    cv::Mat* loadedImage = new cv::Mat;
    readImage(*loadedImage, inputFilename, imageFiletype, minOriginalPixelValue, maxOriginalPixelValue);
    
    if (loadedImage->empty()) {
#ifdef DEBUG
        std::cout << " *error*" << std::endl;
#endif
        std::cerr << "could not read the file “" << inputFilename << "”\a" << std::endl;
        std::exit(EXIT_FAILURE);
    }
    
    unsigned short int oCols = loadedImage->cols;
    unsigned short int oRows = loadedImage->rows;
    auto oType = loadedImage->type();
    
    if (harmonisedScaling) {
        minOriginalPixelValue.resize(loadedImage->channels(), minOriginalPixelValue.min());
        maxOriginalPixelValue.resize(loadedImage->channels(), maxOriginalPixelValue.max());
    }
#ifdef DEBUG
    std::cout << " · " << loadedImage->cols << "×" << loadedImage->rows << " " << imageFiletype << std::endl;
    std::cout << " · " << loadedImage->channels() << " colour" << ((loadedImage->channels() != 1) ? "s" : "") << std::endl;
    std::cout << " · colour range: ";
    if (!harmonisedScaling) {
        std::cout << "(";
        for (auto channel=0; channel<loadedImage->channels(); channel++) {
            if (channel) {
                std::cout << ", ";
            }
            std::cout << minOriginalPixelValue[channel] / 65535.0;
        }
        std::cout << ") – (";
        for (auto channel=0; channel<loadedImage->channels(); channel++) {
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
    
    
    /* ==================================================
     set up CUDA
     ================================================== */
#ifdef USE_CUDA
    bool useCUDA = (!forceOpenCL && !forceCPU);
#ifdef DEBUG
    std::cout << "CUDA is available…" << std::endl;
#endif
#else
    const bool useCUDA = false;
#endif
    
    
    /* ==================================================
     set up OpenCL
     ================================================== */
    bool useOpenCL = false;
    if (!useCUDA && cv::ocl::haveOpenCL()) {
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
                        if (forceOpenCL) {
                            useOpenCL = true;
#ifdef DEBUG
                            openclDevices[p].push_back(OCLdevice.name());
#endif
                        }
                        break;
                    case cv::ocl::Device::TYPE_GPU: case cv::ocl::Device::TYPE_DGPU: case cv::ocl::Device::TYPE_IGPU:
                        if (!forceCPU && ((OCLdevice.imageSupport() && OCLdevice.singleFPConfig() > 0 && OCLdevice.image2DMaxHeight() >= oRows && OCLdevice.image2DMaxWidth() >= oCols) || forceOpenCL)) {
                            useOpenCL = true;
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
        if (useOpenCL) {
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
                std::cout << "… but none of these platforms are suitable" << std::endl;
            } else {
                std::cout << " but there are no platforms… this is wierd" << std::endl;
            }
        }
#endif
    }
    
    
    /* ==================================================
     selecting the compute platform
     ================================================== */
    if (useCUDA) {
    } else if (useOpenCL) {
        cv::ocl::setUseOpenCL(true);
    } else {
        cv::ocl::setUseOpenCL(false);
#ifdef DEBUG
        std::cout << "Utilising CPU(s)" << std::endl;
#endif
    }
#ifdef DEBUG
    std::cout << std::endl;
#endif
    
    
    /* ==================================================
     getting ready
     ================================================== */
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
    cv::cuda::GpuMat* loadedImageCUDA;
    cv::UMat* loadedImageOpenCL;
    cv::Mat* loadedImageCPU;
    if (useCUDA) {
        loadedImageCUDA = new cv::cuda::GpuMat(*loadedImage);
    } else if (useOpenCL) {
        loadedImageOpenCL = new cv::UMat(loadedImage->getUMat(cv::ACCESS_READ));
    } else {
        loadedImageCPU = new cv::Mat(*loadedImage);
    }
    // stretch the image into a perfect square, and double the resolution if the high-quality option is enabled
    const unsigned int resolution = (highQuality) ? 2 * std::max(oCols, oRows) : std::max(oCols, oRows);
#ifdef DEBUG
    std::cout << " · setting resolution: " << resolution << std::endl;
#endif
    cv::cuda::GpuMat* imageCUDA;
    cv::UMat* imageOpenCL;
    cv::Mat* imageCPU;
    if (useCUDA) {
        imageCUDA = new cv::cuda::GpuMat(resolution, resolution, loadedImageCUDA->type(), 0.0);
    } else if (useOpenCL) {
        imageOpenCL = new cv::UMat(resolution, resolution, loadedImageOpenCL->type(), 0.0);
    } else {
        imageCPU = new cv::Mat(resolution, resolution, loadedImageCPU->type(), 0.0);
    }
    if (sinogram) {
        unsigned int fittedResolution = std::floor(std::sqrt(double(resolution * resolution) / 2.0));
        if ((resolution - fittedResolution) % 2) {
            fittedResolution -= 1;
        }
#ifdef DEBUG
        std::cout << " · fitted resolution: " << fittedResolution << std::endl;
#endif
        if (oCols != oRows || thumbnail || fittedResolution != resolution) {
            if (useCUDA) {
#ifdef USE_CUDA
                cv::cuda::GpuMat tmpImage(loadedImageCUDA->clone());
                loadedImageCUDA->create(fittedResolution, fittedResolution, tmpImage.type());
                if (thumbnailShrink || (fittedResolution < oCols && fittedResolution < oRows)) {
                    cv::cuda::resize(tmpImage, *loadedImageCUDA, loadedImageCUDA->size(), 0, 0, cv::INTER_AREA);
                } else {
                    cv::cuda::resize(tmpImage, *loadedImageCUDA, loadedImageCUDA->size(), 0, 0, cv::INTER_CUBIC);
                }
#endif
            } else if (useOpenCL) {
                cv::UMat tmpImage(loadedImageOpenCL->clone());
                loadedImageOpenCL->create(fittedResolution, fittedResolution, tmpImage.type());
                if (thumbnailShrink || (fittedResolution < oCols && fittedResolution < oRows)) {
                    cv::resize(tmpImage, *loadedImageOpenCL, loadedImageOpenCL->size(), 0, 0, cv::INTER_AREA);
                } else {
                    cv::resize(tmpImage, *loadedImageOpenCL, loadedImageOpenCL->size(), 0, 0, cv::INTER_CUBIC);
                }
            } else {
                cv::Mat tmpImage(loadedImageCPU->clone());
                loadedImageCPU->create(fittedResolution, fittedResolution, tmpImage.type());
                *loadedImageOpenCL = 0.0;
                if (thumbnailShrink || (fittedResolution < oCols && fittedResolution < oRows)) {
                    cv::resize(tmpImage, *loadedImageCPU, loadedImageCPU->size(), 0, 0, cv::INTER_AREA);
                } else {
                    cv::resize(tmpImage, *loadedImageCPU, loadedImageCPU->size(), 0, 0, cv::INTER_CUBIC);
                }
            }
        }
        const unsigned int padding = (resolution - fittedResolution) / 2;
        if (useCUDA) {
#ifdef USE_CUDA
            cv::cuda::copyMakeBorder(*loadedImageCUDA, *imageCUDA, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
#endif
        } else if (useOpenCL) {
            cv::copyMakeBorder(*loadedImageOpenCL, *imageOpenCL, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
        } else {
            cv::copyMakeBorder(*loadedImageCPU, *imageCPU, padding, padding, padding, padding, cv::BORDER_CONSTANT, 0.0);
        }
    } else if (oCols != oRows || thumbnail || highQuality) {
#ifdef DEBUG
        std::cout << " · resizing";
#endif
        if (thumbnailShrink) {
#ifdef DEBUG
            std::cout << " down";
#endif
            if (useCUDA) {
#ifdef USE_CUDA
                cv::cuda::resize(*loadedImageCUDA, *imageCUDA, imageCUDA->size(), 0, 0, cv::INTER_AREA);
#endif
            } else if (useOpenCL) {
                cv::resize(*loadedImageOpenCL, *imageOpenCL, imageOpenCL->size(), 0, 0, cv::INTER_AREA);
            } else {
                cv::resize(*loadedImageCPU, *imageCPU, imageCPU->size(), 0, 0, cv::INTER_AREA);
            }
        } else {
#ifdef DEBUG
            std::cout << " up";
#endif
            if (useCUDA) {
#ifdef USE_CUDA
                cv::cuda::resize(*loadedImageCUDA, *imageCUDA, imageCUDA->size(), 0, 0, cv::INTER_CUBIC);
#endif
            } else if (useOpenCL) {
                cv::resize(*loadedImageOpenCL, *imageOpenCL, imageOpenCL->size(), 0, 0, cv::INTER_CUBIC);
            } else {
                cv::resize(*loadedImageCPU, *imageCPU, imageCPU->size(), 0, 0, cv::INTER_CUBIC);
            }
        }
#ifdef DEBUG
        std::cout << std::endl;
#endif
    } else {
        if (useCUDA) {
            loadedImageCUDA->copyTo(*imageCUDA);
        } else if (useOpenCL) {
            loadedImageOpenCL->copyTo(*imageOpenCL);
        } else {
            loadedImageCPU->copyTo(*imageCPU);
        }
    }
    if (useCUDA) {
        delete loadedImageCUDA;
    } else if (useOpenCL) {
        delete loadedImageOpenCL;
    } else {
        delete loadedImageCPU;
    }
    delete loadedImage;
    
    
    /* ==================================================
     generate the sinogram values, angle-by-angle and row-by-row
     ================================================== */
    cv::Mat outputData(resolution, resolution, oType, 0.0);
#ifdef DEBUG
    std::cout << std::endl << "performing ray tracing";
    std::cout << std::endl;
    if (thumbnail) {
        std::cout << " · creating thumbnail: ";
    } else if (sinogram) {
        std::cout << " · creating sinogram: ";
    }
    std::cout << "  0%";
    std::cout.flush();
    unsigned short int percentage = 0;
#endif
    
    auto startTime = std::chrono::system_clock::now();
    if (useCUDA) { // CUDA processing
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                // add up all of the scalar colour values (for each channel) along each row of an image, using the integral image
                const double rotationAngle = double(180 * angle) / double(imageCUDA->cols);
                cv::cuda::GpuMat image(imageCUDA->rows, imageCUDA->cols, imageCUDA->type(), 0.0);
                cv::Mat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(float(imageCUDA->cols) / 2.0, double(imageCUDA->rows) / 2.0), rotationAngle, 1.0));
#ifdef USE_CUDA
                cv::cuda::warpAffine(*imageCUDA, image, rotationMatrix, cv::Size2d(imageCUDA->cols, imageCUDA->rows), cv::INTER_CUBIC, cv::BORDER_CONSTANT);
#endif
                if (false) { // unfortunately, cv::cuda::integral is currently only implemented for CV_8UC1 images, so we can’t use it on CV_32FC3 images
                    cv::cuda::GpuMat integralImageGPU(image.rows + 1, image.cols + 1, image.type(), 0.0);
#ifdef USE_CUDA
                    cv::cuda::integral(image, integralImageGPU);
#endif
                    cv::Mat integralImage(integralImageGPU.col(integralImageGPU.cols - 1));
                    switch (integralImage.channels()) {
                        case 4:
                            for (auto row=0; row<(integralImage.rows - 1); row++) {
                                outputData.at<cv::Vec4f>(row, angle) = integralImage.at<cv::Vec4f>(row + 1, 0) - integralImage.at<cv::Vec4f>(row, 0);
                            }
                            break;
                        case 3:
                            for (auto row=0; row<(integralImage.rows - 1); row++) {
                                outputData.at<cv::Vec3f>(row, angle) = integralImage.at<cv::Vec3f>(row + 1, 0) - integralImage.at<cv::Vec3f>(row, 0);
                            }
                            break;
                        case 2:
                            for (auto row=0; row<(integralImage.rows - 1); row++) {
                                outputData.at<cv::Vec2f>(row, angle) = integralImage.at<cv::Vec2f>(row + 1, 0) - integralImage.at<cv::Vec2f>(row, 0);
                            }
                            break;
                        case 1: default:
                            for (auto row=0; row<(integralImage.rows - 1); row++) {
                                outputData.at<float>(row, angle) = integralImage.at<float>(row + 1, 0) - integralImage.at<float>(row, 0);
                            }
                            break;
                    }
                } else { // revert to using the slower, and less parallel, cv::cuda::sum method
                    switch (image.channels()) {
                        case 4:
                            for (auto row=0; row<(image.rows - 1); row++) {
#ifdef USE_CUDA
                                outputData.at<cv::Vec4f>(row, angle) = cv::cuda::sum(image.row(row));
#endif
                            }
                            break;
                        case 3:
                            for (auto row=0; row<(image.rows - 1); row++) {
#ifdef USE_CUDA
                                const cv::Vec4f theSum = cv::cuda::sum(image.row(row));
                                outputData.at<cv::Vec3f>(row, angle) = { theSum[0], theSum[1], theSum[2] };
#endif
                            }
                            break;
                        case 2:
                            for (auto row=0; row<(image.rows - 1); row++) {
#ifdef USE_CUDA
                                const cv::Vec4f theSum = cv::cuda::sum(image.row(row));
                                outputData.at<cv::Vec2f>(row, angle) = { theSum[0], theSum[1] };
#endif
                            }
                            break;
                        case 1: default:
                            for (auto row=0; row<(image.rows - 1); row++) {
#ifdef USE_CUDA
                                outputData.at<float>(row, angle) = (float)cv::cuda::sum(image.row(row))[0];
#endif
                            }
                            break;
                    }
                }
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
        });
        delete imageCUDA;
    } else if (useOpenCL) { // OpenCL processing
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                // add up all of the scalar colour values (for each channel) along each row of an image, using the integral image
                const double rotationAngle = double(180 * angle) / double(imageOpenCL->cols);
                cv::UMat image(imageOpenCL->rows, imageOpenCL->cols, imageOpenCL->type(), 0.0);
                cv::Mat rotationMatrix((cv::getRotationMatrix2D(cv::Point2d(float(imageOpenCL->cols) / 2.0, double(imageOpenCL->rows) / 2.0), rotationAngle, 1.0)));
                cv::warpAffine(*imageOpenCL, image, rotationMatrix, cv::Size2d(imageOpenCL->cols, imageOpenCL->rows), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
                cv::UMat integralImageGPU(image.rows + 1, image.cols + 1, image.type(), 0.0);
                cv::integral(image, integralImageGPU, CV_32F);
                cv::Mat integralImage(integralImageGPU.col(integralImageGPU.cols - 1).getMat(cv::ACCESS_READ));
                switch (integralImage.channels()) {
                    case 4:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<cv::Vec4f>(row, angle) = integralImage.at<cv::Vec4f>(row + 1, 0) - integralImage.at<cv::Vec4f>(row, 0);
                        }
                        break;
                    case 3:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<cv::Vec3f>(row, angle) = integralImage.at<cv::Vec3f>(row + 1, 0) - integralImage.at<cv::Vec3f>(row, 0);
                        }
                        break;
                    case 2:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<cv::Vec2f>(row, angle) = integralImage.at<cv::Vec2f>(row + 1, 0) - integralImage.at<cv::Vec2f>(row, 0);
                        }
                        break;
                    case 1: default:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<float>(row, angle) = integralImage.at<float>(row + 1, 0) - integralImage.at<float>(row, 0);
                        }
                        break;
                }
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
        });
        delete imageOpenCL;
    } else { // CPU processing
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                // add up all of the scalar colour values (for each channel) along each row of an image, using the integral image
                const double rotationAngle = double(180 * angle) / double(imageCPU->cols);
                cv::Mat image(imageCPU->rows, imageCPU->cols, imageCPU->type(), 0.0);
                cv::Mat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(float(imageCPU->cols) / 2.0, double(imageCPU->rows) / 2.0), rotationAngle, 1.0));
                cv::warpAffine(*imageCPU, image, rotationMatrix, cv::Size2d(imageCPU->cols, imageCPU->rows), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
                cv::Mat integralImageCPU(image.rows + 1, image.cols + 1, image.type(), 0.0);
                cv::integral(image, integralImageCPU, CV_32F);
                cv::Mat integralImage(integralImageCPU.col(integralImageCPU.cols - 1));
                switch (integralImage.channels()) {
                    case 4:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<cv::Vec4f>(row, angle) = integralImage.at<cv::Vec4f>(row + 1, 0) - integralImage.at<cv::Vec4f>(row, 0);
                        }
                        break;
                    case 3:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<cv::Vec3f>(row, angle) = integralImage.at<cv::Vec3f>(row + 1, 0) - integralImage.at<cv::Vec3f>(row, 0);
                        }
                        break;
                    case 2:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<cv::Vec2f>(row, angle) = integralImage.at<cv::Vec2f>(row + 1, 0) - integralImage.at<cv::Vec2f>(row, 0);
                        }
                        break;
                    case 1: default:
                        for (auto row=0; row<(integralImage.rows - 1); row++) {
                            outputData.at<float>(row, angle) = integralImage.at<float>(row + 1, 0) - integralImage.at<float>(row, 0);
                        }
                        break;
                }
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
        });
        delete imageCPU;
    }
#ifdef DEBUG
    auto endTime = std::chrono::system_clock::now();
    std::cout << "\b\b\b\b100%… done" << std::endl << std::endl;
    std::cout << "time to compute Radon Transform: ";
    std::chrono::duration<float> elapsedTime = endTime - startTime;
    auto elapsedHours = std::chrono::duration_cast<std::chrono::hours>(elapsedTime).count();
    if (elapsedHours < 10) {
        std::cout << "0";
    }
    std::cout << elapsedHours << ":";
    auto elapsedMinutes = std::chrono::duration_cast<std::chrono::minutes>(elapsedTime).count() % 60;
    if (elapsedMinutes < 10) {
        std::cout << "0";
    }
    std::cout << elapsedMinutes << ":";
    auto elapsedSeconds = std::chrono::duration_cast<std::chrono::seconds>(elapsedTime).count() % 60;
    if (elapsedSeconds < 10) {
        std::cout << "0";
    }
    std::cout << elapsedSeconds << ".";
    if (elapsedSeconds < 1) {
        auto elapsedMicroseconds = std::chrono::duration_cast<std::chrono::microseconds>(elapsedTime).count() % 1000000;
        if (elapsedMicroseconds < 100000) {
            std::cout << "0";
            if (elapsedMicroseconds < 10000) {
                std::cout << "0";
                if (elapsedMicroseconds < 1000) {
                    std::cout << "0";
                    if (elapsedMicroseconds < 100) {
                        std::cout << "0";
                        if (elapsedMicroseconds < 10) {
                            std::cout << "0";
                        }
                    }
                }
            }
        }
        std::cout << elapsedMicroseconds;
    } else {
        auto elapsedMilliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(elapsedTime).count() % 1000;
        if (elapsedMilliseconds < 100) {
            std::cout << "0";
            if (elapsedMilliseconds < 10) {
                std::cout << "0";
            }
        }
        std::cout << elapsedMilliseconds;
    }
    std::cout << std::endl << std::endl;
#endif
    
    
    /* ==================================================
     normalise the output image
     ================================================== */
    if (normalise) {
        std::cout << "normalising the data…";
        std::cout.flush();
        // considering each column to represent a projection along the rows of a rotate square, normalise with the proportional length of the intersected segment of the square
        const float numericFloor = 1000.0 * std::numeric_limits<float>::epsilon();
#ifndef M_PI
        //const double M_PI = 3.14159265358979323846264338327950288;
        const float M_PI = 3.14159265358979323846;
#endif
        cv::Mat normalisation(outputData.rows, outputData.cols, outputData.type(), 1.0);
        for (auto angle=0; angle<normalisation.cols; angle++) {
            const double rotationAngle = double(180 * angle) / double(normalisation.cols);
            if (std::fmod(rotationAngle, 90.0) > numericFloor) {
                for (auto row=0; row<normalisation.rows; row++) {
                    const double rotationAngleRadians = std::fmod(rotationAngle, 90.0) * M_PI / 180.0; // the calculations are the same for every 90°
                    const double resolution = normalisation.rows;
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
                    switch (normalisation.channels()) {
                        case 4:
                            normalisation.at<cv::Vec4f>(row, angle) = { (float)normalisationFactor, (float)normalisationFactor, (float)normalisationFactor, (float)normalisationFactor };
                            break;
                        case 3:
                            normalisation.at<cv::Vec3f>(row, angle) = { (float)normalisationFactor, (float)normalisationFactor, (float)normalisationFactor };
                            break;
                        case 2:
                            normalisation.at<cv::Vec2f>(row, angle) = { (float)normalisationFactor, (float)normalisationFactor };
                            break;
                        case 1: default:
                            normalisation.at<float>(row, angle) = (float)normalisationFactor;
                            break;
                    }
                }
            } else {
                for (auto row=0; row<normalisation.rows; row++) {
                    switch (normalisation.channels()) {
                        case 4:
                            normalisation.at<cv::Vec4f>(row, angle) = { 1.0, 1.0, 1.0, 1.0 };
                            break;
                        case 3:
                            normalisation.at<cv::Vec3f>(row, angle) = { 1.0, 1.0, 1.0 };
                            break;
                        case 2:
                            normalisation.at<cv::Vec2f>(row, angle) = { 1.0, 1.0 };
                            break;
                        case 1: default:
                            normalisation.at<float>(row, angle) = 1.0;
                            break;
                    }
                }
            }
        }
        cv::Mat originalImage(outputData.clone());
        cv::multiply(originalImage, normalisation, outputData);
        std::cout << " done" << std::endl;
    }
    
    
    /* ==================================================
     resize output image back to original dimensions
     ================================================== */
    if (outputData.cols != oCols || outputData.rows != oRows) {
        cv::Mat tmpImage(outputData.clone());
        outputData.create(oRows, oCols, tmpImage.type());
        cv::resize(tmpImage, outputData, outputData.size(), 0, 0, cv::INTER_AREA);
    }
    
    
    /* ==================================================
     write image file
     ================================================== */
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
        } else if (outputData.channels() == 4 || imageFiletype == "JPEG" || imageFiletype == "JPG" || imageFiletype == "JBIG" || imageFiletype == "JP2" || imageFiletype == "JPC" || imageFiletype == "JNG" || imageFiletype == "MPEG" || imageFiletype == "MPG" || imageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else  {
            outputFilename += ".png";
        }
    }
#ifdef DEBUG
    std::cout << std::endl << "writing output image: “" << outputFilename << "”… ";
    std::cout.flush();
#endif
    writeImage(outputData, outputFilename, minOriginalPixelValue, maxOriginalPixelValue, harmonisedScaling);
#ifdef DEBUG
    std::cout << "done" << std::endl << std::endl;
#endif
}
