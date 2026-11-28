/* stb_image nur für JPEG und ohne stdio, damit die Exe klein bleibt und keine weiteren CRT-Importe braucht. */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "stb_image.h"
