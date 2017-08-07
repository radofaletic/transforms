/*
 radonTransform.hpp
 
 Header for the main radonTransform.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 24th July 2017
 */

#ifndef _RADON_TRANSFORM_H_
#define _RADON_TRANSFORM_H_

#include <string>
#include <valarray>

void radonTransform(const std::string& = "./input.png", // input filename
					std::string = "", // output filename
					const bool& = true, // normalise each projection
					const bool& = true, // use harmonised colour scaling
					const bool& = false, // produce the full sinogram
					const bool& = false, // use high-quality option
                    const bool& = false // create a quick thumbnail
                    //const std::valarray<unsigned short int>& = std::valarray<unsigned short int> (0) // the background colour
);

#endif /* _RADON_TRANSFORM_H_ */
