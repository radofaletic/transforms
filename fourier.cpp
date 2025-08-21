/*
 fourier.cpp
 
 Perform a customised multi-channel Fourier Transform of any image.
 
 Rado Faletič (radofaletic@gmail.com), 1st August 2019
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
#endif

#include "imageHelpers.hpp"

void fourierTransform(const std::string& = "./input.png", // input filename
                      std::string = "", // output filename
                      const bool& = true, // use normalised result, rather than real result only
                      const bool& = true, // use harmonised colour scaling
                      const bool& = true, // use log scale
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
    bool logScale = true;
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
            std::cout << "--normalize=<on|off>" << std::endl << "\tnormalize the complex Fourier result (“" << (!normalize ? "off" : "on") << "”)" << std::endl;
            std::cout << "--harmonisedscaling=<on|off>" << std::endl << "\tscale all colours by the same amounts (“" << (!harmonisedScaling ? "off" : "on") << "”)" << std::endl;
            std::cout << "--logscale=<on|off>" << std::endl << "\tscale output on a log scale (“" << (!logScale ? "off" : "on") << "”)" << std::endl;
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
        } else if (fswitch.var("log") || fswitch.var("logscale") || fswitch.var("logarithm")) {
            std::string n = fswitch.val();
            logScale = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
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
    for (const auto& inputFilename : inputFilenames) {
        if (inputFilename.size()) {
            fourierTransform(inputFilename, outputFilename, normalize, harmonisedScaling, logScale, forceGPU);
        }
    }
    
    return 0;
}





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
    std::vector<int> devices;
    const computeType theComputeType = determineComputeType(forceComputeType, resolution, devices);
    
    
    /* ==================================================
     generate the Fourier transform using the built-in OpenCV function, using basically the example from
     https://docs.opencv.org/3.4.3/d8/d01/tutorial_discrete_fourier_transform.html
     ================================================== */
    std::vector< cv::Mat >* outputs = new std::vector< cv::Mat >(loadedImage->channels());
    cv::Mat outputData;
#ifdef DEBUG
    std::cout << std::endl << "performing Fourier Transform";
    std::cout.flush();
    auto startTime = std::chrono::system_clock::now();
#endif
    if (theComputeType == computeType::CUDA) { // CUDA processing
        cv::parallel_for_(cv::Range(0, loadedImage->channels()), [&](const cv::Range& range){
            for (auto c=range.start; c<range.end; c++) {
                //cv::cuda::setDevice(devices[c%devices.size()]);
                cv::cuda::Stream stream;
                cv::Mat* extractedChannel = new cv::Mat;
                cv::extractChannel(*loadedImage, *extractedChannel, c);
                cv::cuda::GpuMat* originalChannel = new cv::cuda::GpuMat;
                originalChannel->upload(*extractedChannel, stream);
                delete extractedChannel;
                cv::cuda::GpuMat* paddedChannel = new cv::cuda::GpuMat;
                const unsigned int pRows = cv::getOptimalDFTSize(originalChannel->rows);
                const unsigned int pCols = cv::getOptimalDFTSize(originalChannel->cols);
#ifdef HAVE_CUDA
                cv::cuda::copyMakeBorder(*originalChannel, *paddedChannel, 0, pRows - originalChannel->rows, 0, pCols - originalChannel->cols, cv::BORDER_CONSTANT, 0.0, stream);
#endif
                delete originalChannel;
                std::vector< cv::cuda::GpuMat > planes(2);
                planes[0] = *paddedChannel;
                planes[1] = cv::cuda::GpuMat(paddedChannel->size(), paddedChannel->depth());
                cv::cuda::GpuMat* complexChannel = new cv::cuda::GpuMat;
#ifdef HAVE_CUDA
                cv::cuda::merge(planes, *complexChannel, stream);
#endif
                delete paddedChannel;
#ifdef HAVE_CUDA
                cv::cuda::dft(*complexChannel, *complexChannel, complexChannel->size(), 0, stream);
                cv::cuda::split(*complexChannel, planes, stream);
                delete complexChannel;
#endif
                cv::cuda::GpuMat* output = new cv::cuda::GpuMat;
                if (normalize) {
#ifdef HAVE_CUDA
                    cv::cuda::magnitude(planes[0], planes[1], *output, stream);
#endif
                } else {
                    *output = planes[0];
                }
                if (logScale) {
#ifdef HAVE_CUDA
                    cv::cuda::add(*output, 1.0, *output, cv::noArray(), -1, stream);
                    cv::cuda::log(*output, *output, stream);
#endif
                }
                const unsigned int cCols = output->cols / 2;
                const unsigned int cRows = output->rows / 2;
                cv::cuda::GpuMat q0(*output, cv::Rect(0, 0, cCols, cRows));
                cv::cuda::GpuMat q1(*output, cv::Rect(cCols, 0, cCols, cRows));
                cv::cuda::GpuMat q2(*output, cv::Rect(0, cRows, cCols, cRows));
                cv::cuda::GpuMat q3(*output, cv::Rect(cCols, cRows, cCols, cRows));
                cv::cuda::GpuMat tmp;
                q0.copyTo(tmp);
                q3.copyTo(q0);
                tmp.copyTo(q3);
                q1.copyTo(tmp);
                q2.copyTo(q1);
                tmp.copyTo(q2);
                output->download((*outputs)[c], stream);
                delete output;
                stream.waitForCompletion();
            }
        });
        delete loadedImage;
    } else if (theComputeType == computeType::OpenCL) { // OpenCL processing
        cv::UMat* loadedUImage = new cv::UMat(loadedImage->getUMat(cv::ACCESS_READ).clone());
        delete loadedImage;
        cv::parallel_for_(cv::Range(0, loadedUImage->channels()), [&](const cv::Range& range){
            for (auto c=range.start; c<range.end; c++) {
                cv::UMat* originalChannel = new cv::UMat;
                cv::extractChannel(*loadedUImage, *originalChannel, c);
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
                delete complexChannel;
                cv::UMat* output = new cv::UMat;
                if (normalize) {
                    cv::magnitude(planes[0], planes[1], *output);
                } else {
                    *output = planes[0];
                }
                if (logScale) {
                    cv::add(*output, 1.0, *output);
                    cv::log(*output, *output);
                }
                const unsigned int cCols = output->cols / 2;
                const unsigned int cRows = output->rows / 2;
                cv::UMat q0(*output, cv::Rect(0, 0, cCols, cRows));
                cv::UMat q1(*output, cv::Rect(cCols, 0, cCols, cRows));
                cv::UMat q2(*output, cv::Rect(0, cRows, cCols, cRows));
                cv::UMat q3(*output, cv::Rect(cCols, cRows, cCols, cRows));
                cv::UMat tmp;
                q0.copyTo(tmp);
                q3.copyTo(q0);
                tmp.copyTo(q3);
                q1.copyTo(tmp);
                q2.copyTo(q1);
                tmp.copyTo(q2);
                (*outputs)[c] = output->getMat(cv::ACCESS_READ).clone();
            }
        });
        delete loadedUImage;
    } else { // CPU processing
        cv::parallel_for_(cv::Range(0, loadedImage->channels()), [&](const cv::Range& range){
            for (auto c=range.start; c<range.end; c++) {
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
                delete complexChannel;
                if (normalize) {
                    cv::magnitude(planes[0], planes[1], (*outputs)[c]);
                } else {
                    (*outputs)[c] = planes[0];
                }
                if (logScale) {
                    cv::log((*outputs)[c] + 1.0, (*outputs)[c]);
                }
                const unsigned int cCols = ((*outputs)[c]).cols / 2;
                const unsigned int cRows = ((*outputs)[c]).rows / 2;
                cv::Mat q0(((*outputs)[c]), cv::Rect(0, 0, cCols, cRows));
                cv::Mat q1(((*outputs)[c]), cv::Rect(cCols, 0, cCols, cRows));
                cv::Mat q2(((*outputs)[c]), cv::Rect(0, cRows, cCols, cRows));
                cv::Mat q3(((*outputs)[c]), cv::Rect(cCols, cRows, cCols, cRows));
                q0.copyTo(planes[1]);
                q3.copyTo(q0);
                (planes[1]).copyTo(q3);
                q1.copyTo(planes[1]);
                q2.copyTo(q1);
                (planes[1]).copyTo(q2);
            }
        });
        delete loadedImage;
    }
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
