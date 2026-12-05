
/*
*   This file is part of Luma3DS
*   Copyright (C) 2016-2020 Aurora Wright, TuxSH
*
*   This program is free software: you can redistribute it and/or modify
*   it under the terms of the GNU General Public License as published by
*   the Free Software Foundation, either version 3 of the License, or
*   (at your option) any later version.
*
*   This program is distributed in the hope that it will be useful,
*   but WITHOUT ANY WARRANTY; without even the implied warranty of
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*   GNU General Public License for more details.
*
*   You should have received a copy of the GNU General Public License
*   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*
*   Additional Terms 7.b and 7.c of GPLv3 apply to this file:
*       * Requiring preservation of specified reasonable legal notices or
*         author attributions in that material or in the Appropriate Legal
*         Notices displayed by works containing it.
*       * Prohibiting misrepresentation of the origin of that material,
*         or requiring that modified versions of such material be marked in
*         reasonable ways as different from the original version.
*/

#include <3ds.h>
#include <stdarg.h>
#include "fmt.h"
#include "draw.h"
#include "IndexGlyphs.h"
#include "font.h"
#include "hangul_font.generated.h"
#include "utils.h"
#include "csvc.h"

static u32 gpuSavedFramebufferAddr1, gpuSavedFramebufferAddr2, gpuSavedFramebufferFormat, gpuSavedFramebufferStride;
static u32 framebufferCacheSize;
static void *framebufferCache;
static RecursiveLock lock;

void Draw_Init(void)
{
   RecursiveLock_Init(&lock);
}

void Draw_Lock(void)
{
   RecursiveLock_Lock(&lock);
}

void Draw_Unlock(void)
{
   RecursiveLock_Unlock(&lock);
}

/* Modified for the Korean Wumiibo fork: bounded UTF-8/UTF-16 drawing. */
static void PutPixel(u32 x, u32 y, u16 color)
{
   if(x >= SCREEN_BOT_WIDTH || y >= SCREEN_BOT_HEIGHT) return;
   u16 *const fb = (u16 *)FB_BOTTOM_VRAM_ADDR;
   fb[x * SCREEN_BOT_HEIGHT + SCREEN_BOT_HEIGHT - y - 1] = color;
}

void Draw_DrawCharacter(u32 posX, u32 posY, u32 color, char character)
{
   unsigned char c = (unsigned char)character;
   if(c >= sizeof(font) / 10) c = '?';
   for(u32 y = 0; y < 10; y++)
      for(u32 x = 0; x < 6; x++)
         PutPixel(posX + x, posY + y, (font[c * 10 + y] & (1u << (6 - x))) ? color : COLOR_BLACK);
}

static const uint16_t* KoreanGlyph(uint32_t cp)
{
   if(cp >= 0xAC00 && cp <= 0xD7A3) return hangul_syllables[cp - 0xAC00];
   if(cp >= 0x3131 && cp <= 0x318E) return hangul_jamo[cp - 0x3131];
   return NULL;
}

static unsigned GlyphWidth(uint32_t cp) { return KoreanGlyph(cp) ? 16 : 6; }

static void DrawCodepoint(u32 x, u32 y, u32 color, uint32_t cp)
{
   const uint16_t *glyph = KoreanGlyph(cp);
   if(!glyph) {
      Draw_DrawCharacter(x, y + 3, color, cp < 128 ? (char)cp : '?');
      return;
   }
   for(u32 row = 0; row < 16; row++)
      for(u32 col = 0; col < 16; col++)
         PutPixel(x + col, y + row, (glyph[row] & (0x8000u >> col)) ? color : COLOR_BLACK);
}

/* Reject overlong sequences and surrogates; never read beyond a terminating NUL. */
static uint32_t NextUtf8(const unsigned char **cursor)
{
   const unsigned char *p = *cursor;
   uint32_t cp = *p++;
   unsigned remaining;
   if(cp < 0x80) { *cursor = p; return cp; }
   if(cp >= 0xC2 && cp <= 0xDF) { cp &= 0x1F; remaining = 1; }
   else if(cp >= 0xE0 && cp <= 0xEF) { cp &= 0x0F; remaining = 2; }
   else if(cp >= 0xF0 && cp <= 0xF4) { cp &= 0x07; remaining = 3; }
   else { *cursor = p; return '?'; }
   unsigned total = remaining;
   const unsigned char *q = p;
   while(remaining--) {
      if((*q & 0xC0) != 0x80) { *cursor = p; return '?'; }
      cp = (cp << 6) | (*q++ & 0x3F);
   }
   *cursor = q;
   if((total == 2 && cp < 0x800) || (total == 3 && cp < 0x10000) ||
      (cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) return '?';
   return cp;
}

static bool PlaceCodepoint(u32 start, u32 *x, u32 *y, u32 color, uint32_t cp, bool wrap)
{
   if(cp == '\n') {
      if(!wrap) return false;
      *x = start; *y += SPACING_Y; return *y + 16 <= SCREEN_BOT_HEIGHT;
   }
   if(cp == '\t') cp = ' ';
   unsigned width = GlyphWidth(cp);
   if(*x + width > SCREEN_BOT_WIDTH) {
      if(!wrap) return false;
      *x = start; *y += SPACING_Y;
   }
   if(*x + width > SCREEN_BOT_WIDTH || *y + 16 > SCREEN_BOT_HEIGHT) return false;
   DrawCodepoint(*x, *y, color, cp);
   *x += width;
   return true;
}

static u32 DrawUtf8(u32 x, u32 y, u32 color, const char *string, bool wrap)
{
   if(!string || x >= SCREEN_BOT_WIDTH) return y;
   const unsigned char *p = (const unsigned char*)string;
   u32 start = x;
   while(*p) {
      uint32_t cp = NextUtf8(&p);
      if(!PlaceCodepoint(start, &x, &y, color, cp, wrap)) break;
   }
   return y;
}

u32 Draw_DrawString(u32 x, u32 y, u32 color, const char *string)
{
   return DrawUtf8(x, y, color, string, true);
}

u32 Draw_DrawStringClipped(u32 x, u32 y, u32 color, const char *string)
{
   return DrawUtf8(x, y, color, string, false);
}

void Draw_DrawStringBounded(u32 x,u32 y,u32 color,const char* str,u32 right){
   if(!str||y+16>SCREEN_BOT_HEIGHT)return;
   if(right>SCREEN_BOT_WIDTH)right=SCREEN_BOT_WIDTH;
   const unsigned char* p=(const unsigned char*)str;
   while(*p){
      uint32_t cp=NextUtf8(&p);unsigned w=GlyphWidth(cp);
      if(x+w>right)break;
      DrawCodepoint(x,y,color,cp);x+=w;
   }
}
void Draw_DrawIndexGlyph(u32 x,u32 y,u32 color,unsigned group){
   if(group>=INDEX_GLYPH_COUNT)return;
   for(unsigned r=0;r<INDEX_GLYPH_SIDE;++r)
      for(unsigned c=0;c<INDEX_GLYPH_SIDE;++c)
         if(index_glyphs[group][r]&(1u<<(INDEX_GLYPH_SIDE-1-c)))PutPixel(x+c,y+r,color);
}
void Draw_DrawSmallString(u32 x,u32 y,u32 color,const char* str){
   if(!str||y+12>SCREEN_BOT_HEIGHT)return;
   const unsigned char* p=(const unsigned char*)str;
   while(*p){
      uint32_t cp=NextUtf8(&p);const uint16_t* g=KoreanGlyph(cp);
      if(g){
         if(x+16>SCREEN_BOT_WIDTH)return;
         // Keep the full horizontal glyph and combine source rows instead of
         // dropping thin strokes with nearest-neighbour downsampling.
         for(unsigned r=0;r<12;++r){
            uint16_t bits=0;
            for(unsigned rr=r*16/12;rr<(r+1)*16/12;++rr)bits|=g[rr];
            for(unsigned c=0;c<16;++c)PutPixel(x+c,y+r,(bits&(0x8000u>>c))?color:COLOR_BLACK);
         }
         x+=16;
      }else{
         if(x+6>SCREEN_BOT_WIDTH)return;
         Draw_DrawCharacter(x,y+1,color,cp<128?(char)cp:'?');x+=6;
      }
   }
}
u32 Draw_DrawString16(u32 x, u32 y, u32 color, uint16_t *string)
{
   if(!string) return y;
   u32 start = x;
   while(*string) {
      uint32_t cp = *string++;
      if(cp >= 0xD800 && cp <= 0xDBFF && *string >= 0xDC00 && *string <= 0xDFFF)
         cp = 0x10000 + ((cp - 0xD800) << 10) + (*string++ - 0xDC00);
      if(!PlaceCodepoint(start, &x, &y, color, cp, true)) break;
   }
   return y;
}

u32 Draw_DrawFormattedString(u32 posX, u32 posY, u32 color, const char *fmt, ...)
{
   char buf[DRAW_MAX_FORMATTED_STRING_SIZE + 1];
   va_list args;
   va_start(args, fmt);
   vsprintf(buf, fmt, args);
   va_end(args);
   return Draw_DrawString(posX, posY, color, buf);
}

void Draw_FillFramebuffer(u32 value)
{
   memset(FB_BOTTOM_VRAM_ADDR, value, FB_BOTTOM_SIZE);
}

void Draw_ClearFramebuffer(void)
{
   Draw_FillFramebuffer(0);
}

Result Draw_AllocateFramebufferCache(u32 size)
{
   // Can't use fbs in FCRAM when Home Menu is active (AXI config related maybe?)
   u32 addr = 0x0D000000;
   u32 tmp;

   size = (size + 0xFFF) >> 12 << 12; // round-up

   if (framebufferCache != NULL)
      __builtin_trap();

   Result res = svcControlMemoryEx(&tmp, addr, 0, size, MEMOP_ALLOC, MEMREGION_SYSTEM | MEMPERM_READWRITE, true);
   if (R_FAILED(res))
   {
        framebufferCache = NULL;
        framebufferCacheSize = 0;
   }
    else
    {
        framebufferCache = (u32 *)addr;
        framebufferCacheSize = size;
    }

    return res;
}

void Draw_FreeFramebufferCache(void)
{
    u32 tmp;
    if (framebufferCache != NULL)
        svcControlMemory(&tmp, (u32)framebufferCache, 0, framebufferCacheSize, MEMOP_FREE, 0);
    framebufferCacheSize = 0;
    framebufferCache = NULL;
}

void *Draw_GetFramebufferCache(void)
{
    return framebufferCache;
}

u32 Draw_GetFramebufferCacheSize(void)
{
    return framebufferCacheSize;
}

u32 Draw_SetupFramebuffer(void)
{
   while((GPU_PSC0_CNT | GPU_PSC1_CNT | GPU_TRANSFER_CNT | GPU_CMDLIST_CNT) & 1);

   Draw_FlushFramebuffer();
   memcpy(framebufferCache, FB_BOTTOM_VRAM_ADDR, FB_BOTTOM_SIZE);
   Draw_ClearFramebuffer();
   Draw_FlushFramebuffer();

   u32 format = GPU_FB_BOTTOM_FMT;

   gpuSavedFramebufferAddr1 = GPU_FB_BOTTOM_ADDR_1;
   gpuSavedFramebufferAddr2 = GPU_FB_BOTTOM_ADDR_2;
   gpuSavedFramebufferFormat = format;
   gpuSavedFramebufferStride = GPU_FB_BOTTOM_STRIDE;

   format = (format & ~7) | GSP_RGB565_OES;
   format |= 3 << 8; // set VRAM bits

   GPU_FB_BOTTOM_ADDR_1 = GPU_FB_BOTTOM_ADDR_2 = FB_BOTTOM_VRAM_PA;
   GPU_FB_BOTTOM_FMT = format;
   GPU_FB_BOTTOM_STRIDE = 240 * 2;

   return framebufferCacheSize;
}

void Draw_RestoreFramebuffer(void)
{
   memcpy(FB_BOTTOM_VRAM_ADDR, framebufferCache, FB_BOTTOM_SIZE);
   Draw_FlushFramebuffer();

   GPU_FB_BOTTOM_ADDR_1 = gpuSavedFramebufferAddr1;
   GPU_FB_BOTTOM_ADDR_2 = gpuSavedFramebufferAddr2;
   GPU_FB_BOTTOM_FMT = gpuSavedFramebufferFormat;
   GPU_FB_BOTTOM_STRIDE = gpuSavedFramebufferStride;
}

void Draw_FlushFramebuffer(void)
{
   svcFlushProcessDataCache(CUR_PROCESS_HANDLE, (u32)FB_BOTTOM_VRAM_ADDR, FB_BOTTOM_SIZE);
}