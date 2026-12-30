#include "Bitmap.h"
#include <fstream>
#include <stdexcept>

static int Median(const int *histogram, long long total){
    long long sum = 0;

    for (int i = 0; i < 256; i++){
        sum += histogram[i];

        if (sum * 2 >= total){
            return i;
        }
    }

    return 255;
}

Bitmap::Bitmap(const char *path){
    width = 0;
    height = 0;
    pixels = nullptr;

    if (!Load(path)){
        throw std::runtime_error("Не удалось загрузить");
    }
}

Bitmap::~Bitmap() noexcept{
    delete[] pixels;
}

bool Bitmap::Load(const char *path){
    std::ifstream file(path, std::ios::binary);

    if (!file){
        return false;
    }

    file.read(reinterpret_cast<char *>(&header), sizeof(BMP_Header));

    if (!file || header.signature[0] != 'B' || header.signature[1] != 'M'){
        return false;
    }

    if (header.width <= 0 || header.height <= 0 || header.bits_per_pixel != 24 || header.compression != 0){
        return false;
    }

    file.seekg(header.data_offset, std::ios::beg); 

    if (!file){
        return false;
    }

    width = header.width;
    height = header.height;
    pixels = new Pixel[static_cast<long long>(width) * height];

    int rowSize = (width * 3 + 3) / 4 * 4; 
    unsigned char *row = new unsigned char[rowSize];

    for (int y = 0; y < height; y++){
        file.read(reinterpret_cast<char *>(row), rowSize);

        if (!file){
            delete[] row;
            delete[] pixels;
            pixels = nullptr;
            width = 0;
            height = 0;

            return false;
        }

        for (int x = 0; x < width; x++){
            Pixel &pixel = pixels[static_cast<long long>(y) * width + x];

            pixel.B = row[x * 3];
            pixel.G = row[x * 3 + 1];
            pixel.R = row[x * 3 + 2];

            pixel.Y = 0.2126 * pixel.R + 0.7152 * pixel.G + 0.0722 * pixel.B;
        }
    }

    delete[] row;

    return true;
}

Pixel Bitmap::GetPixel(int x, int y) const{
    if (x < 0 || x >= width || y < 0 || y >= height){
        throw std::out_of_range("Координаты пикселя выходят за границы");
    }

    return pixels[static_cast<long long>(y) * width + x];
}

void Bitmap::GetHistogram(char channel, int *histogram) const{
    if (channel != 'Y' && channel != 'R' && channel != 'G' && channel != 'B'){
        throw std::invalid_argument("Неизвестный канал");
    }

    for (int i = 0; i < 256; i++){
        histogram[i] = 0;
    }

    long long total = static_cast<long long>(width) * height;

    for (long long i = 0; i < total; i++){
        int value;

        if (channel == 'Y'){
            value = static_cast<int>(pixels[i].Y + 0.5);
        }
        else if (channel == 'R'){
            value = pixels[i].R;
        }
        else if (channel == 'G'){
            value = pixels[i].G;
        }
        else{
            value = pixels[i].B;
        }

        histogram[value]++;
    }
}

void Bitmap::CalcExposure(double &mean, int &median) const{
    int histogram[256];
    long long total = static_cast<long long>(width) * height;
    double sum = 0;

    GetHistogram('Y', histogram);

    for (long long i = 0; i < total; i++){
        sum += pixels[i].Y;
    }

    mean = sum / total;
    median = Median(histogram, total);
}

void Bitmap::CalcWhiteBalance(double mean[3], int median[3]) const{
    long long total = static_cast<long long>(width) * height;
    double sum[3] = {0, 0, 0};
    double avg[3];
    double gain[3];

    for (long long i = 0; i < total; i++){
        sum[0] += pixels[i].R;
        sum[1] += pixels[i].G;
        sum[2] += pixels[i].B;
    }

    double target = 0;

    for (int c = 0; c < 3; c++){
        avg[c] = sum[c] / total;

        if (avg[c] > target){
            target = avg[c];
        }
    }

    for (int c = 0; c < 3; c++){
        gain[c] = avg[c] > 0 ? target / avg[c] : 1;
    }

    int histogram[3][256] = {};
    double newSum[3] = {0, 0, 0};

    for (long long i = 0; i < total; i++){
        unsigned char value[3] = {pixels[i].R, pixels[i].G, pixels[i].B};

        for (int c = 0; c < 3; c++){
            int newValue = static_cast<int>(value[c] * gain[c] + 0.5);

            if (newValue > 255){
                newValue = 255;
            }

            histogram[c][newValue]++;
            newSum[c] += newValue;
        }
    }

    for (int c = 0; c < 3; c++){
        mean[c] = newSum[c] / total;
        median[c] = Median(histogram[c], total);
    }
}
