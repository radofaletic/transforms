/*
 opencv.hpp
 
 Macro directives for use with OpenCV
 
 Rado Faletič (rado.faletic@me.com), 28th November 2017
 */

#ifndef _OPENCV_H_
#define _OPENCV_H_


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


#endif /* _OPENCV_H_ */

