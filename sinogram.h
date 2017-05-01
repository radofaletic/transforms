/*
 sinogram.h
 
 Header for the main sinogram.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 14th March 2017
 */

#ifndef _SINOGRAM_H_
#define _SINOGRAM_H_

#include <string>

void sinogram(const std::string& = "./input.png", // input filename
			  std::string = "", // output filename
			  size_t = 0, // resolution
			  size_t = 0, // number of angles taken over 180°
			  double = 0.0, // starting angle (0° = horizonal)
			  bool = true // normalise the projections
);

#endif /* _SINOGRAM_H_ */
