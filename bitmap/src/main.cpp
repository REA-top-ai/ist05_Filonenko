#include <iostream>
#include <exception>
#include "Bitmap.h"

int main(int argc, char **argv){
    if (argc < 2){
        std::cout << "Укажите путь к BMP-файлу\n";
        return 1;
    }
    try{
        const char *path = argv[1];

        Bitmap image(path);

        std::cout << "2b headers.bitmap_signature : " << image.header.signature[0] << image.header.signature[1] << "\n";
        std::cout << "4b headers.bitmap_file_size : " << image.header.file_size << "\n";
        std::cout << "4b headers.bitmap_data_offset : " << image.header.data_offset << "\n";
        std::cout << "4b headers.bitmap_info_header_size : " << image.header.info_header_size << "\n";
        std::cout << "4b headers.bitmap_width : " << image.header.width << "\n";
        std::cout << "4b headers.bitmap_height : " << image.header.height << "\n";
        std::cout << "2b headers.bitmap_planes : " << image.header.planes << "\n";
        std::cout << "2b headers.bitmap_bits_per_pixel : " << image.header.bits_per_pixel << "\n";
        std::cout << "4b headers.bitmap_compression : " << image.header.compression << "\n";
        std::cout << "4b headers.bitmap_image_size : " << image.header.image_size << "\n";
        std::cout << "4b headers.bitmap_XpixelsPerM : " << image.header.x_pixels_per_m << "\n";
        std::cout << "4b headers.bitmap_YpixelsPerM : " << image.header.y_pixels_per_m << "\n";
        std::cout << "4b headers.bitmap_ColorsUsed : " << image.header.colors_used << "\n";
        std::cout << "4b headers.bitmap_ColorsImportant : " << image.header.colors_important << "\n";

        Pixel leftBottom = image.GetPixel(0, 0);
        Pixel rightBottom = image.GetPixel(image.width - 1, 0);
        Pixel leftTop = image.GetPixel(0, image.height - 1);
        Pixel rightTop = image.GetPixel(image.width - 1, image.height - 1);

        std::cout << "Левый нижний: R: " << static_cast<int>(leftBottom.R) << " G: " << static_cast<int>(leftBottom.G) << " B: " << static_cast<int>(leftBottom.B) << " Y: " << leftBottom.Y << "\n";
        std::cout << "Правый нижний: R: " << static_cast<int>(rightBottom.R) << " G: " << static_cast<int>(rightBottom.G) << " B: " << static_cast<int>(rightBottom.B) << " Y: " << rightBottom.Y << "\n";
        std::cout << "Левый верхний: R: " << static_cast<int>(leftTop.R) << " G: " << static_cast<int>(leftTop.G) << " B: " << static_cast<int>(leftTop.B) << " Y: " << leftTop.Y << "\n";
        std::cout << "Правый верхний: R: " << static_cast<int>(rightTop.R) << " G: " << static_cast<int>(rightTop.G) << " B: " << static_cast<int>(rightTop.B) << " Y: " << rightTop.Y << "\n";

        double mean;
        int median;
        image.CalcExposure(mean, median);

        std::cout << "Экспозиция: Mean: " << mean << " Median: " << median << "\n";

        double wbMean[3];
        int wbMedian[3];
        image.CalcWhiteBalance(wbMean, wbMedian);

        std::cout << "Баланс белого:\n";
        std::cout << "R: Mean: " << wbMean[0] << " Median: " << wbMedian[0] << "\n";
        std::cout << "G: Mean: " << wbMean[1] << " Median: " << wbMedian[1] << "\n";
        std::cout << "B: Mean: " << wbMean[2] << " Median: " << wbMedian[2] << "\n";
    }
    catch (const std::exception &error){
        std::cout << "Ошибка: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
