#include "GraphicsPrimitives.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

PIXMAP::PIXMAP(unsigned int _w, unsigned int _h)
{
	w = _w;
	h = _h;
	pixels = new RGBA[w*h];
}
//---------------------------------------------------------------------------------------
PIXMAP::PIXMAP(unsigned int *data, unsigned int _w, unsigned int _h)
{
	w = _w;
	h = _h;
	pixels = new RGBA[w * h];
	int iBytesPerPixel = 4;

	RGBA *curPixel = pixels;


	for (unsigned int uiV = 0; uiV < h; ++uiV)
	{
		// reset coordinate for each row
		unsigned int* pucPixel = &data[uiV * w];

		// read each row of orig image
		for (unsigned int uiH = 0; uiH < w; ++uiH)
		{
			*curPixel++ = RGBA(*pucPixel);
			pucPixel ++;
		}
	}
}
//---------------------------------------------------------------------------------------
PIXMAP::PIXMAP(unsigned char *data, unsigned int _w, unsigned int _h, bool rgbaData)
{
	w = _w;
	h = _h;
	int iBytesPerPixel = 4;
	
	if(!rgbaData)
		iBytesPerPixel = 3;

	pixels = new RGBA [w * h];


	unsigned char *pucPixel;
	RGBA *curPixel = pixels;
	unsigned char alpha;

	for (unsigned int uiV = 0; uiV < h; ++uiV)
	{
		// reset coordinate for each row
		unsigned char* pucPixel = &data[uiV * w * iBytesPerPixel];

		// read each row of orig image
		for (unsigned int uiH = 0; uiH < w; ++uiH)
		{
			if(rgbaData)
				alpha = pucPixel[3];
			else alpha = 255;

			*curPixel++ = RGBA(pucPixel[0], pucPixel[1],pucPixel[2], alpha);
			pucPixel += iBytesPerPixel;
		}
	}
}
//---------------------------------------------------------------------------------------
PIXMAP::~PIXMAP()
{
	Destroy();
}
//---------------------------------------------------------------------------------------
void PIXMAP::Destroy()
{
	delete[] pixels;
	pixels = nullptr;
	w = 0;
	h = 0;
}
//---------------------------------------------------------------------------------------
void PIXMAP::Fill(RGBA color)
{
	for (unsigned int i = 0; i < w*h; i++)
	{
		pixels[i] = color;
	}
	//memset(pixels, color, w * h * sizeof(RGBA));
	//memset(pixels, 255, 640 * 480 * sizeof(Uint32));
}
//---------------------------------------------------------------------------------------
void  PIXMAP::PutPixel(RGBA pix, int x, int y)
{
	pixels[y * w + x] = pix;
}
//---------------------------------------------------------------------------------------
RGBA  PIXMAP::GetPixel(int x, int y)
{
	return pixels[y * w + x];
}
//---------------------------------------------------------------------------------------
void PIXMAP::DrawRect(int _x, int _y, int _w, int _h,RGBA color)
{
	//top and bottom h line
	for (int i = _x; i < _x + _w; i++)
	{
		PutPixel(color, i, _y);
		PutPixel(color, i, _y+_h);
	}
	
	//left and right v lines
	for (int i = _y; i < _y + _h; i++)
	{
		PutPixel(color, _x, i);
		PutPixel(color, _x+_w, i);
	}
}
//---------------------------------------------------------------------------------------
//how much of a width x height picture placed at destX, destY lands on a destW x destH one, 0 = none of it
void PIXMAP::Clip(unsigned int width, unsigned int height,  int destX,  int destY, unsigned int destW, unsigned int destH, int & numHorizPixelsToDraw, int & vertSPanOfPix)
{
	//long long: int + unsigned int turns a negative position into a huge number
	long long left = std::max(0, destX);
	long long top = std::max(0, destY);
	long long right = std::min((long long)destW, (long long)destX + width);
	long long bottom = std::min((long long)destH, (long long)destY + height);

	numHorizPixelsToDraw = (int)std::max(0LL, right - left);
	vertSPanOfPix = (int)std::max(0LL, bottom - top);
}
//---------------------------------------------------------------------------------------
void PIXMAP::Blit(PIXMAP * dest, int _x, int _y)
{
	dest->CopyPixels(pixels, w, h, _x, _y);
}
//---------------------------------------------------------------------------------------
//src is r, g, b, a bytes, the same as RGBA
void PIXMAP::CopyPixels(unsigned char *src, int srcW, int srcH, int x, int y)
{
	CopyPixels((RGBA*)src, srcW, srcH, x, y);
}
//---------------------------------------------------------------------------------------
void PIXMAP::CopyPixels(RGBA *src, int srcW, int srcH, int x, int y)
{
	if (srcW <= 0 || srcH <= 0)
		return;

	int numHorizPixelsToDraw;
	int vertSPanOfPix;
	Clip(srcW, srcH, x, y, w, h, numHorizPixelsToDraw, vertSPanOfPix);
	if (numHorizPixelsToDraw == 0 || vertSPanOfPix == 0)
		return;//way off screen

	//what hangs off the left and top is skipped in the source
	size_t srcX = x < 0 ? -(long long)x : 0;
	size_t srcY = y < 0 ? -(long long)y : 0;
	size_t destX = std::max(0, x);
	size_t destY = std::max(0, y);
	const RGBA *from = &src[srcY * srcW + srcX];
	RGBA *to = &pixels[destY * w + destX];
	size_t rowBytes = numHorizPixelsToDraw * sizeof(RGBA);

	//both as wide as whats drawn: the rows are back to back, so its one copy
	if ((unsigned int)srcW == w && numHorizPixelsToDraw == srcW)
	{
		std::memcpy((void*)to, from, rowBytes * vertSPanOfPix);
		return;
	}
	for (int row = 0; row < vertSPanOfPix; row++)
	{
		std::memcpy((void*)to, from, rowBytes);
		from += srcW;
		to += w;
	}
}
//---------------------------------------------------------------------------------------
void PIXMAP::Clear()
{
	std::memset(pixels, 0, GetSize());
}
//---------------------------------------------------------------------------------------
unsigned char * PIXMAP::GetRawPixelCopy()
{
	unsigned char *retPixels = new unsigned char[w * h * 4];
	std::memcpy(retPixels, pixels, GetSize());
	return retPixels;
}
//---------------------------------------------------------------------------------------
PIXMAP* PIXMAP::GetScaledCopy(unsigned int Width, unsigned int Height)
{
	PIXMAP *dest = new PIXMAP(Width, Height);
	DrawScaledCopy(dest, 0, 0, Width, Height);
	return dest;
}
//---------------------------------------------------------------------------------------
PIXMAP* PIXMAP::GetSmoothScaledCopy(unsigned int Width, unsigned int Height)
{
	//only shrinking has pixels to average
	if (Width == 0 || Height == 0 || Width > w || Height > h)
		return GetScaledCopy(Width, Height);

	PIXMAP *dest = new PIXMAP(Width, Height);
	std::vector<unsigned int> sums(Width * 4);
	for (unsigned int y = 0; y < Height; y++)
	{
		//the rows of the original that this row covers
		unsigned int top = (unsigned int)((unsigned long long)y * h / Height);
		unsigned int bottom = (unsigned int)((unsigned long long)(y + 1) * h / Height);
		std::fill(sums.begin(), sums.end(), 0);
		for (unsigned int srcY = top; srcY < bottom; srcY++)
		{
			const RGBA *src = &pixels[(size_t)srcY * w];
			unsigned int srcX = 0;
			unsigned int *sum = &sums[0];
			for (unsigned int x = 0; x < Width; x++, sum += 4)
			{
				unsigned int right = (unsigned int)((unsigned long long)(x + 1) * w / Width);
				for (; srcX < right; srcX++, src++)
				{
					sum[0] += src->r;
					sum[1] += src->g;
					sum[2] += src->b;
					sum[3] += src->a;
				}
			}
		}
		RGBA *out = &dest->pixels[(size_t)y * Width];
		for (unsigned int x = 0; x < Width; x++, out++)
		{
			unsigned int left = (unsigned int)((unsigned long long)x * w / Width);
			unsigned int right = (unsigned int)((unsigned long long)(x + 1) * w / Width);
			unsigned int count = (right - left) * (bottom - top);
			unsigned int *sum = &sums[x * 4];
			*out = RGBA(sum[0] / count, sum[1] / count, sum[2] / count, sum[3] / count);
		}
	}
	return dest;
}
//---------------------------------------------------------------------------------------
void PIXMAP::Scale(unsigned int Width, unsigned int Height)
{
	PIXMAP *scaledCopy = GetScaledCopy(Width, Height);
	std::swap(pixels, scaledCopy->pixels);
	w = Width;
	h = Height;
	delete scaledCopy;
}
//---------------------------------------------------------------------------------------
//goes over the pixels drawn, not the original's: a huge picture costs no more than a small one
void PIXMAP::DrawScaledCopy(PIXMAP *dest, int xPos, int yPos, unsigned int Width, unsigned int Height)
{
	if (w == 0 || h == 0 || Width == 0 || Height == 0)
		return;

	//the part that lands on dest
	int left = std::max(0, xPos);
	int top = std::max(0, yPos);
	int right = (int)std::min((long long)dest->w, (long long)xPos + Width);
	int bottom = (int)std::min((long long)dest->h, (long long)yPos + Height);
	if (left >= right || top >= bottom)
		return;//way off screen

	//which pixel of the original each column shows, the same for every row
	std::vector<unsigned int> srcX(right - left);
	for (int x = left; x < right; x++)
		srcX[x - left] = (unsigned int)((unsigned long long)(x - xPos) * w / Width);

	for (int y = top; y < bottom; y++)
	{
		const RGBA *src = &pixels[(size_t)((unsigned long long)(y - yPos) * h / Height) * w];
		RGBA *out = &dest->pixels[(size_t)y * dest->w + left];
		for (size_t x = 0; x < srcX.size(); x++)
			out[x] = src[srcX[x]];
	}
}
//---------------------------------------------------------------------------------------
void PIXMAP::DrawScaledCopyForScreenSaver(PIXMAP *dest, int xPos, int yPos, unsigned int Width, unsigned int Height)
{
	int numHorizPixelsToDraw = w, vertSPanOfPix = h;
	
	//if (xPos > dest->w || yPos > dest->h)
	//	return;

	int startX = 0;
	int startY = 0;

	Clip(w, h, xPos, yPos, dest->w, dest->h, numHorizPixelsToDraw, vertSPanOfPix);
	if (xPos < 0)
	{
		if (xPos + Width < 0)
			return;//way off screen
		else if (xPos < 0 && xPos+Width > 0)
		{
			//flip the neg start pixel location to pos
			startX = xPos*=-1;
			xPos = 0;
		}
	}
	
	if (yPos < 0)
	{
		if (yPos + Height < 0)
			return;//way off screen
		else if (yPos < 0 && yPos+Height > 0)
		{
			//flip the neg start pixel location to pos
			startY = yPos*=-1;
			yPos = 0;
		}
	}

	double _stretch_factor_x = (static_cast<double>(Width) / static_cast<double>(numHorizPixelsToDraw));
	double _stretch_factor_y = (static_cast<double>(Height) / static_cast<double>(vertSPanOfPix));
	//double _stretch_factor_x = (static_cast<double>(Width) / static_cast<double>(w));
	//double _stretch_factor_y = (static_cast<double>(Height) / static_cast<double>(h));
	int newPixLoc = 0;
	unsigned int destX;
	unsigned int destY;
	RGBA *curPixel;

	for (int y = startY; y < vertSPanOfPix; y++) //Run across all Y pixels.
		for (int x = startX; x < numHorizPixelsToDraw; x++) //Run across all X pixels.
			for (int o_y = 0; o_y < _stretch_factor_y; ++o_y) //Draw _stretch_factor_y pixels for each Y pixel.
				for (int o_x = 0; o_x < _stretch_factor_x; ++o_x) //Draw _stretch_factor_x pixels for each X pixel.
				{
					//unsigned int destX =  xPos + (_stretch_factor_x * x);
					//unsigned int destY =  yPos + (_stretch_factor_y * y);
					destX = xPos + ((_stretch_factor_x * x) + o_x);
					destY = yPos + ((_stretch_factor_y * y) + o_y);
					
					if(destX > dest->w || destY > dest->h || destX < 0 || destY < 0)
						continue;
					
					curPixel = &pixels[y * w + x];
					
					newPixLoc = destY * dest->w + destX;
					if(newPixLoc < dest->GetNumPixels()-1)
						dest->pixels[newPixLoc] = *curPixel;
						//std::memcpy(curPixel, &dest->pixels[destY * dest->w + destX], _stretch_factor_x * sizeof(RGBA));
				}
}
//---------------------------------------------------------------------------------------
void WriteToTextFile(PIXMAP *screen)
{
	FILE *ptr_file = fopen("example.txt", "w");
	for (int y = 0; y < 480; y++)
	{
		for (int x = 0; x < 640; x++) {
			fprintf(ptr_file, "(%i,%i,%i)", screen->pixels[y * 640 + x].r, screen->pixels[y * 640 + x].g, screen->pixels[y * 640 + x].b);
		}
		fprintf(ptr_file, "\n");
	}
	fclose(ptr_file);
}
