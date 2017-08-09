/*
 imageHelpers.hpp
 
 Header for the imageHelpers file.
 
 Rado Faletič (rado.faletic@me.com), 9th August 2017
 */

#ifndef _IMAGE_HELPERS_H_
#define _IMAGE_HELPERS_H_

#include <string>
#include <valarray>

#include <opencv2/core.hpp>

#ifdef USE_CUDA
#include <opencv2/core/cuda.hpp>
#define _OCV cv::cuda
using Matrix = _OCV::GpuMat;
#else
#ifdef USE_OPENCL
#define _OCV cv
using Matrix = _OCV::UMat;
#else
#define _OCV cv
using Matrix = _OCV::Mat;
#endif /* USE_OPENCL */
#endif /* USE_CUDA */



void readImage(Matrix*,
               const std::string&, // input filename
               std::string&, // image type
               std::valarray<unsigned short int>&, // minima to return
               std::valarray<unsigned short int>& // maxima to return
);

void writeImage(cv::Mat*,
                const std::string&, // output filename
                const unsigned int&, // number of columns
                const unsigned int&, // number of rows
                const std::valarray<unsigned short int>&, // scaling minima
                const std::valarray<unsigned short int>&, // scaling maxima
                const bool& = true // use harmonised colour scaling
);

#endif /* _IMAGE_HELPERS_H_ */
