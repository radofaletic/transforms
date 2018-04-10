/*
 transforms.hpp
 
 Header for the main transforms.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 10th April 2018
 */

#ifndef _TRANSFORMS_H_
#define _TRANSFORMS_H_


#include <string>
#include <valarray>


void houghTransform(const std::string& = "./input.png", // input filename
                    std::string = "", // output filename
                    const bool& = true, // normalise each projection
                    const bool& = true, // use harmonised colour scaling
                    const bool& = true, // produce the full sinogram
                    const std::string& = "off" // force the type of compute unit to use
);


void radonTransform(const std::string& = "./input.png", // input filename
					std::string = "", // output filename
					const bool& = true, // normalise each projection
					const bool& = true, // use harmonised colour scaling
                    const bool& = false, // create a quick thumbnail
                    const std::string& = "off" // force the type of compute unit to use
);


void sinogramTransform(const std::string& = "./input.png", // input filename
                       std::string = "", // output filename
                       const bool& = true, // use harmonised colour scaling
                       const bool& = false, // create a quick thumbnail
                       const std::string& = "off" // force the type of compute unit to use
);


#endif /* _TRANSFORMS_H_ */
