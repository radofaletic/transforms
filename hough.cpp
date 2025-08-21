/*
 hough.cpp
 
 Perform a customised multi-channel Hough Transform of any image.
 
 Rado Faletič (radofaletic@gmail.com), 22nd August 2018
 */

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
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

#include "imageHelpers.hpp"

void houghTransform(const std::string& = "./input.png", // input filename
                    std::string = "", // output filename
                    const bool& = true, // normalize each projection
                    const bool& = true, // use harmonised colour scaling
                    const bool& = false, // produce the full sinogram
                    const std::string& = "off" // force the type of compute unit to use
);

class args {
private:
    std::string var_;
    std::string val_;
public:
    args(const std::string& var = "", const std::string& val = "") : var_(var), val_(val) { };
    std::string var() const { return this->var_; };
    std::string& var() { return this->var_; };
    bool var(const std::string& cmp) const { return (this->var_ == cmp); };
    std::string val() const { return this->val_; };
    std::string& val() { return this->val_; };
    bool val(const std::string& cmp) const { return (this->val_ == cmp); };
};

std::vector<args> get_args(const int& argc, char* argv[])
{
    std::vector<args> output;
    for (auto i=0; i<argc - 1; i++) {
        std::string istring(argv[i+1]);
        if (istring.substr(0,2) == std::string("--")) {
            std::string::size_type f1 = istring.find("--") + 2;
            std::string::size_type f2 = istring.find("=");
            if (f2 == std::string::npos) {
                std::string iVar = istring.substr(f1);
                std::string iVal = "on";
                if (iVar.size() && iVal.size()) {
                    output.push_back(args(iVar, iVal));
                }
            } else if (f2 > f1) {
                std::string iVar = istring.substr(f1, f2 - f1);
                f2++;
                std::string iVal = istring.substr(f2, istring.size() - f2);
                if (iVar.size() && iVal.size()) {
                    output.push_back(args(iVar, iVal));
                }
            }
        } else {
            output.push_back(args("input", istring));
        }
    }
    return output;
}

unsigned short int hex2dec(std::string hex)
{
    unsigned short int dec;
    std::stringstream ss;
    ss << std::hex << hex;
    ss >> dec;
    return dec;
}





int main(int argc, char* argv[])
{
    std::vector<std::string> inputFilenames = { };
    std::string outputFilename = "";
    bool normalize = true;
    bool harmonisedScaling = true;
    bool sinogram = false;
    std::string forceGPU = "off";
    
    std::vector<args> fswitches = get_args(argc, argv);
    if (fswitches.size() == 0) {
        fswitches.resize(1);
        fswitches[0].var() = "help";
        fswitches[0].val() = "";
    }
    for (const auto& fswitch : fswitches) {
        if (fswitch.var("help")) {
            std::cout << std::endl;
            std::cout << "by Rado Faletič 2017–2018" << std::endl;
            std::cout << "usage: " << argv[0] << " file [options] " << std::endl << std::endl;
            std::cout << "below is a list of option flags:" << std::endl << std::endl;
            std::cout << "--input=<inputfile>" << std::endl << "\tthe input image file" << ((inputFilenames.size()) ? " (“" + inputFilenames[0] + "”)" : "") << std::endl;
            std::cout << "--output=<outputfile>" << std::endl << "\tthe output image file" << ((outputFilename.length()) ? " (“" + outputFilename + "”)" : "") << std::endl;
            std::cout << "--normalize=<on|off>" << std::endl << "\tnormalize the projections (“" << (!normalize ? "off" : "on") << "”)" << std::endl;
            std::cout << "--harmonisedscaling=<on|off>" << std::endl << "\tscale all colours by the same amounts (“" << (!harmonisedScaling ? "off" : "on") << "”)" << std::endl;
            std::cout << "--sinogram" << std::endl << "\tkeep the full width of projection data (“" << (sinogram ? "on" : "off") << "”), turns off “normalize”" << std::endl;
            std::cout << "--gpu=<cuda|opencl|cpu|off>" << std::endl << "\tforce the use of CUDA or OpenCL GPU directives (“" << forceGPU << "”)" << std::endl;
            std::cout << std::endl;
            return 1;
        } else if (fswitch.var("input") || fswitch.var("in") || fswitch.var("i")) {
            inputFilenames.push_back(fswitch.val());
        } else if (fswitch.var("output") || fswitch.var("out") || fswitch.var("o")) {
            outputFilename = fswitch.val();
        } else if (fswitch.var("normalise") || fswitch.var("normalize")) {
            std::string n = fswitch.val();
            normalize = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch.var("harmonise") || fswitch.var("harmonize") || fswitch.var("harmonised") || fswitch.var("harmonized") || fswitch.var("harmonisedscaling") || fswitch.var("harmonizedscaling") || fswitch.var("harmonisedScaling") || fswitch.var("harmonizedScaling")) {
            std::string n = fswitch.val();
            harmonisedScaling = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch.var("sinogram")) {
            std::string y = fswitch.val();
            sinogram = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch.var("gpu") || fswitch.var("GPU")) {
            std::string gpu = fswitch.val();
            if (gpu == "cuda" || gpu == "CUDA") {
                forceGPU = "CUDA";
            } else if (gpu == "ocl" || gpu == "OCL" || gpu == "opencl" || gpu == "OpenCL" || gpu == "OPENCL") {
                forceGPU = "OpenCL";
            } else if (gpu == "cpu" || gpu == "CPU") {
                forceGPU = "CPU";
            }
        } else {
            std::cout << "Unrecognised option ‘" << fswitch.var() << "’." << std::endl << " Use the --help option to learn more." << std::endl;
            throw; return 1;
        }
    }
    
    if (inputFilenames.size() > 1) {
        outputFilename = "";
    }
    if (sinogram) {
        normalize = false;
    }
    for (const auto& inputFilename : inputFilenames) {
        if (inputFilename.size()) {
            houghTransform(inputFilename, outputFilename, normalize, harmonisedScaling, sinogram, forceGPU);
        }
    }
    
    return 0;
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
    std::vector<int> devices;
    const computeType theComputeType = determineComputeType(forceComputeType, resolution, devices);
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

