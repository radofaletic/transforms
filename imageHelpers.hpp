/*
 imageHelpers.hpp
 
 Header for the imageHelpers file.
 
 Rado Faletič (rado.faletic@me.com), 28th November 2017
 */

#ifndef _IMAGE_HELPERS_H_
#define _IMAGE_HELPERS_H_


#include <string>
#include <valarray>

#include <opencv2/core.hpp>
#ifdef USE_CUDA
#include <opencv2/core/cuda.hpp>
#endif /* USE_CUDA */

#include "opencv.hpp"


void readImage(Matrix*,
               const std::string&, // input filename
               std::string&, // image type
               std::valarray<unsigned short int>&, // minima to return
               std::valarray<unsigned short int>& // maxima to return
);

void writeImage(cv::Mat*,
                const std::string&, // output filename
                const std::valarray<unsigned short int>&, // scaling minima
                const std::valarray<unsigned short int>&, // scaling maxima
                const bool& = true // use harmonised colour scaling
);


#endif /* _IMAGE_HELPERS_H_ */
