#include "stdio.h"
#include "stdlib.h"
#include "MOGtypes.h"

#include "bitmaps.h"
#include "filehandling.h"

bool Bitmap::B_loadpcx(char *nombre)
{
	FILE *fp;
	unsigned char byte;
	int a,b,c,columnas,filas,contador;
	int offset;

	fp=f1open(nombre,"rb",GAMEDATA);
	if (fp==NULL) {
		ancho=0;
		alto=0;
		image=NULL;
		return 1;
	} /* if */ 

	/* Cabecera: */ 
	if (fgetc(fp)!=10 || fgetc(fp)!=5 || fgetc(fp)!=1) return false;
	if (fgetc(fp)!=8) return false;

	/* Detecta la parte superior de la ventana(inservible!). */ 
	a=fgetc(fp);   
	b=fgetc(fp);
	ancho=a+b*256;
	a=fgetc(fp);
	b=fgetc(fp);
	alto=a+b*256;

	/* Ancho y alto: */ 
	a=fgetc(fp);   
	b=fgetc(fp);
	ancho=a+b*256+1;
	a=fgetc(fp);
	b=fgetc(fp);
	alto=a+b*256+1;
	columnas=ancho;
	filas=alto;

	/* Pasar el relleno de la cabecera PCX. */ 
	for(a=0;a<116;a++) fgetc(fp); 

	/* reservar el espacio requerido: */ 
	image=NULL;
	image=new char[ancho*alto];	
	if (image==NULL) {
		fclose(fp);
		return false;
	} /* if */ 

	/* Cargar imagen: */ 
	offset=0;
	while(offset<ancho*alto) {	
		columnas=ancho;
		while(columnas>0 && offset<ancho*alto) {
			byte=(unsigned char)fgetc(fp);
			if(byte<=192) {
//				if (columnas>1) 
					image[offset++]=byte;
				columnas--;
			} else {
				contador=byte&63; 
				byte=(unsigned char)fgetc(fp);
				for(; contador!=0 && offset<ancho*alto; contador--) {
//					if (columnas>1) 
						image[offset++]=byte; 
					columnas--;
				} /* for */ 
			} /* if */ 
		} /* while */ 
	} /* for */ 

	if (fgetc(fp)!=12) {
		fclose(fp);
//		delete image;
//		image=NULL;
		return false;
	} /* if */ 

	for(c=0;c<768;c++)
		pal[c]=((fgetc(fp))>>2);

	fclose(fp);

	return true;
} /* Bitmap::B_loadpcx */ 

void Bitmap::draw(int x, int y, int sx, int sy, BYTE *screen, int screen_x, int screen_y, int pitch)
{
    if (image == NULL) return;

    unsigned char *img = (unsigned char *)image;

    if (x + ancho < 0 || y + alto < 0 || x >= screen_x || y >= screen_y) return;

    int y_start = (y < 0) ? -y : 0;
    int y_end   = (y + alto > screen_y) ? screen_y - y : alto;

    int x_start = (x < 0) ? -x : 0;
    int x_end   = (x + ancho > screen_x) ? screen_x - x : ancho;

    for (int row = y_start; row < y_end; row++) {
        unsigned char *src = img + row * ancho + x_start;
        BYTE          *dst = screen + (y + row) * pitch + x + x_start;
        for (int col = 0; col < (x_end - x_start); col++) {
            if (src[col]) dst[col] = src[col];
        }
    }
}

void Bitmap::draw_sprite(int x1, int y1, int spx, int spy, int x, int y, int sx, int sy, BYTE *screen, int screen_x, int screen_y, int pitch)
{
    if (image == NULL) return;

    unsigned char *img = (unsigned char *)image;

    // Clip against screen bounds
    if (x + spx < 0 || y + spy < 0 || x >= screen_x || y >= screen_y) return;

    int y_start = (y < 0) ? -y : 0;
    int y_end   = (y + spy > screen_y) ? screen_y - y : spy;

    int x_start = (x < 0) ? -x : 0;
    int x_end   = (x + spx > screen_x) ? screen_x - x : spx;

    for (int row = y_start; row < y_end; row++) {
        unsigned char *src = img + (y1 + row) * ancho + x1 + x_start;
        BYTE          *dst = screen + (y + row) * pitch + x + x_start;
        for (int col = 0; col < (x_end - x_start); col++) {
            if (src[col]) dst[col] = src[col];
        }
    }
}

void Bitmap::draw_sprite_cut(int x1, int y1, int spx, int spy, int x, int y, int sx, int sy, BYTE *screen, int screen_x, int screen_y, int pitch, int cut)
{
    if (image == NULL) return;

    unsigned char *img = (unsigned char *)image;

    int v1 = (cut < 0) ? -cut : 0;
    int v2 = (cut > 0) ?  cut : 0;

    int eff_spy = spy - v1 - v2;
    if (eff_spy <= 0) return;

    int draw_y = y + v1;
    if (draw_y + eff_spy < 0 || draw_y >= screen_y) return;
    if (x + spx < 0 || x >= screen_x) return;

    int y_start = (draw_y < 0) ? -draw_y : 0;
    int y_end   = (draw_y + eff_spy > screen_y) ? screen_y - draw_y : eff_spy;

    int x_start = (x < 0) ? -x : 0;
    int x_end   = (x + spx > screen_x) ? screen_x - x : spx;

    for (int row = y_start; row < y_end; row++) {
        unsigned char *src = img + (y1 + v1 + row) * ancho + x1 + x_start;
        BYTE          *dst = screen + (draw_y + row) * pitch + x + x_start;
        for (int col = 0; col < (x_end - x_start); col++) {
            if (src[col]) dst[col] = src[col];
        }
    }
}


void Bitmap::draw_sprite_mask(BYTE type, int x1, int y1, int spx, int spy, int x, int y, int sx, int sy, BYTE *screen, int screen_x, int screen_y, int pitch)
{
    if (image == NULL) return;

    unsigned char *img = (unsigned char *)image;

    if (x + spx < 0 || y + spy < 0 || x >= screen_x || y >= screen_y) return;

    int y_start = (y < 0) ? -y : 0;
    int y_end   = (y + spy > screen_y) ? screen_y - y : spy;

    int x_start = (x < 0) ? -x : 0;
    int x_end   = (x + spx > screen_x) ? screen_x - x : spx;

    for (int row = y_start; row < y_end; row++) {
        unsigned char *src = img + (y1 + row) * ancho + x1 + x_start;
        BYTE          *dst = screen + (y + row) * pitch + x + x_start;
        for (int col = 0; col < (x_end - x_start); col++) {
            if (src[col]) dst[col] |= type;
        }
    }
}

int Bitmap::coltest(int x1, int y1, int spx, int spy, int x, int y, int sx, int sy, BYTE *screen, int screen_x, int screen_y, int pitch)
{
    if (image == NULL) return 0;

    unsigned char *img = (unsigned char *)image;

    if (x + spx < 0 || y + spy < 0 || x >= screen_x || y >= screen_y) return 0;

    int y_start = (y < 0) ? -y : 0;
    int y_end   = (y + spy > screen_y) ? screen_y - y : spy;
    int x_start = (x < 0) ? -x : 0;
    int x_end   = (x + spx > screen_x) ? screen_x - x : spx;

    // Fast bounding box pre-check: scan col_buffer for any nonzero byte
    // in the bounding box before doing pixel-perfect sprite test
    for (int row = y_start; row < y_end; row++) {
        BYTE *buf = screen + (y + row) * pitch + x + x_start;
        int   width = x_end - x_start;
        // Check 4 bytes at a time
        int   w4 = width >> 2;
        uint32_t *buf32 = (uint32_t*)buf;
        bool any = false;
        for (int i = 0; i < w4; i++) {
            if (buf32[i]) { any = true; break; }
        }
        if (!any) {
            // Check remaining bytes
            for (int i = w4*4; i < width; i++) {
                if (buf[i]) { any = true; break; }
            }
        }
        if (any) goto do_pixel_perfect;
    }
    return 0; // bounding box is empty, skip pixel-perfect entirely

do_pixel_perfect:
    int retval = 0;
    for (int row = y_start; row < y_end; row++) {
        unsigned char *src = img + (y1 + row) * ancho + x1 + x_start;
        BYTE          *dst = screen + (y + row) * pitch + x + x_start;
        for (int col = 0; col < (x_end - x_start); col++) {
            if (src[col]) retval |= dst[col];
        }
        if (retval == 0xFF) return retval;
    }
    return retval;
}

bool Bitmap::to_tile_colision(Bitmap *b,int x1,int y1,int x2,int y2,int dx1,int dy1,int dx2,int dy2,int offs1,int offs2)
{
	int i=0,j=0;
	int dx,dy;
	int xt,yt;
	
	dx=x1-x2;
	dy=y1-y2;

	for(j=0;j<dy1;j++) {
		for(i=0;i<dx1;i++) {
			if (image[offs1+i+j*ancho]!=0) {
				xt=i+dx;
				yt=j+dy;
				if (xt>=0 && xt<dx2 &&
					yt>=0 && yt<dy2) {
					if (b->image[offs2+xt+yt*b->ancho]!=0) {
						return true;
					} /* if */ 
				} /* if */ 
			} /* if */ 
		} /* for */ 
	} /* for */ 

	return false;
} /* ti_tile_colision */ 
