/*
 magickhelpers.cpp
 
 Functions to assist with pre-processing Magick::Image data.
 
 Rado Faletič (rado.faletic@me.com), 11th June 2017
 */


#include <string>
#include <valarray>

#include <Magick++.h>

#include "magickhelpers.hpp"


/*
 simply read the image file
 */
void readImage(Magick::Image* image, const std::string& inputFilename, unsigned short int& nChannels, bool& matte)
{
    image->modifyImage();
    image->quiet(false);
    image->read(inputFilename);
    // convert to a useable linear colorspace
    switch (image->colorSpace()) {
            // convert these to straight RGB
        case Magick::UndefinedColorspace:
        case Magick::OHTAColorspace:
        case Magick::XYZColorspace:
        case Magick::YCCColorspace:
        case Magick::YIQColorspace:
        case Magick::YPbPrColorspace:
        case Magick::YUVColorspace:
        case Magick::sRGBColorspace:
        case Magick::HSLColorspace:
        case Magick::HWBColorspace:
        case Magick::LABColorspace:
        case Magick::CineonLogRGBColorspace:
        case Magick::Rec601YCbCrColorspace:
        case Magick::Rec709YCbCrColorspace:
            image->colorSpace(Magick::RGBColorspace);
            break;
            // convert these to grayscale
        case Magick::Rec601LumaColorspace:
        case Magick::Rec709LumaColorspace:
            image->colorSpace(Magick::GRAYColorspace);
            break;
            // leave these alone
        case Magick::RGBColorspace:
        case Magick::TransparentColorspace:
        case Magick::GRAYColorspace:
        case Magick::CMYKColorspace:
        default:
            break;
    }
    // get the number of colour channels and the matte/opacity
    switch (image->type()) {
        case Magick::PaletteType:
        case Magick::TrueColorType:
            nChannels = 3;
            break;
        case Magick::PaletteMatteType:
        case Magick::TrueColorMatteType:
            nChannels = 3;
            matte = true;
            break;
        case Magick::BilevelType:
        case Magick::GrayscaleType:
            nChannels = 1;
            break;
        case Magick::GrayscaleMatteType:
            nChannels = 1;
            matte = true;
            break;
        case Magick::ColorSeparationType:
            nChannels = 4;
            break;
        case Magick::ColorSeparationMatteType:
            nChannels = 4;
            matte = true;
            break;
        default:
            break;
    }
}


/*
 get the minimum and maximum (double precision) scalar values from an image, looking across all colour channels and taking into account pixel opacity
 */
void getMinMax(const Magick::Image& image, const unsigned short int& nChannels, std::valarray<Magick::Quantum>& min, std::valarray<Magick::Quantum>& max, const bool& matte)
{
    if (min.size() != nChannels) {
        min.resize(nChannels, MaxRGB);
    }
    if (max.size() != nChannels) {
        max.resize(nChannels, Magick::Quantum(0));
    }
    const std::size_t nCols = image.columns();
    const std::size_t nRows = image.rows();
    std::valarray<Magick::Quantum> backgroundColour(Magick::Quantum(0), nChannels);
    if (matte) {
        Magick::Color magickBackgroundColour = image.backgroundColor();
        for (auto channel=0; channel<nChannels; channel++) {
            switch (channel) {
                case 0:
                    backgroundColour[channel] = magickBackgroundColour.redQuantum();
                    break;
                case 1:
                    backgroundColour[channel] = magickBackgroundColour.greenQuantum();
                    break;
                case 2:
                    backgroundColour[channel] = magickBackgroundColour.blueQuantum();
                    break;
                case 3:
                    backgroundColour[channel] = magickBackgroundColour.alphaQuantum();
                    break;
            }
        }
    }
    
    const Magick::IndexPacket* imageIndexes = (matte && nChannels == 4) ? image.getConstIndexes() : nullptr;
    for (auto row=0; row<nRows; row++) {
        const Magick::PixelPacket* rowPixels = image.getConstPixels(0, row, nCols, 1);
        for (auto column=0; column<nCols; column++) {
            Magick::Color pixelColour(*(rowPixels + column));
            bool opaque = false;
            for (auto channel=0; channel<nChannels; channel++) {
                Magick::Quantum colour;
                switch (channel) {
                    case 0:
                        colour = pixelColour.redQuantum();
                        break;
                    case 1:
                        colour = pixelColour.greenQuantum();
                        break;
                    case 2:
                        colour = pixelColour.blueQuantum();
                        break;
                    case 3:
                        colour = pixelColour.alphaQuantum();
                        break;
                }
                if (matte) {
                    // Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor
                    const Magick::Quantum opacityInt = (nChannels == 4) ? *(imageIndexes + row * nCols + column) : pixelColour.alphaQuantum();
                    if (opacityInt == TransparentOpacity) {
                        opaque = true;
                    } else {
                        const double opacity = double(opacityInt) / MaxRGBDouble;
                        colour = opacity * backgroundColour[channel] + (1.0 - opacity) * colour;
                    }
                }
                if (!opaque) {
                    min[channel] = std::min(min[channel], colour);
                    max[channel] = std::max(max[channel], colour);
                }
            }
        }
    }
}


/*
 remove opacity from each pixel, creating new colour values by performing alpha blending of original colour values with the background colour
 */
void flattenImage(Magick::Image* image, const std::size_t& nCols, const std::size_t& nRows, const unsigned short int& nChannels)
{
    switch (image->type()) {
        case Magick::PaletteType:
        case Magick::TrueColorType:
        case Magick::BilevelType:
        case Magick::GrayscaleType:
        case Magick::ColorSeparationType:
            return;
            break;
        default:
            break;
    }
    
    Magick::Image opacityChannel = *image;
    opacityChannel.modifyImage();
    opacityChannel.channel(Magick::OpacityChannel);
    
    Magick::ColorGray backgroundColorGray = image->backgroundColor();
    double backgroundColorGrayShade = backgroundColorGray.shade();
    backgroundColorGray.alphaQuantum(OpaqueOpacity);
    
    Magick::ColorRGB backgroundColorRGB = image->backgroundColor();
    double backgroundColorRGBred = backgroundColorRGB.red();
    double backgroundColorRGBgreen = backgroundColorRGB.green();
    double backgroundColorRGBblue = backgroundColorRGB.blue();
    double backgroundColorRGBalpha = backgroundColorRGB.alpha();
    Magick::IndexPacket* imageIndexes;
    if (nChannels == 3) {
        backgroundColorRGB.alphaQuantum(OpaqueOpacity);
    } else if (nChannels == 4) {
        imageIndexes = image->getIndexes();
    }
    
    image->modifyImage();
    for (auto row=0; row<nRows; row++) {
        Magick::PixelPacket* rowPixels = image->getPixels(0, row, nCols, 1);
        const Magick::PixelPacket* rowOpacityPixels = opacityChannel.getConstPixels(0, row, nCols, 1);
        for (auto column=0; column<nCols; column++) {
            const double opacity = (Magick::ColorGray(*(rowOpacityPixels + column))).shade();
            if (opacity > 0.0) {
                Magick::PixelPacket* pixel = rowPixels + column;
                // Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor
                switch (nChannels) {
                    case 1:
                        *pixel = (opacity == 1.0) ? backgroundColorGray : Magick::ColorGray(opacity * backgroundColorGrayShade + (1.0 - opacity) * (Magick::ColorGray(*pixel)).shade());
                        break;
                    case 4:
                        if (opacity == 1.0) {
                            *pixel = backgroundColorRGB;
                        } else {
                            Magick::ColorRGB newColor(opacity * backgroundColorRGBred + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).red(), opacity * backgroundColorRGBgreen + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).green(), opacity * backgroundColorRGBblue + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).blue());
                            newColor.alpha(opacity * backgroundColorRGBalpha + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).alpha());
                            *pixel = newColor;
                        }
                        *(imageIndexes + row * nCols + column) = 0;
                        break;
                    case 3:
                    default:
                        *pixel = (opacity == 1.0) ? backgroundColorRGB : Magick::ColorRGB(opacity * backgroundColorRGBred + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).red(), opacity * backgroundColorRGBgreen + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).green(), opacity * backgroundColorRGBblue + (1.0 - opacity) * (Magick::ColorRGB(*pixel)).blue());
                        break;
                }
            }
        }
    }
    image->syncPixels();
}
