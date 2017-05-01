/*
 sinogram.h
 
 Header for the main sinogram.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 22nd March 2017
 */

#ifndef _SINOGRAM_H_
#define _SINOGRAM_H_

#include <string>

void sinogram(const std::string& = "./input.png", // input filename
			  std::string = "", // output filename
			  double = 0.0, // starting angle (0° = horizonal)
			  bool = true // normalise the projections
);

#endif /* _SINOGRAM_H_ */
