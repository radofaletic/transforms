/*
 imageHelpers.cpp
 
 Functions to assist with pre/post-processing image data for loading/saving to files.
 
 Rado Faletič (rado.faletic@me.com), 9th December 2017
 */


#include <algorithm>
#include <cstring>
#include <ctime>
#include <string>
#include <valarray>
#include <vector>

#include <opencv2/core.hpp>
#include <Magick++.h>

#include "imageHelpers.hpp"


/*
 using GraphicsMagick (Magick++):
 - read the image file
 - get the image type
 - find the maximum and minimum values in each colour channel
 - use alpha blending to flatten pixels with alpha transparency
 */
void readImage(cv::Mat* workingImage,
               const std::string& inputFilename,
               std::string& imageType,
               std::valarray<unsigned short int>& min,
               std::valarray<unsigned short int>& max)
{
    Magick::InitializeMagick(nullptr);
    Magick::Image* image = new Magick::Image;
    image->quiet(false);
    image->read(inputFilename);
    imageType = image->magick();
    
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
    unsigned short int nChannels = 1;
    bool matte = false;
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
    switch (image->orientation()) {
        case Magick::TopLeftOrientation:
            break;
        case Magick::TopRightOrientation:
            image->flop();
            break;
        case Magick::BottomRightOrientation:
            image->flip();
            image->flop();
            break;
        case Magick::BottomLeftOrientation:
            image->flip();
            break;
        case Magick::LeftTopOrientation:
            image->rotate(90);
            image->flip();
            break;
        case Magick::RightTopOrientation:
            image->rotate(90);
            break;
        case Magick::RightBottomOrientation:
            image->rotate(90);
            image->flop();
            break;
        case Magick::LeftBottomOrientation:
            image->rotate(270);
            break;
        case Magick::UndefinedOrientation: default:
            break;
    }
    
    // find the minimums and maximums in each colour channel, then flatten via alpha blending
    if (min.size() != nChannels) {
        min.resize(nChannels, MaxRGB);
    }
    if (max.size() != nChannels) {
        max.resize(nChannels, Magick::Quantum(0));
    }
    std::valarray<Magick::Quantum> backgroundColour(Magick::Quantum(0), nChannels);
    if (matte) {
        Magick::Color magickBackgroundColour = image->backgroundColor();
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
    image->modifyImage();
    const Magick::IndexPacket* imageIndexes = (matte && nChannels == 4) ? image->getConstIndexes() : nullptr;
    for (auto row=0; row<image->rows(); row++) {
        Magick::PixelPacket* rowPixels = image->getPixels(0, row, image->columns(), 1);
        for (auto column=0; column<image->columns(); column++) {
            Magick::Color pixelColour(*(rowPixels + column));
            for (auto channel=0; channel<nChannels; channel++) {
                bool transparent = false;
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
                    const Magick::Quantum opacityInt = (nChannels == 4) ? *(imageIndexes + row * image->columns() + column) : pixelColour.alphaQuantum();
                    if (opacityInt == TransparentOpacity) {
                        transparent = true;
                    } else {
                        const double opacity = double(opacityInt) / MaxRGBDouble;
                        colour = opacity * backgroundColour[channel] + (1.0 - opacity) * colour;
                    }
                }
                if (transparent) {
                    switch (channel) {
                        case 0:
                            pixelColour.redQuantum(backgroundColour[channel]);
                            break;
                        case 1:
                            pixelColour.greenQuantum(backgroundColour[channel]);
                            break;
                        case 2:
                            pixelColour.blueQuantum(backgroundColour[channel]);
                            break;
                        case 3:
                            pixelColour.alphaQuantum(backgroundColour[channel]);
                            break;
                    }
                } else {
                    min[channel] = std::min(min[channel], colour);
                    max[channel] = std::max(max[channel], colour);
                    switch (channel) {
                        case 0:
                            pixelColour.redQuantum(colour);
                            break;
                        case 1:
                            pixelColour.greenQuantum(colour);
                            break;
                        case 2:
                            pixelColour.blueQuantum(colour);
                            break;
                        case 3:
                            pixelColour.alphaQuantum(colour);
                            break;
                    }
                }
            }
            *(rowPixels + column) = pixelColour;
        }
    }
    image->syncPixels();
    
    switch (nChannels) {
        case 4:
            workingImage->create(image->rows(), image->columns(), CV_64FC4);
            break;
        case 3:
            workingImage->create(image->rows(), image->columns(), CV_64FC3);
            break;
        case 2:
            workingImage->create(image->rows(), image->columns(), CV_64FC2);
            break;
        default: case 1:
            workingImage->create(image->rows(), image->columns(), CV_64FC1);
            break;
    }
    
    for (auto row=0; row<image->rows(); row++) {
        const Magick::PixelPacket* rowPixels = image->getConstPixels(0, row, image->columns(), 1);
        for (auto column=0; column<image->columns(); column++) {
            const Magick::Color pixelColour(*(rowPixels + column));
            switch (nChannels) {
                case 4:
                    workingImage->at<cv::Vec4d>(row, column) = { (double)pixelColour.blueQuantum(), (double)pixelColour.greenQuantum(), (double)pixelColour.redQuantum(), (double)pixelColour.alphaQuantum() };
                    break;
                case 3:
                    workingImage->at<cv::Vec3d>(row, column) = { (double)pixelColour.blueQuantum(), (double)pixelColour.greenQuantum(), (double)pixelColour.redQuantum() };
                    break;
                default: case 1:
                    workingImage->at<double>(row, column) = (double)pixelColour.redQuantum();
                    break;
            }
        }
    }
    delete image;
}


/*
 write the image to file using GraphicsMagick (Magick++)
 */
void writeImage(cv::Mat* image,
                const std::string& outputFilename,
                const std::valarray<unsigned short int>& minOriginalPixelValue,
                const std::valarray<unsigned short int>& maxOriginalPixelValue,
                const bool& harmonisedScaling)
{
    unsigned short int nChannels = image->channels();
    
    // find the min/max values for each channel in the output image
    std::valarray<double> minPixelValue(1.0, nChannels);
    std::valarray<double> maxPixelValue(0.0, nChannels);
    std::vector<cv::Mat>* imageChannel = new std::vector<cv::Mat>(nChannels);
    for (auto channel=0; channel<imageChannel->size(); channel++) {
        ((*imageChannel)[channel]).create(image->rows, image->cols, image->type());
    }
    cv::split(*image, *imageChannel);
    for (auto channel=0; channel<nChannels; channel++) {
        cv::minMaxLoc((*imageChannel)[channel], &(minPixelValue[channel]), &(maxPixelValue[channel]));
        if (minOriginalPixelValue[channel] > 0 && minPixelValue[channel] == 0.0) {
            minPixelValue[channel] = maxPixelValue[channel];
            for (auto row=0; row<((*imageChannel)[channel]).rows; row++) {
                for (auto column=0; column<((*imageChannel)[channel]).cols; column++) {
                    double value = ((*imageChannel)[channel]).at<double>(row, column);
                    if (value > 0.0) {
                        minPixelValue[channel] = std::min(minPixelValue[channel], value);
                    }
                }
            }
        }
    }
    delete imageChannel;
    if (harmonisedScaling) {
        minPixelValue.resize(nChannels, minPixelValue.min());
        maxPixelValue.resize(nChannels, maxPixelValue.max());
    }
    
    // determine the linear algebra constants for each channel (i.e. outputImage = scale * image + shift)
    std::valarray<double> scale(1.0, nChannels);
    std::valarray<double> shift(0.0, nChannels);
    for (auto channel=0; channel<nChannels; channel++) {
        scale[channel] = (maxPixelValue[channel] != minPixelValue[channel]) ? ((double(maxOriginalPixelValue[channel]) - double(minOriginalPixelValue[channel])) / (maxPixelValue[channel] - minPixelValue[channel])) : 1.0;
        shift[channel] = double(minOriginalPixelValue[channel]) - scale[channel] * minPixelValue[channel];
    }
    
    // set up the GraphicsMagick output image, for writing to file
    Magick::InitializeMagick(nullptr);
    Magick::Image* outputImage = new Magick::Image(Magick::Geometry(image->cols, image->rows), "black");
    switch (nChannels) {
        case 4:
            outputImage->colorSpace(Magick::CMYKColorspace);
            outputImage->type(Magick::ColorSeparationType);
            break;
        case 3:
            outputImage->colorSpace(Magick::RGBColorspace);
            outputImage->type(Magick::TrueColorType);
            break;
        case 1: default:
            outputImage->colorSpace(Magick::GRAYColorspace);
            outputImage->type(Magick::GrayscaleMatteType);
            break;
    }
    outputImage->quality(100);
    outputImage->modifyImage();
    
    // put the output data into the output image
    for (auto y=0; y<image->rows; y++) {
        Magick::PixelPacket* outputRowPixelCache = outputImage->getPixels(0, y, outputImage->columns(), 1);
        for (auto x=0; x<image->cols; x++) {
            Magick::Color pixelColour("black");
            if (nChannels == 4) {
                cv::Vec4d& colours = image->at<cv::Vec4d>(y, x);
                for (auto channel=0; channel<nChannels; channel++) {
                    double colour = scale[channel] * colours[channel] + shift[channel];
                    switch (channel) {
                        case 0:
                            pixelColour.blueQuantum(colour);
                            break;
                        case 1:
                            pixelColour.greenQuantum(colour);
                            break;
                        case 2:
                            pixelColour.redQuantum(colour);
                            break;
                        case 3:
                            pixelColour.alphaQuantum(colour);
                            break;
                        default:
                            break;
                    }
                }
            } else if (nChannels == 3) {
                cv::Vec3d& colours = image->at<cv::Vec3d>(y, x);
                for (auto channel=0; channel<nChannels; channel++) {
                    double colour = scale[channel] * colours[channel] + shift[channel];
                    switch (channel) {
                        case 0:
                            pixelColour.blueQuantum(colour);
                            break;
                        case 1:
                            pixelColour.greenQuantum(colour);
                            break;
                        case 2:
                            pixelColour.redQuantum(colour);
                            break;
                        default:
                            break;
                    }
                }
            } else {
                double colour = scale[0] * image->at<double>(y, x) + shift[0];
                pixelColour.redQuantum(colour);
                pixelColour.greenQuantum(colour);
                pixelColour.blueQuantum(colour);
            }
            *(outputRowPixelCache + x) = pixelColour;
        }
    }
    outputImage->syncPixels();
    
    // add meta-data
    std::time_t theTime = std::time(nullptr);
    char timeNow[20];
    std::strftime(timeNow, 20, "%F %T", std::gmtime(&theTime));
    
    char timeOffset[7];
    std::strftime(timeOffset, 7, "%z", std::gmtime(&theTime));
    if (timeOffset[1] == ':') {
        timeOffset[5] = timeOffset[3];
        timeOffset[4] = timeOffset[2];
        timeOffset[3] = timeOffset[1];
        timeOffset[2] = '0';
        timeOffset[1] = '0';
    } else if (timeOffset[2] == ':') {
        timeOffset[5] = timeOffset[4];
        timeOffset[4] = timeOffset[3];
        timeOffset[3] = timeOffset[2];
        timeOffset[2] = '0';
    }
    
    char yearNow[5];
    std::strftime(timeNow, 5, "%Y", std::gmtime(&theTime));
    std::string copyrightYearString = yearNow;
    copyrightYearString = "© " + copyrightYearString;
    
    outputImage->attribute("Software", std::string("TransForm:radon"));
    outputImage->attribute("EXIF:Software", std::string("TransForm:radon"));
    outputImage->attribute("EXIF:ImageWidth", std::to_string(outputImage->columns()));
    outputImage->attribute("EXIF:ImageLength", std::to_string(outputImage->rows()));
    outputImage->attribute("EXIF:Orientaton", std::string("0"));
    outputImage->attribute("EXIF:DateTime", timeNow);
    outputImage->attribute("EXIF:OffsetTime", timeOffset);
    outputImage->attribute("EXIF:DateTimeOriginal", timeNow);
    outputImage->attribute("EXIF:OffsetTimeOriginal", timeOffset);
    outputImage->attribute("EXIF:Copyright", copyrightYearString);
    
    // write the image to file
    outputImage->write(outputFilename);
    
    delete outputImage;
}
