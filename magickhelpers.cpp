/*
 magickhelpers.cpp
 
 Functions to assist with pre-processing Magick::Image data.
 
 Rado Faletič (rado.faletic@me.com), 10th May 2017
 */


#include <string>

#include <Magick++.h>

#include "magickhelpers.h"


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
void getMinMax(const Magick::Image* originalImage, const unsigned short int& nChannels, std::valarray<double>& min, std::valarray<double>& max, const bool& matte)
{
    if (min.size() != nChannels) {
        min.resize(nChannels, 0.0);
    }
    if (max.size() != nChannels) {
        max.resize(nChannels, 0.0);
    }
    const size_t nCols = originalImage->columns();
    const size_t nRows = originalImage->rows();
    bool first = true;
    Magick::Image opacityChannel = (matte) ? *originalImage : nullptr;
    Magick::ColorRGB backgroundColorRGB;
    Magick::ColorGray backgroundColorGray;
    if (matte) {
        opacityChannel.modifyImage();
        opacityChannel.channel(Magick::OpacityChannel);
        backgroundColorRGB = originalImage->backgroundColor();
        backgroundColorGray = originalImage->backgroundColor();
    }
    for (unsigned short int channel=0; channel<nChannels; channel++) {
        Magick::Image image = *originalImage;
        image.modifyImage();
        double backgroundColor = 0.0;
        switch (nChannels) {
            case 1:
                image.channel(Magick::GrayChannel);
                if (matte) {
                    backgroundColor = backgroundColorGray.shade();
                }
                break;
            case 3:
                switch (channel) {
                    case 0:
                        image.channel(Magick::RedChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.red();
                        }
                        break;
                    case 1:
                        image.channel(Magick::GreenChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.green();
                        }
                        break;
                    case 2:
                        image.channel(Magick::BlueChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.blue();
                        }
                        break;
                }
                break;
            case 4:
                switch (channel) {
                    case 0:
                        image.channel(Magick::CyanChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.red();
                        }
                        break;
                    case 1:
                        image.channel(Magick::MagentaChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.green();
                        }
                        break;
                    case 2:
                        image.channel(Magick::YellowChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.blue();
                        }
                        break;
                    case 3:
                        image.channel(Magick::BlackChannel);
                        if (matte) {
                            backgroundColor = backgroundColorRGB.alpha();
                        }
                        break;
                }
                break;
            default:
                return;
                break;
        }
        for (size_t row=0; row<nRows; row++) {
            const Magick::PixelPacket* rowPixels = image.getConstPixels(0, row, nCols, 1);
            const Magick::PixelPacket* rowOpacityPixels = (matte) ? opacityChannel.getConstPixels(0, row, nCols, 1) : nullptr;
            for (size_t column=0; column<nCols; column++) {
                const Magick::PixelPacket* pixel = rowPixels + column;
                const Magick::ColorGray pixelColour(*pixel);
                double colour = pixelColour.shade();
                bool opaque = false;
                if (matte) {
                    // Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor
                    const Magick::PixelPacket* pixelOpacity = rowOpacityPixels + column;
                    const Magick::ColorGray pixelOpacityColour(*pixelOpacity);
                    if (pixelOpacityColour.shade() == 1.0) {
                        opaque = true;
                    } else {
                        double opacity = pixelOpacityColour.shade();
                        colour = opacity * backgroundColor + (1.0 - opacity) * colour;
                    }
                }
                if (!opaque) {
                    if (first) {
                        min[channel] = colour;
                        max[channel] = colour;
                        first = false;
                    } else {
                        min[channel] = std::min(min[channel], colour);
                        max[channel] = std::max(max[channel], colour);
                    }
                }
            }
        }
    }
}


/*
 remove opacity from each pixel, creating new colour values by performing alpha blending of original colour values with the background colour
 */
void flattenImage(Magick::Image* image, const size_t& nCols, const size_t& nRows, const size_t& nChannels)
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
    for (size_t row=0; row<nRows; row++) {
        Magick::PixelPacket* rowPixels = image->getPixels(0, row, nCols, 1);
        const Magick::PixelPacket* rowOpacityPixels = opacityChannel.getConstPixels(0, row, nCols, 1);
        for (size_t column=0; column<nCols; column++) {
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
