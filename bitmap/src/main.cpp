#include <iostream>
#include <fstream>

#pragma pack(push, 1)
struct BMP_Header {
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

static bool load_file_bytes(const char* path, char* buffer, int size, int offset = 0) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { return false; }
    file.seekg(offset);
    file.read(buffer, size);
    return file.gcount() == size;
}

int main(const int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "image.bmp";

    BMP_Header headers;

    if (!load_file_bytes(path, reinterpret_cast<char*>(&headers), sizeof(BMP_Header))) {
        std::cout << "Невозможно открыть файл " << path << '\n';
        return 1;
    }

    if (headers.signature[0] != 'B' || headers.signature[1] != 'M') {
        std::cout << "Это не BMP файл\n";
        return 1;
    }

    std::cout << "2b headers.bitmap_signature : " << headers.signature[0] << headers.signature[1] << "\n";
    std::cout << "4b headers.bitmap_file_size : " << headers.file_size << '\n';
    std::cout << "4b headers.bitmap_data_offset : " << headers.data_offset << '\n';
    std::cout << "4b headers.bitmap_info_header_size : " << headers.info_header_size << '\n';
    std::cout << "4b headers.bitmap_width : " << headers.width << '\n';
    std::cout << "4b headers.bitmap_height : " << headers.height << '\n';
    std::cout << "2b headers.bitmap_planes : " << headers.planes << '\n';
    std::cout << "2b headers.bitmap_bits_per_pixel : " << headers.bits_per_pixel << '\n';
    std::cout << "4b headers.bitmap_compression : " << headers.compression << '\n';
    std::cout << "4b headers.bitmap_image_size : " << headers.image_size << '\n';
    std::cout << "4b headers.bitmap_XpixelsPerM : " << headers.x_pixels_per_m << '\n';
    std::cout << "4b headers.bitmap_YpixelsPerM : " << headers.y_pixels_per_m << '\n';
    std::cout << "4b headers.bitmap_ColorsUsed : " << headers.colors_used << '\n';
    std::cout << "4b headers.bitmap_ColorsImportant : " << headers.colors_important << '\n';

    int row_size = (headers.width * 24 + 31) / 32 * 4;

    unsigned char pixel[3]; 

    load_file_bytes(path, reinterpret_cast<char*>(pixel), 3, headers.data_offset);
    std::cout << "Левый нижний:\n";
    std::cout << "R: " << (int)pixel[2] << " G: " << (int)pixel[1] << " B: " << (int)pixel[0] << '\n';

    load_file_bytes(path, reinterpret_cast<char*>(pixel), 3, headers.data_offset + (headers.width - 1) * 3);
    std::cout << "Правый нижний:\n";
    std::cout << "R: " << (int)pixel[2] << " G: " << (int)pixel[1] << " B: " << (int)pixel[0] << '\n';

    load_file_bytes(path, reinterpret_cast<char*>(pixel), 3, headers.data_offset + (headers.height - 1) * row_size);
    std::cout << "Левый верхний:\n";
    std::cout << "R: " << (int)pixel[2] << " G: " << (int)pixel[1] << " B: " << (int)pixel[0] << '\n';

    load_file_bytes(path, reinterpret_cast<char*>(pixel), 3, headers.data_offset + (headers.height - 1) * row_size + (headers.width - 1) * 3);
    std::cout << "Правый верхний:\n";
    std::cout << "R: " << (int)pixel[2] << " G: " << (int)pixel[1] << " B: " << (int)pixel[0] << '\n';

    return 0;
}




