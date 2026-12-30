#ifndef BITMAP_H
#define BITMAP_H

#include "Pixel.h"

#pragma pack(push, 1)
struct BMP_Header{
    char signature[2];
    int file_size;
    int reserved;
    int data_offset;
    int info_header_size;
    int width;
    int height;
    short planes;
    short bits_per_pixel;
    int compression;
    int image_size;
    int x_pixels_per_m;
    int y_pixels_per_m;
    int colors_used;
    int colors_important;
};
#pragma pack(pop)

class Bitmap{
private:
    Pixel *pixels;
    bool Load(const char *path);

public:
    Bitmap(const char *path);
    ~Bitmap() noexcept; 
    Bitmap(const Bitmap &) = delete;
    Bitmap &operator=(const Bitmap &) = delete;

    Pixel GetPixel(int x, int y) const;

    void GetHistogram(char channel, int *histogram) const;
    void CalcExposure(double &mean, int &median) const;
    void CalcWhiteBalance(double mean[3], int median[3]) const;

    BMP_Header header;
    int width;
    int height;
};

#endif
