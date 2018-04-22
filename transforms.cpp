/*
 transforms.cpp
 
 A series of functions to perform various image transforms
 
 Rado Faletič (rado.faletic@me.com), 22th April 2018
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
#include <opencv2/ximgproc.hpp>
#ifdef USE_CUDA
#include <opencv2/cudaarithm.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/cudawarping.hpp>
#endif

#include "imageHelpers.hpp"
#include "transforms.hpp"


#include <opencv2/imgcodecs.hpp>





/* ==================================================
 generate Fourier transform
 ================================================== */
void fourierTransform(const std::string& inputFilename,
                      std::string outputFilename,
                      const bool& normalize,
                      const bool& harmonisedScaling,
                      const bool& logScale,
                      const std::string& forceGPU)
{
    const computeType forceComputeType = (forceGPU == "CUDA") ? computeType::CUDA : ( (forceGPU == "OpenCL") ? computeType::OpenCL : ( (forceGPU == "CPU") ? computeType::CPU : computeType::unknown ) );
    
    /* ==================================================
     read image file
     ================================================== */
    
    std::string imageFiletype = "PNG";
    std::valarray<unsigned short int> minOriginalPixelValue((unsigned short int)65535, 1);
    std::valarray<unsigned short int> maxOriginalPixelValue((unsigned short int)0, 1);
    
    cv::Mat* loadedImage = new cv::Mat;
    readImage(*loadedImage, inputFilename, imageFiletype, minOriginalPixelValue, maxOriginalPixelValue);
    
    unsigned int oCols = loadedImage->cols;
    unsigned int oRows = loadedImage->rows;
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
     getting ready
     ================================================== */
#ifdef DEBUG
    std::cout << "setting up…" << std::endl;
#endif
    const unsigned int resolution = std::max(oCols, oRows);
    const computeType theComputeType = determineComputeType(forceComputeType, resolution);
    
    
    /* ==================================================
     generate the Fourier transform using the built-in OpenCV function, using basically the example from
     https://docs.opencv.org/3.4.1/d8/d01/tutorial_discrete_fourier_transform.html
     ================================================== */
    std::vector< cv::Mat >* outputs = new std::vector< cv::Mat >(loadedImage->channels());
    cv::Mat outputData;
#ifdef DEBUG
    std::cout << std::endl << "performing Fourier Transform";
    std::cout.flush();
    auto startTime = std::chrono::system_clock::now();
#endif
    if (theComputeType == computeType::CUDA) { // CUDA processing
        for (auto c=0; c<loadedImage->channels(); c++) {
            cv::cuda::GpuMat* originalChannel = new cv::cuda::GpuMat;
            cv::extractChannel(*loadedImage, *originalChannel, c);
            cv::cuda::GpuMat* paddedChannel = new cv::cuda::GpuMat;
            const unsigned int pRows = cv::getOptimalDFTSize(originalChannel->rows);
            const unsigned int pCols = cv::getOptimalDFTSize(originalChannel->cols);
#ifdef USE_CUDA
            cv::cuda::copyMakeBorder(*originalChannel, *paddedChannel, 0, pRows - originalChannel->rows, 0, pCols - originalChannel->cols, cv::BORDER_CONSTANT, 0.0);
#endif
            delete originalChannel;
            std::vector< cv::cuda::GpuMat > planes(2);
            planes[0] = *paddedChannel;
            planes[1] = cv::cuda::GpuMat(paddedChannel->size(), paddedChannel->depth());
            cv::cuda::GpuMat* complexChannel = new cv::cuda::GpuMat;
#ifdef USE_CUDA
            cv::cuda::merge(planes, *complexChannel);
#endif
            delete paddedChannel;
#ifdef USE_CUDA
            cv::cuda::dft(*complexChannel, *complexChannel);
            cv::cuda::split(*complexChannel, planes);
#endif
            cv::Mat output;
            if (normalize) {
                cv::magnitude(planes[0], planes[1], output);
            } else {
                output = cv::Mat(planes[0]);
            }
            if (logScale) {
                output += 1.0;
                cv::log(output, output);
            }
            (*outputs)[c] = output;
            const unsigned int cCols = output.cols / 2;
            const unsigned int cRows = output.rows / 2;
            cv::Mat q0(output, cv::Rect(0, 0, cCols, cRows));
            cv::Mat q1(output, cv::Rect(cCols, 0, cCols, cRows));
            cv::Mat q2(output, cv::Rect(0, cRows, cCols, cRows));
            cv::Mat q3(output, cv::Rect(cCols, cRows, cCols, cRows));
            cv::Mat tmp;
            q0.copyTo(tmp);
            q3.copyTo(q0);
            tmp.copyTo(q3);
            q1.copyTo(tmp);
            q2.copyTo(q1);
            tmp.copyTo(q2);
        }
    } else if (theComputeType == computeType::OpenCL) { // OpenCL processing
        for (auto c=0; c<loadedImage->channels(); c++) {
            cv::UMat* originalChannel = new cv::UMat;
            cv::extractChannel(*loadedImage, *originalChannel, c);
            cv::UMat* paddedChannel = new cv::UMat;
            const unsigned int pRows = cv::getOptimalDFTSize(originalChannel->rows);
            const unsigned int pCols = cv::getOptimalDFTSize(originalChannel->cols);
            cv::copyMakeBorder(*originalChannel, *paddedChannel, 0, pRows - originalChannel->rows, 0, pCols - originalChannel->cols, cv::BORDER_CONSTANT, 0.0);
            delete originalChannel;
            std::vector< cv::UMat > planes(2);
            planes[0] = *paddedChannel;
            planes[1] = cv::UMat::zeros(paddedChannel->size(), paddedChannel->depth());
            cv::UMat* complexChannel = new cv::UMat;
            cv::merge(planes, *complexChannel);
            delete paddedChannel;
            cv::dft(*complexChannel, *complexChannel);
            cv::split(*complexChannel, planes);
            cv::Mat output;
            if (normalize) {
                cv::magnitude(planes[0], planes[1], output);
            } else {
                output = planes[0].getMat(cv::ACCESS_RW).clone();
            }
            if (logScale) {
                output += 1.0;
                cv::log(output, output);
            }
            (*outputs)[c] = output;
            const unsigned int cCols = output.cols / 2;
            const unsigned int cRows = output.rows / 2;
            cv::Mat q0(output, cv::Rect(0, 0, cCols, cRows));
            cv::Mat q1(output, cv::Rect(cCols, 0, cCols, cRows));
            cv::Mat q2(output, cv::Rect(0, cRows, cCols, cRows));
            cv::Mat q3(output, cv::Rect(cCols, cRows, cCols, cRows));
            cv::Mat tmp;
            q0.copyTo(tmp);
            q3.copyTo(q0);
            tmp.copyTo(q3);
            q1.copyTo(tmp);
            q2.copyTo(q1);
            tmp.copyTo(q2);
        }
    } else { // CPU processing
        for (auto c=0; c<loadedImage->channels(); c++) {
            cv::Mat* originalChannel = new cv::Mat;
            cv::extractChannel(*loadedImage, *originalChannel, c);
            cv::Mat* paddedChannel = new cv::Mat;
            const unsigned int pRows = cv::getOptimalDFTSize(originalChannel->rows);
            const unsigned int pCols = cv::getOptimalDFTSize(originalChannel->cols);
            cv::copyMakeBorder(*originalChannel, *paddedChannel, 0, pRows - originalChannel->rows, 0, pCols - originalChannel->cols, cv::BORDER_CONSTANT, 0.0);
            delete originalChannel;
            std::vector< cv::Mat > planes(2);
            planes[0] = *paddedChannel;
            planes[1] = cv::Mat::zeros(paddedChannel->size(), paddedChannel->depth());
            cv::Mat* complexChannel = new cv::Mat;
            cv::merge(planes, *complexChannel);
            delete paddedChannel;
            cv::dft(*complexChannel, *complexChannel);
            cv::split(*complexChannel, planes);
            cv::Mat output;
            if (normalize) {
                cv::magnitude(planes[0], planes[1], output);
            } else {
                output = planes[0];
            }
            if (logScale) {
                output += 1.0;
                cv::log(output, output);
            }
            (*outputs)[c] = output;
            const unsigned int cCols = output.cols / 2;
            const unsigned int cRows = output.rows / 2;
            cv::Mat q0(output, cv::Rect(0, 0, cCols, cRows));
            cv::Mat q1(output, cv::Rect(cCols, 0, cCols, cRows));
            cv::Mat q2(output, cv::Rect(0, cRows, cCols, cRows));
            cv::Mat q3(output, cv::Rect(cCols, cRows, cCols, cRows));
            q0.copyTo(planes[1]);
            q3.copyTo(q0);
            (planes[1]).copyTo(q3);
            q1.copyTo(planes[1]);
            q2.copyTo(q1);
            (planes[1]).copyTo(q2);
        }
    }
    delete loadedImage;
    cv::merge(*outputs, outputData);
    delete outputs;
#ifdef DEBUG
    auto endTime = std::chrono::system_clock::now();
    std::cout << "… done" << std::endl << std::endl;
    std::cout << "time to compute Fourier Transform: ";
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
        outputFilename += ".fourier";
        if (!normalize) {
            outputFilename += "Real";
        }
        if (imageFiletype == "TIF" || imageFiletype == "TIFF" || imageFiletype == "BIGTIFF") {
            outputFilename += ".tiff";
        } else if (outputData.channels() == 4 || imageFiletype == "JPEG" || imageFiletype == "JPG" || imageFiletype == "JBIG" || imageFiletype == "JP2" || imageFiletype == "JPC" || imageFiletype == "JNG" || imageFiletype == "MPEG" || imageFiletype == "MPG" || imageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else  {
            outputFilename += ".png";
        }
    }
    writeImage(outputData, outputFilename, minOriginalPixelValue, maxOriginalPixelValue, harmonisedScaling);
}





/* ==================================================
 generate Hough transform
 ================================================== */
void houghTransform(const std::string& inputFilename,
                    std::string outputFilename,
                    const bool& normalize,
                    const bool& harmonisedScaling,
                    const bool& sinogram,
                    const std::string& forceGPU)
{
    const computeType forceComputeType = (forceGPU == "CUDA") ? computeType::CUDA : ( (forceGPU == "OpenCL") ? computeType::OpenCL : ( (forceGPU == "CPU") ? computeType::CPU : computeType::unknown ) );
    
    /* ==================================================
     read image file
     ================================================== */
    
    std::string imageFiletype = "PNG";
    std::valarray<unsigned short int> minOriginalPixelValue((unsigned short int)65535, 1);
    std::valarray<unsigned short int> maxOriginalPixelValue((unsigned short int)0, 1);
    
    cv::Mat* loadedImage = new cv::Mat;
    readImage(*loadedImage, inputFilename, imageFiletype, minOriginalPixelValue, maxOriginalPixelValue);
    
    unsigned int oCols = loadedImage->cols;
    unsigned int oRows = loadedImage->rows;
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
     getting ready
     ================================================== */
#ifdef DEBUG
    std::cout << "setting up…" << std::endl;
#endif
    const unsigned int resolution = std::max(oCols, oRows);
    const computeType theComputeType = determineComputeType(forceComputeType, resolution);
    cv::cuda::GpuMat* imageCUDA;
    cv::UMat* imageOpenCL;
    cv::Mat* imageCPU;
    switch (theComputeType) {
        case computeType::CUDA:
            imageCUDA = new cv::cuda::GpuMat(*loadedImage);
            break;
        case computeType::OpenCL:
            imageOpenCL = new cv::UMat(loadedImage->getUMat(cv::ACCESS_READ));
            break;
        case computeType::CPU: default:
            imageCPU = new cv::Mat(*loadedImage);
            break;
    }
    delete loadedImage;
    // stretch the image into a perfect square
    switch (theComputeType) {
        case computeType::CUDA:
            squarize(*imageCUDA, resolution, 0);
            break;
        case computeType::OpenCL:
            squarize(*imageOpenCL, resolution, 0);
            break;
        case computeType::CPU: default:
            squarize(*imageCPU, resolution, 0);
            break;
    }
    
    /* ==================================================
     generate the Hough transform using the built-in OpenCV function
     ================================================== */
    cv::Mat outputData(resolution, resolution, oType, 0.0);
    
#ifdef DEBUG
    std::cout << std::endl << "performing Hough Transform";
    std::cout.flush();
    auto startTime = std::chrono::system_clock::now();
#endif
    
    if (theComputeType == computeType::CUDA) { // CUDA processing
        cv::ximgproc::FastHoughTransform(*imageCUDA, outputData, outputData.depth(), cv::ximgproc::ARO_315_135, cv::ximgproc::FHT_ADD, cv::ximgproc::HDO_DESKEW);
        delete imageCUDA;
    } else if (theComputeType == computeType::OpenCL) { // OpenCL processing
        cv::ximgproc::FastHoughTransform(*imageOpenCL, outputData, outputData.depth(), cv::ximgproc::ARO_315_135, cv::ximgproc::FHT_ADD, cv::ximgproc::HDO_DESKEW);
        delete imageOpenCL;
    } else { // CPU processing
        cv::ximgproc::FastHoughTransform(*imageCPU, outputData, outputData.depth(), cv::ximgproc::ARO_315_135, cv::ximgproc::FHT_ADD, cv::ximgproc::HDO_DESKEW);
        delete imageCPU;
    }
    rowShift(outputData, 0.25, true);
    quadraticRowSqueeze(outputData, 16.0 * (std::sqrt(2.0) - 1.0), 0.0, 1.0, 2.0);
    if (true) {
        cv::Mat tmpImage(outputData);
        outputData.create(tmpImage.rows, tmpImage.cols, tmpImage.type());
        cv::rotate(tmpImage, outputData, cv::ROTATE_90_COUNTERCLOCKWISE);
        if (!sinogram) {
            tmpImage = outputData(cv::Rect(0, (unsigned int) (0.25 * outputData.rows), outputData.cols, (unsigned int) (0.5 * outputData.rows))).clone();
            outputData.create(tmpImage.rows, tmpImage.rows, tmpImage.type());
            cv::resize(tmpImage, outputData, outputData.size(), 0, 0, cv::INTER_AREA);
        }
    }
    
#ifdef DEBUG
    auto endTime = std::chrono::system_clock::now();
    std::cout << "… done" << std::endl << std::endl;
    std::cout << "time to compute Hough Transform: ";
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
     normalize the output image
     ================================================== */
    if (normalize && !sinogram) {
#ifdef DEBUG
        std::cout << "normalizing the data…";
        std::cout.flush();
#endif
        // considering each column to represent a projection along the rows of a rotate square, normalize with the proportional length of the intersected segment of the square
        cv::Mat normalization = rotationNormalizationMatrix(outputData.rows, outputData.cols, outputData.type());
        cv::Mat originalImage(outputData.clone());
        cv::multiply(originalImage, normalization, outputData);
#ifdef DEBUG
        std::cout << " done" << std::endl;
#endif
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
        outputFilename += ".hough";
        if (sinogram) {
            outputFilename += "Sinogram";
        }
        if (imageFiletype == "TIF" || imageFiletype == "TIFF" || imageFiletype == "BIGTIFF") {
            outputFilename += ".tiff";
        } else if (outputData.channels() == 4 || imageFiletype == "JPEG" || imageFiletype == "JPG" || imageFiletype == "JBIG" || imageFiletype == "JP2" || imageFiletype == "JPC" || imageFiletype == "JNG" || imageFiletype == "MPEG" || imageFiletype == "MPG" || imageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else  {
            outputFilename += ".png";
        }
    }
    writeImage(outputData, outputFilename, minOriginalPixelValue, maxOriginalPixelValue, harmonisedScaling);
}





/* ==================================================
 generate Radon transform
 ================================================== */
void radonTransform(const std::string& inputFilename,
                    std::string outputFilename,
                    const bool& normalize,
                    const bool& harmonisedScaling,
                    const bool& sinogram,
                    const bool& thumbnail,
                    const std::string& forceGPU)
{
    const unsigned int thumbnailSize = 240;
    
    const computeType forceComputeType = (forceGPU == "CUDA") ? computeType::CUDA : ( (forceGPU == "OpenCL") ? computeType::OpenCL : ( (forceGPU == "CPU") ? computeType::CPU : computeType::unknown ) );
    
    /* ==================================================
     read image file
     ================================================== */
    
    std::string imageFiletype = "PNG";
    std::valarray<unsigned short int> minOriginalPixelValue((unsigned short int)65535, 1);
    std::valarray<unsigned short int> maxOriginalPixelValue((unsigned short int)0, 1);
    
    cv::Mat* loadedImage = new cv::Mat;
    readImage(*loadedImage, inputFilename, imageFiletype, minOriginalPixelValue, maxOriginalPixelValue);
    
    unsigned int oCols = loadedImage->cols;
    unsigned int oRows = loadedImage->rows;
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
     getting ready
     ================================================== */
#ifdef DEBUG
    std::cout << "setting up…";
    if (thumbnail) {
        std::cout << " thumbnail";
    }
    std::cout << std::endl;
#endif
    if (thumbnail && thumbnailSize < std::max(oCols, oRows)) {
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
    const unsigned int iResolution = (sinogram) ? std::floor(0.5 * std::max(oCols, oRows)) : std::max(oCols, oRows);
    const unsigned int padding = (sinogram) ? std::ceil(0.25 * std::max(oCols, oRows)) : 0;
    const computeType theComputeType = determineComputeType(forceComputeType, std::max(iResolution + padding + padding, std::max(oCols, oRows)));
    cv::cuda::GpuMat* imageCUDA;
    cv::UMat* imageOpenCL;
    cv::Mat* imageCPU;
    switch (theComputeType) {
        case computeType::CUDA:
            imageCUDA = new cv::cuda::GpuMat(*loadedImage);
            break;
        case computeType::OpenCL:
            imageOpenCL = new cv::UMat(loadedImage->getUMat(cv::ACCESS_READ));
            break;
        case computeType::CPU: default:
            imageCPU = new cv::Mat(*loadedImage);
            break;
    }
    delete loadedImage;
    // stretch the image into a perfect square, and add padding if we are producing the full sinogram
    switch (theComputeType) {
        case computeType::CUDA:
            squarize(*imageCUDA, iResolution, padding);
            break;
        case computeType::OpenCL:
            squarize(*imageOpenCL, iResolution, padding);
            break;
        case computeType::CPU: default:
            squarize(*imageCPU, iResolution, padding);
            break;
    }
    
    
    /* ==================================================
     generate the sinogram values, angle-by-angle and row-by-row
     ================================================== */
    const unsigned int resolution = iResolution + padding + padding;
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
    auto startTime = std::chrono::system_clock::now();
#endif
    
    if (theComputeType == computeType::CUDA) { // CUDA processing
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                // add up all of the scalar colour values (for each channel) along each row of an image, using the integral image
                const double rotationAngle = double(180 * angle) / double(resolution);
                cv::cuda::GpuMat image(resolution, resolution, imageCUDA->type(), 0.0);
                cv::Mat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(float(resolution) / 2.0, double(resolution) / 2.0), rotationAngle, 1.0));
#ifdef USE_CUDA
                cv::cuda::warpAffine(*imageCUDA, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_CUBIC, cv::BORDER_CONSTANT);
#endif
                if (false) { // unfortunately, cv::cuda::integral is currently only implemented for CV_8UC1 images, so we can’t use it on CV_32FC3 images
                    cv::cuda::GpuMat integralImageGPU(resolution + 1, resolution + 1, image.type(), 0.0);
#ifdef USE_CUDA
                    cv::cuda::integral(image, integralImageGPU);
#endif
                    cv::Mat integralImage(integralImageGPU.col(resolution - 1));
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
                            for (auto row=0; row<(resolution - 1); row++) {
#ifdef USE_CUDA
                                outputData.at<cv::Vec4f>(row, angle) = cv::cuda::sum(image.row(row));
#endif
                            }
                            break;
                        case 3:
                            for (auto row=0; row<(resolution - 1); row++) {
#ifdef USE_CUDA
                                const cv::Vec4f theSum = cv::cuda::sum(image.row(row));
                                outputData.at<cv::Vec3f>(row, angle) = { theSum[0], theSum[1], theSum[2] };
#endif
                            }
                            break;
                        case 2:
                            for (auto row=0; row<(resolution - 1); row++) {
#ifdef USE_CUDA
                                const cv::Vec4f theSum = cv::cuda::sum(image.row(row));
                                outputData.at<cv::Vec2f>(row, angle) = { theSum[0], theSum[1] };
#endif
                            }
                            break;
                        case 1: default:
                            for (auto row=0; row<(resolution - 1); row++) {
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
    } else if (theComputeType == computeType::OpenCL) { // OpenCL processing
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                // add up all of the scalar colour values (for each channel) along each row of an image, using the integral image
                const double rotationAngle = double(180 * angle) / double(resolution);
                cv::UMat image(resolution, resolution, imageOpenCL->type(), 0.0);
                cv::Mat rotationMatrix((cv::getRotationMatrix2D(cv::Point2d(float(resolution) / 2.0, double(resolution) / 2.0), rotationAngle, 1.0)));
                cv::warpAffine(*imageOpenCL, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
                cv::UMat integralImageGPU(resolution + 1, resolution + 1, image.type(), 0.0);
                cv::integral(image, integralImageGPU, CV_32F);
                cv::Mat integralImage(integralImageGPU.col(resolution - 1).getMat(cv::ACCESS_READ));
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
                const double rotationAngle = double(180 * angle) / double(resolution);
                cv::Mat image(resolution, resolution, imageCPU->type(), 0.0);
                cv::Mat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(float(resolution) / 2.0, double(resolution) / 2.0), rotationAngle, 1.0));
                cv::warpAffine(*imageCPU, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
                cv::Mat integralImageCPU(resolution + 1, resolution + 1, image.type(), 0.0);
                cv::integral(image, integralImageCPU, CV_32F);
                cv::Mat integralImage(integralImageCPU.col(resolution - 1));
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
    std::cout << "\b\b\b\b100%";
    std::cout << "… done" << std::endl << std::endl;
    std::cout << "time to compute ";
    if (sinogram) {
        std::cout << "sinogram";
    } else {
        std::cout << "Rado Transform";
    }
    std::cout << ": ";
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
     normalize the output image
     ================================================== */
    if (normalize && !sinogram) {
#ifdef DEBUG
        std::cout << "normalizing the data…";
        std::cout.flush();
#endif
        // considering each column to represent a projection along the rows of a rotate square, normalize with the proportional length of the intersected segment of the square
        cv::Mat normalization = rotationNormalizationMatrix(outputData.rows, outputData.cols, outputData.type());
        cv::Mat originalImage(outputData.clone());
        cv::multiply(originalImage, normalization, outputData);
#ifdef DEBUG
        std::cout << " done" << std::endl;
#endif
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
        outputFilename += ".radon";
        if (sinogram) {
            outputFilename += "Sinogram";
        }
        if (thumbnail) {
            outputFilename += ".thumbnail";
        }
        if (imageFiletype == "TIF" || imageFiletype == "TIFF" || imageFiletype == "BIGTIFF") {
            outputFilename += ".tiff";
        } else if (outputData.channels() == 4 || imageFiletype == "JPEG" || imageFiletype == "JPG" || imageFiletype == "JBIG" || imageFiletype == "JP2" || imageFiletype == "JPC" || imageFiletype == "JNG" || imageFiletype == "MPEG" || imageFiletype == "MPG" || imageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else  {
            outputFilename += ".png";
        }
    }
    writeImage(outputData, outputFilename, minOriginalPixelValue, maxOriginalPixelValue, harmonisedScaling);
}
