/*
 file.h
 
 Functions for reading/writing an image file, utilising Magick++ (a C++ interface for the ImageMagick libraries).
 
 REMEMBER: compile GraphicsMagick with QuantumDepth = 16 (-DQuantumDepth=16).
 
 Rado Faletič (rado.faletic@me.com), 14th March 2017
 */

#ifndef _FILE_H_
#define _FILE_H_

#include <string>
#include <valarray>
#include <vector>

bool imageRead(const std::string&, // local filename
			   size_t&, size_t&, // nCols, nRows
			   std::vector< std::valarray<double> >&, // data
			   bool& // indicates if an image is vertical or not
);

bool imageWrite(const std::string&, // local filename
				const size_t&, const size_t&, // nCols, nRows
				const std::vector< std::valarray<double> >&, // data
				const std::valarray<bool>&, // blanks
				const bool& = false // indicates if an image should be vertical or not
);

#endif /* _FILE_H_ */
