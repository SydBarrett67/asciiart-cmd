#define STB_IMAGE_IMPLEMENTATION
#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <iostream>
#include <vector>
#include "stb_image.h"
#include "stb_image_write.h"
#include "stb_truetype.h"
#include <string>

struct pixel {
	unsigned char r;
	unsigned char g;
	unsigned char b;
};

struct glyph {

	unsigned char* bm;
	int width;
	int height;
	int xOff;
	int yOff;
};

struct fontData {
    stbtt_fontinfo info;
    unsigned char* buffer;
};

char charset[10] = {' ','.',':','-','=','+','*','#','%','@'};

std::vector<pixel> readFile(unsigned char* data, int width, int height);
void drawPixels(std::vector<pixel> pxls, int width, int height); 
char mapChar(pixel pxls);
fontData loadFont(const char* PATH);
std::vector<glyph> getGlyphs(fontData data, std::vector<char> ascii);
void writeFile(const char* outPath, std::vector<glyph> glyphs, int width, int height);
void drawAscii(std::vector<char> ascii, std::vector<pixel> pxls, int width, int height, int res, bool inColor);


int main(int argc, char*  argv[]) {

	const char* path = argv[1]; 

	int res = 15;
	if (argc > 2) res = std::stoi(argv[2]);


	const char* outPath;
	bool inColor = false, outMode=false;
	for (int i=0;i<argc;i++) {
		if (std::string(argv[i]) == "-col") inColor=true;
		if (std::string(argv[i]) == "-o") { outMode=true; outPath=argv[i+1]; }
	}

	int width, height, channels;
	unsigned char* data = stbi_load(path, &width, &height, &channels, 3);
	
	std::vector<pixel> pxls = readFile(data, width, height);	

	std::vector<char> ascii;
	for (int i=0;i<height/2;i++) {
		for (int j=0;j<width;j++) {
			int index = (i * width + j);
			char c = mapChar(pxls.at(index));

			ascii.push_back(c);
		}
	}

	drawAscii(ascii, pxls, width, height, res, inColor);


	if (outMode) {
		const char* FONT_PATH = "/usr/share/fonts/TTF/JetBrainsMonoNLNerdFontMono-Regular.ttf";
		fontData font = loadFont(FONT_PATH);
		std::vector<glyph> gs = getGlyphs(font, ascii);
		writeFile(outPath, gs, width, height);
	}

	stbi_image_free(data);

	std::cout << "Exiting program..." << std::endl;
	return 0;
}


std::vector<pixel> readFile(unsigned char* data, int width, int height) {

	std::vector<pixel> res;

	for (int y=0;y<height;y+=2) {
		for (int x=0;x<width;x++) {
			int index = (y * width + x) * 3;
			unsigned char r = data[index];
			unsigned char g = data[index+1];
			unsigned char b = data[index+2];

			pixel px = {r, g, b};
			res.push_back(px);
		}
	}


	return res;
}


char mapChar(pixel px) {

	int lum = (0.299*px.r + 0.587*px.g + 0.114*px.b) / 25.5; 

	return charset[lum];
}

std::string getColorCode(pixel px) {

	std::string res = "\033[38;2;" + std::to_string(px.r) + ";" + std::to_string(px.g) + ";" + std::to_string(px.b) + "m";

	return res;
}


std::vector<glyph> getGlyphs(fontData data, std::vector<char> ascii) {

	std::vector<glyph> glyphs;

	for (char c : ascii) {

		float scale = stbtt_ScaleForPixelHeight(&data.info, 16.0f);
		int width, height, xoff, yoff;
		unsigned char* bm =  stbtt_GetCodepointBitmap(&data.info, scale, scale, c, &width, &height, &xoff, &yoff);

		glyphs.push_back({bm, width, height, xoff, yoff});
	}

	return glyphs;
}

fontData loadFont(const char* PATH) {

	FILE* fontFile = fopen(PATH, "rb");

	fseek(fontFile, 0, SEEK_END);
	long size = ftell(fontFile);
	fseek(fontFile, 0, SEEK_SET);

	unsigned char* fontBuffer = new unsigned char[size];

	fread(fontBuffer, size, 1, fontFile);

	fclose(fontFile);

	stbtt_fontinfo font;
	stbtt_InitFont(&font, fontBuffer, 0);
	
	fontData res = {font, fontBuffer};

	return res;
}

void writeFile(char const* outPath, std::vector<glyph> glyphs, int width, int height) {
	
	int gWidth = width*glyphs.at(0).width;
	int gHeight = height*glyphs.at(0).height;

	unsigned char* buffer = new unsigned char[gWidth * gHeight * 3];


	for (int i=0, g1=0;i<height;i+=glyphs.at(0).height, g1++) {
		for (int j=0;j<width;j+=glyphs.at(0).width) {

			glyph g = glyphs.at(g1);

			for (int by=0;by<g.height;by++) {
				for (int bx=0;bx<g.width;bx++) {
					int gx = j + bx;
                        	        int gy = i + by;
                	                unsigned char val = g.bm[by * g.width + bx];
        	                        buffer[(gy * gWidth + gx) * 3] = val;
	                                buffer[(gy * gWidth + gx) * 3 + 1] = val;
	                                buffer[(gy * gWidth + gx) * 3 + 2] = val;
				}
			}
		}
	
	}

	std::cout << "w: " << width << " h: " << height << " gw: " << glyphs.at(0).width << " gh: " << glyphs.at(0).height << std::endl;
	int res = stbi_write_jpg(outPath, width*glyphs.at(0).width, height*glyphs.at(0).height, 3, buffer, 50);
	std::cout << "outPath: " << outPath << std::endl;
	std::cout << "Status: " << res;
//	int stbi_write_jpg(char const *filename, int x, int y, int comp, const void *data, int quality);
}


void drawAscii(std::vector<char> ascii, std::vector<pixel> pxls, int width, int height, int res, bool inColor) {
	
	for (int y=0;y<height/2;y+=res) {
		for (int x=0;x<width;x+=res) {
			int index = (y * width + x);
 			if (inColor) std::cout << getColorCode(pxls.at(index)) << ascii.at(index) << "\033[0m";
			else std::cout << ascii.at(index);
		}
		std::cout << std::endl;
	}
}
