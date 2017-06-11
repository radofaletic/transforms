/*
 magickhelpers.hpp
 
 Header for the magickhelpers file.
 
 Rado Faletič (rado.faletic@me.com), 11th June 2017
 */

#ifndef _MAGICKHELPERS_H_
#define _MAGICKHELPERS_H_

#include <string>
#include <valarray>

#include <Magick++.h>


void readImage(Magick::Image*,
               const std::string&, // input filename
               unsigned short int&, // number of channels in the Image
               bool& // whether the Image has a matte channel
);


void getMinMax(const Magick::Image&,
               const unsigned short int&, // number of channels in the Image
               std::valarray<Magick::Quantum>&, // min to return
               std::valarray<Magick::Quantum>&, // max to return
               const bool& = false // whether the Image has a matte channel
);


void flattenImage(Magick::Image*,
                  const std::size_t&, // number of columns in the Image
                  const std::size_t&, // number of rows in the Image
                  const unsigned short int& // number of channels in the Image
);


#endif /* _MAGICKHELPERS_H_ */
