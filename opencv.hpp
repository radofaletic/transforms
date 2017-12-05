/*
 opencv.hpp
 
 Macro directives for use with OpenCV
 
 Rado Faletič (rado.faletic@me.com), 5th December 2017
 */

#ifndef _OPENCV_H_
#define _OPENCV_H_


#include <opencv2/core.hpp>
#include <opencv2/core/ocl.hpp>

#ifdef USE_CUDA
#include <opencv2/core/cuda.hpp>
#define _OCV cv::cuda
using Matrix = _OCV::GpuMat;
#else
#define _OCV cv
using Matrix = _OCV::UMat;
#endif /* USE_CUDA */


#endif /* _OPENCV_H_ */

