/*
 imageHelpers.hpp
 
 Header for the imageHelpers file.
 
 Rado Faletič (radofaletic@gmail.com), 22nd August 2018
 */

#ifndef _IMAGE_HELPERS_H_
#define _IMAGE_HELPERS_H_


#include <string>
#include <valarray>

#include <opencv2/core.hpp>


enum class computeType { unknown, CPU, OpenCL, CUDA };


const computeType determineComputeType(const computeType&, // force a particular compute type
                                       const unsigned int&, // max row/column size of image to check
                                       std::vector<int>& // device numbers, for GPU purposes
);

void readImage(cv::Mat&,
               const std::string&, // input filename
               std::string&, // image type
               std::valarray<unsigned short int>&, // minima to return
               std::valarray<unsigned short int>& // maxima to return
);

void writeImage(cv::Mat&,
                const std::string&, // output filename
                const std::valarray<unsigned short int>&, // scaling minima
                const std::valarray<unsigned short int>&, // scaling maxima
                const bool& = true // use harmonised colour scaling
);

void squarize(cv::OutputArray&,
              const unsigned int&, // new size to constrain
              const unsigned int& = 0); // padding size to *add* to the new image resolution

cv::Mat rotationNormalizationMatrix(const unsigned int&, // rows
                                    const unsigned int&, // cols
                                    const int&, // type
                                    const bool& = false); // inverse

void rowShift(cv::OutputArray&,
              const double& = 0.5, // proportion of rows to shift from the top of the image to the end
              const bool& = false); // whether to flip the shifted rows or not

void quadraticRowSqueeze(cv::OutputArray&,
                         const double& = 1.0, // a
                         const double& = 0.0, // b
                         const double& = 0.0, // c
                         const double& = 1.0); // additional scale factor


#endif /* _IMAGE_HELPERS_H_ */
