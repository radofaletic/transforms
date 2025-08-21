/*
 backprojection.cpp
 
 Perform a customised multi-channel back-projection of any image.
 
 Rado Faletič (radofaletic@gmail.com), 17th December 2018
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
#ifdef HAVE_CUDA
#include <opencv2/cudaarithm.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/cudawarping.hpp>
#endif

#include "imageHelpers.hpp"

void backProjection(const std::string& = "./input.png", // input filename
                    std::string = "", // output filename
                    const bool& = false, // denormalize the image prior to back-projection
                    const bool& = true, // use harmonised colour scaling
                    const bool& = false, // produce full back-projection
                    const bool& = true, // produce filtered back-projection
                    const bool& = false, // use full complex output of the filter
                    const bool& = false, // create a quick thumbnail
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





int main(int argc, char* argv[])
{
    std::vector<std::string> inputFilenames = { };
    std::string outputFilename = "";
    bool denormalize = false;
    bool harmonisedScaling = true;
    bool full = false;
    bool filtered = true;
    bool complex = false;
    bool thumbnail = false;
    std::string forceGPU = "CPU";
    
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
            std::cout << "--denormalize=<on|off>" << std::endl << "\tdenormalize the image prior to back-projection (“" << (denormalize ? "on" : "off") << "”)" << std::endl;
            std::cout << "--harmonisedscaling=<on|off>" << std::endl << "\tscale all colours by the same amounts (“" << (!harmonisedScaling ? "off" : "on") << "”)" << std::endl;
            std::cout << "--full" << std::endl << "\tkeep the full width of back-projection data (“" << (full ? "on" : "off") << "”)" << std::endl;
            std::cout << "--filtered" << std::endl << "\tuse the filtered back-projection (“" << (filtered ? "on" : "off") << "”)" << std::endl;
            std::cout << "--complex" << std::endl << "\tuse the magnitude of the complex output of the filtered back-projection (“" << (complex ? "on" : "off") << "”)" << std::endl;
            std::cout << "--thumbnail" << std::endl << "\tcreate a quick thumbnail (“" << (thumbnail ? "on" : "off") << "”)" << std::endl;
            std::cout << "--gpu=<cuda|opencl|cpu|off>" << std::endl << "\tforce the use of CUDA or OpenCL GPU directives (“" << forceGPU << "”)" << std::endl;
            std::cout << std::endl;
            return 1;
        } else if (fswitch.var("input") || fswitch.var("in") || fswitch.var("i")) {
            inputFilenames.push_back(fswitch.val());
        } else if (fswitch.var("output") || fswitch.var("out") || fswitch.var("o")) {
            outputFilename = fswitch.val();
        } else if (fswitch.var("denormalise") || fswitch.var("denormalize") || fswitch.var("normalise") || fswitch.var("normalize")) {
            std::string n = fswitch.val();
            denormalize = (n == "yes" || n == "YES" || n == "y" || n == "Y" || n == "1" || n == "true" || n == "TRUE" || n == "on" || n == "ON") ? true : false;
        } else if (fswitch.var("harmonise") || fswitch.var("harmonize") || fswitch.var("harmonised") || fswitch.var("harmonized") || fswitch.var("harmonisedscaling") || fswitch.var("harmonizedscaling") || fswitch.var("harmonisedScaling") || fswitch.var("harmonizedScaling")) {
            std::string n = fswitch.val();
            harmonisedScaling = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch.var("full")) {
            std::string y = fswitch.val();
            full = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch.var("filtered") || fswitch.var("filter") || fswitch.var("fourier")) {
            std::string y = fswitch.val();
            filtered = (y == "no" || y == "NO" || y == "n" || y == "N" || y == "0" || y == "false" || y == "FALSE" || y == "off" || y == "OFF") ? false : true;
        } else if (fswitch.var("complex")) {
            std::string y = fswitch.val();
            complex = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch.var("thumbnail") || fswitch.var("thumb-nail") || fswitch.var("thumb")) {
            std::string y = fswitch.val();
            thumbnail = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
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
    if (complex) {
        filtered = true;
    }
    for (const auto& inputFilename : inputFilenames) {
        if (inputFilename.size()) {
            backProjection(inputFilename, outputFilename, denormalize, harmonisedScaling, full, filtered, complex, thumbnail, forceGPU);
        }
    }
    
    return 0;
}





/* ==================================================
 generate back-projection
 ================================================== */
void backProjection(const std::string& inputFilename,
                    std::string outputFilename,
                    const bool& denormalize,
                    const bool& harmonisedScaling,
                    const bool& full,
                    const bool& filtered,
                    const bool& complex,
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
    const unsigned int iResolution = (full) ? std::floor(std::sqrt(0.5) * std::max(oCols, oRows)) : std::max(oCols, oRows);
    const unsigned int padding = (full) ? std::ceil(0.5 * (1.0 - std::sqrt(0.5)) * std::max(oCols, oRows)) : 0;
    std::vector<int> devices;
    const computeType theComputeType = determineComputeType(forceComputeType, std::max(iResolution + padding + padding, std::max(oCols, oRows)), devices);
    cv::UMat* imageOpenCL;
    cv::Mat* imageCPU;
    switch (theComputeType) {
        case computeType::OpenCL:
            imageOpenCL = new cv::UMat(loadedImage->getUMat(cv::ACCESS_READ));
            break;
        case computeType::CPU: case computeType::CUDA: default:
            imageCPU = new cv::Mat(*loadedImage);
            break;
    }
    delete loadedImage;
    // stretch the image into a perfect square, and add padding if we are producing the full back-projection
    switch (theComputeType) {
        case computeType::OpenCL:
            squarize(*imageOpenCL, iResolution, padding);
            break;
        case computeType::CPU: case computeType::CUDA: default:
            squarize(*imageCPU, iResolution, padding);
            if (denormalize) {
#ifdef DEBUG
                std::cout << "denormalizing…";
#endif
                cv::Mat originalImage(imageCPU->clone());
                cv::Mat normalization = rotationNormalizationMatrix(imageCPU->rows, imageCPU->cols, imageCPU->type(), true);
                cv::multiply(originalImage, normalization, *imageCPU);
#ifdef DEBUG
                std::cout << " done" << std::endl;
#endif
            }
            break;
    }
    
    
    
    
    
    /* ==================================================
     generate the back-projection values, angle-by-angle
     ================================================== */
    const unsigned int resolution = iResolution + padding + padding;
    cv::Mat outputData(resolution, resolution, oType, 0.0);
    
#ifdef DEBUG
    std::cout << std::endl << "performing";
    if (filtered) {
        std::cout << " filtered";
    }
    std::cout << " back-projection";
    std::cout << std::endl;
    if (thumbnail) {
        std::cout << " · creating thumbnail: ";
    } else if (full) {
        std::cout << " · creating full back-projection: ";
    }
    std::cout << "  0%";
    std::cout.flush();
    unsigned short int percentage = 0;
    auto startTime = std::chrono::system_clock::now();
#endif
    
    if (theComputeType == computeType::CUDA) { // CUDA processing
        if (filtered) {
            // use the 1D DFT as describe at https://docs.opencv.org/3.4.3/d8/d01/tutorial_discrete_fourier_transform.html
            cv::cuda::GpuMat* imageCUDA = new cv::cuda::GpuMat;
            imageCUDA->upload(*imageCPU);
            cv::cuda::GpuMat* transposed = new cv::cuda::GpuMat;
#ifdef HAVE_CUDA
            cv::cuda::transpose(*imageCUDA, *transposed);
#endif
            cv::cuda::GpuMat* transposedOptimal = new cv::cuda::GpuMat;
#ifdef HAVE_CUDA
            cv::cuda::copyMakeBorder(*transposed, *transposedOptimal, 0, 0, 0, cv::getOptimalDFTSize(transposed->cols) - transposed->cols, cv::BORDER_CONSTANT, 0.0);
#endif
            delete transposed;
            const unsigned int midPoint = transposedOptimal->cols / 2;
            std::vector< cv::cuda::GpuMat > channels(transposedOptimal->channels());
#ifdef HAVE_CUDA
            cv::cuda::split(*transposedOptimal, channels);
#endif
            delete transposedOptimal;
            for (auto channel=0; channel<channels.size(); channel++) {
                // perform forward FFT
                cv::cuda::GpuMat* dftSpectrum = new cv::cuda::GpuMat;
#ifdef HAVE_CUDA
                cv::cuda::dft(channels[channel], *dftSpectrum, dftSpectrum->size(), cv::DFT_ROWS | cv::DFT_COMPLEX_OUTPUT);
#endif
                // apply ramp filter
                for (auto col=0; col<dftSpectrum->cols; col++) {
                    cv::cuda::GpuMat column = dftSpectrum->col(col);
#ifdef HAVE_CUDA
                    if (col >= midPoint) {
                        cv::cuda::multiply(column, cv::Scalar(dftSpectrum->cols - col + 1, dftSpectrum->cols - col + 1), column);
                    } else {
                        cv::cuda::multiply(column, cv::Scalar(col + 1, col + 1), column);
                    }
#endif
                }
                
                // perform reverse FFT
                if (complex) {
#ifdef HAVE_CUDA
                    cv::cuda::dft(*dftSpectrum, *dftSpectrum, dftSpectrum->size(), cv::DFT_ROWS | cv::DFT_INVERSE | cv::DFT_SCALE);
#endif
                    std::vector< cv::cuda::GpuMat >* planes = new std::vector< cv::cuda::GpuMat >(2);
                    cv::split(*dftSpectrum, *planes);
                    delete dftSpectrum;
#ifdef HAVE_CUDA
                    cv::cuda::magnitude((*planes)[0], (*planes)[1], channels[channel]);
#endif
                    delete planes;
                } else {
#ifdef HAVE_CUDA
                    cv::cuda::dft(*dftSpectrum, channels[channel], (channels[channel]).size(), cv::DFT_ROWS | cv::DFT_INVERSE | cv::DFT_REAL_OUTPUT | cv::DFT_SCALE);
#endif
                    delete dftSpectrum;
                }
            }
            transposedOptimal = new cv::cuda::GpuMat;
#ifdef HAVE_CUDA
            cv::cuda::merge(channels, *transposedOptimal);
#endif
            transposed = new cv::cuda::GpuMat(*transposedOptimal, cv::Rect(0, 0, imageCUDA->rows, imageCUDA->cols));
#ifdef HAVE_CUDA
            cv::cuda::transpose(*transposed, *imageCUDA);
#endif
            delete transposed;
            delete transposedOptimal;
            imageCUDA->download(*imageCPU);
            delete imageCUDA;
        }
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                //cv::cuda::setDevice(devices[angle%devices.size()]);
                cv::cuda::Stream stream;
                const double rotationAngle = -double(180 * angle) / double(resolution);
                cv::cuda::GpuMat column;
                column.upload(imageCPU->col(angle), stream);
                cv::cuda::GpuMat* backSmear = new cv::cuda::GpuMat(resolution, resolution, imageCPU->type(), 0.0);
#ifdef HAVE_CUDA
                for (auto c=0; c<resolution; c++) {
                    cv::cuda::add(backSmear->col(c), column, backSmear->col(c), cv::noArray(), -1, stream);
                }
#endif
                cv::cuda::GpuMat image(resolution, resolution, backSmear->type(), 0.0);
                cv::Mat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(double(resolution) / 2.0, double(resolution) / 2.0), rotationAngle, 1.0));
#ifdef HAVE_CUDA
                cv::cuda::warpAffine(*backSmear, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_CUBIC, cv::BORDER_TRANSPARENT, 0.0, stream);
#endif
                delete backSmear;
                cv::Mat* imageCUDA = new cv::Mat;
                image.download(*imageCUDA, stream);
#ifdef HAVE_CUDA
                cv::cuda::add(outputData, *imageCUDA, outputData, cv::noArray(), -1, stream);
#endif
                delete imageCUDA;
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
                stream.waitForCompletion();
            }
        });
        delete imageCPU;
    } else if (theComputeType == computeType::OpenCL) { // OpenCL processing
        if (filtered) {
            // use the 1D DFT as describe at https://docs.opencv.org/3.4.3/d8/d01/tutorial_discrete_fourier_transform.html
            cv::UMat* transposed = new cv::UMat;
            cv::transpose(*imageOpenCL, *transposed);
            cv::UMat* transposedOptimal = new cv::UMat;
            cv::copyMakeBorder(*transposed, *transposedOptimal, 0, 0, 0, cv::getOptimalDFTSize(transposed->cols) - transposed->cols, cv::BORDER_CONSTANT, 0.0);
            delete transposed;
            const unsigned int midPoint = transposedOptimal->cols / 2;
            std::vector< cv::UMat > channels(transposedOptimal->channels());
            cv::split(*transposedOptimal, channels);
            delete transposedOptimal;
            for (auto channel=0; channel<channels.size(); channel++) {
                // perform forward FFT
                cv::UMat* dftSpectrum = new cv::UMat;
                cv::dft(channels[channel], *dftSpectrum, cv::DFT_ROWS | cv::DFT_COMPLEX_OUTPUT);
                // apply ramp filter
                for (auto col=0; col<dftSpectrum->cols; col++) {
                    cv::UMat column = dftSpectrum->col(col);
                    if (col >= midPoint) {
                        cv::multiply(column, cv::Scalar(dftSpectrum->cols - col + 1, dftSpectrum->cols - col + 1), column);
                    } else {
                        cv::multiply(column, cv::Scalar(col + 1, col + 1), column);
                    }
                }
                
                // perform reverse FFT
                if (complex) {
                    cv::dft(*dftSpectrum, *dftSpectrum, cv::DFT_ROWS | cv::DFT_INVERSE | cv::DFT_SCALE);
                    std::vector< cv::UMat >* planes = new std::vector< cv::UMat >(2);
                    cv::split(*dftSpectrum, *planes);
                    delete dftSpectrum;
                    cv::magnitude((*planes)[0], (*planes)[1], channels[channel]);
                    delete planes;
                } else {
                    cv::dft(*dftSpectrum, channels[channel], cv::DFT_ROWS | cv::DFT_INVERSE | cv::DFT_REAL_OUTPUT | cv::DFT_SCALE);
                    delete dftSpectrum;
                }
            }
            transposedOptimal = new cv::UMat;
            cv::merge(channels, *transposedOptimal);
            
            transposed = new cv::UMat(*transposedOptimal, cv::Rect(0, 0, imageOpenCL->rows, imageOpenCL->cols));
            cv::transpose(*transposed, *imageOpenCL);
            delete transposed;
            delete transposedOptimal;
        }
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                const double rotationAngle = -double(180 * angle) / double(resolution);
                cv::UMat column = imageOpenCL->col(angle);
                cv::UMat* backSmear = new cv::UMat(resolution, resolution, imageOpenCL->type(), 0.0);
                for (auto c=0; c<resolution; c++) {
                    cv::add(backSmear->col(c), column, backSmear->col(c));
                }
                cv::UMat image(resolution, resolution, backSmear->type(), 0.0);
                cv::UMat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(double(resolution) / 2.0, double(resolution) / 2.0), rotationAngle, 1.0).getUMat(cv::ACCESS_READ));
                //cv::warpAffine(*backSmear, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
                cv::warpAffine(*backSmear, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_CUBIC, cv::BORDER_TRANSPARENT);
                delete backSmear;
                cv::add(outputData, image, outputData);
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
        if (filtered) {
            // use the 1D DFT as describe at https://docs.opencv.org/3.4.3/d8/d01/tutorial_discrete_fourier_transform.html
            cv::Mat* transposed = new cv::Mat;
            cv::transpose(*imageCPU, *transposed);
            cv::Mat* transposedOptimal = new cv::Mat;
            cv::copyMakeBorder(*transposed, *transposedOptimal, 0, 0, 0, cv::getOptimalDFTSize(transposed->cols) - transposed->cols, cv::BORDER_CONSTANT, 0.0);
            delete transposed;
            const unsigned int midPoint = transposedOptimal->cols / 2;
            std::vector< cv::Mat > channels(transposedOptimal->channels());
            cv::split(*transposedOptimal, channels);
            delete transposedOptimal;
            for (auto channel=0; channel<channels.size(); channel++) {
                // perform forward FFT
                cv::Mat* dftSpectrum = new cv::Mat;
                cv::dft(channels[channel], *dftSpectrum, cv::DFT_ROWS | cv::DFT_COMPLEX_OUTPUT);
                // apply ramp filter
                for (auto col=0; col<dftSpectrum->cols; col++) {
                    cv::Mat column = dftSpectrum->col(col);
                    if (col >= midPoint) {
                        cv::multiply(column, cv::Scalar(dftSpectrum->cols - col + 1, dftSpectrum->cols - col + 1), column);
                    } else {
                        cv::multiply(column, cv::Scalar(col + 1, col + 1), column);
                    }
                }
                
                // perform reverse FFT
                if (complex) {
                    cv::dft(*dftSpectrum, *dftSpectrum, cv::DFT_ROWS | cv::DFT_INVERSE | cv::DFT_SCALE);
                    std::vector< cv::Mat >* planes = new std::vector< cv::Mat >(2);
                    cv::split(*dftSpectrum, *planes);
                    delete dftSpectrum;
                    cv::magnitude((*planes)[0], (*planes)[1], channels[channel]);
                    delete planes;
                } else {
                    cv::dft(*dftSpectrum, channels[channel], cv::DFT_ROWS | cv::DFT_INVERSE | cv::DFT_REAL_OUTPUT | cv::DFT_SCALE);
                    delete dftSpectrum;
                }
            }
            transposedOptimal = new cv::Mat;
            cv::merge(channels, *transposedOptimal);
            
            transposed = new cv::Mat(*transposedOptimal, cv::Rect(0, 0, imageCPU->rows, imageCPU->cols));
            cv::transpose(*transposed, *imageCPU);
            delete transposed;
            delete transposedOptimal;
        }
        cv::parallel_for_(cv::Range(0, resolution), [&](const cv::Range& range){
            for (auto angle=range.start; angle<range.end; angle++) {
                const double rotationAngle = -double(180 * angle) / double(resolution);
                cv::Mat column = imageCPU->col(angle);
                cv::Mat* backSmear = new cv::Mat(resolution, resolution, imageCPU->type(), 0.0);
                for (auto c=0; c<resolution; c++) {
                    cv::add(backSmear->col(c), column, backSmear->col(c));
                }
                cv::Mat image(resolution, resolution, backSmear->type(), 0.0);
                cv::Mat rotationMatrix(cv::getRotationMatrix2D(cv::Point2d(double(resolution) / 2.0, double(resolution) / 2.0), rotationAngle, 1.0));
                //cv::warpAffine(*backSmear, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_LANCZOS4, cv::BORDER_TRANSPARENT);
                cv::warpAffine(*backSmear, image, rotationMatrix, cv::Size2d(resolution, resolution), cv::INTER_CUBIC, cv::BORDER_TRANSPARENT);
                delete backSmear;
                outputData += image;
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
    if (full) {
        std::cout << "full back-projection";
    } else {
        std::cout << "back-projection";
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
        outputFilename += ".back";
        if (filtered) {
            outputFilename += "Filtered";
        }
        if (complex) {
            outputFilename += "Complex";
        }
        if (full) {
            outputFilename += "Full";
        }
        if (denormalize) {
            outputFilename += "Denormalized";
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
