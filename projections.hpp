/*
 projections.hpp
 
 Header for the main projections.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 9th June 2017
 */

#ifndef _PROJECTIONS_H_
#define _PROJECTIONS_H_

#include <string>

void projections(const std::string& = "./input.png", // input filename
                 std::string = "", // output filename
                 const bool& = true, // normalise each projection
                 const bool& = true, // use harmonised colour scaling
                 const bool& = false, // produce the full sinogram
                 const bool& = false, // use high-quality option
                 const bool& = false // create a quick thumbnail
);

#endif /* _PROJECTIONS_H_ */
