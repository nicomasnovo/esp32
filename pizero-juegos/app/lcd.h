//
// Pantalla 3.5" ILI9486 por SPI (palabras de 16 bits), 480x320 apaisada.
//
#ifndef _lcd_h
#define _lcd_h

#include <circle/spimaster.h>
#include <circle/gpiopin.h>
#include <circle/chargenerator.h>
#include <circle/types.h>

#define LCD_W		480
#define LCD_H		320
#define LCD_CS		0		// SPI CE0
#define LCD_SPI_CLOCK	16000000
#define PIN_DC		24
#define PIN_RESET	25

static constexpr u16 RGB (unsigned r, unsigned g, unsigned b)
{
	return (u16) (((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

static const u16 RED	= RGB (0xb3, 0x12, 0x2a);
static const u16 DEEP	= RGB (0x6e, 0x08, 0x18);
static const u16 SUN	= RGB (0xff, 0xc7, 0x2c);
static const u16 WHITE	= RGB (0xff, 0xff, 0xff);
static const u16 INK	= RGB (0x1d, 0x10, 0x13);
static const u16 DIM	= RGB (0xd0, 0x80, 0x8c);

class CLcd
{
public:
	CLcd (CSPIMaster *pSPI);
	void Init (void);

	void Fill (int x, int y, int w, int h, u16 color);
	void Circle (int cx, int cy, int r, u16 color);
	void Line (int x0, int y0, int x1, int y1, int thick, u16 color);

	unsigned TextW (const char *s, unsigned scale);
	unsigned TextH (unsigned scale);
	void Text (int x, int y, const char *s, unsigned scale, u16 fg, u16 bg);
	void TextC (int cx, int y, const char *s, unsigned scale, u16 fg, u16 bg);	// centrado
	void Button (int x, int y, int w, int h, const char *label, unsigned scale, u16 bg, u16 fg);

	// Una fila de w pixeles en (x, y): fondo bg, con [a0, a1) en color a y, encima, [b0, b1) en color b
	// (posiciones relativas a x). Sirve para dibujar formas que cambian en cada cuadro sin parpadeo.
	void Row (int x, int y, int w, int a0, int a1, u16 a, int b0, int b1, u16 b, u16 bg);

private:
	void Cmd (u8 c, const u8 *pData = 0, unsigned n = 0);
	void Window (int x0, int y0, int x1, int y1);

	CSPIMaster *m_pSPI;
	CGPIOPin m_DC;
	CGPIOPin m_Reset;
	CCharGenerator m_Font;
};

#endif
