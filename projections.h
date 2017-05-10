/*
 projections.h
 
 Header for the main projections.ccp programme files.
 
 Rado Faletič (rado.faletic@me.com), 10th May 2017
 */

#ifndef _PROJECTIONS_H_
#define _PROJECTIONS_H_

#include <string>

void projections(const std::string& = "./input.png", // input filename
                 std::string = "", // output filename
                 const bool& = true // normalise each projection
);

#endif /* _PROJECTIONS_H_ */
