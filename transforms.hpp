/*
 transforms.hpp
 
 Header for the main transforms.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 22th April 2018
 */

#ifndef _TRANSFORMS_H_
#define _TRANSFORMS_H_


#include <string>
#include <valarray>


void fourierTransform(const std::string& = "./input.png", // input filename
                      std::string = "", // output filename
                      const bool& = true, // use normalised result, rather than real result only
                      const bool& = true, // use harmonised colour scaling
                      const bool& = true, // use log scale
                      const std::string& = "off" // force the type of compute unit to use
);


void houghTransform(const std::string& = "./input.png", // input filename
                    std::string = "", // output filename
                    const bool& = true, // normalize each projection
                    const bool& = true, // use harmonised colour scaling
                    const bool& = false, // produce the full sinogram
                    const std::string& = "off" // force the type of compute unit to use
);


void radonTransform(const std::string& = "./input.png", // input filename
					std::string = "", // output filename
					const bool& = true, // normalize each projection
					const bool& = true, // use harmonised colour scaling
                    const bool& = false, // produce full sinogram
                    const bool& = false, // create a quick thumbnail
                    const std::string& = "off" // force the type of compute unit to use
);


#endif /* _TRANSFORMS_H_ */
