#include "lcd.h"
#include <circle/timer.h>
#include <circle/util.h>

static u8 s_Buf[8 * 9 * 16 * 9 * 2];	// letra más grande: 8x16 a escala 9

CLcd::CLcd (CSPIMaster *pSPI)
:	m_pSPI (pSPI),
	m_DC (PIN_DC, GPIOModeOutput),
	m_Reset (PIN_RESET, GPIOModeOutput)
{
}

void CLcd::Cmd (u8 c, const u8 *pData, unsigned n)
{
	u8 b[2] = {0, c};
	m_DC.Write (LOW);
	m_pSPI->Write (LCD_CS, b, 2);

	if (n == 0)
	{
		return;
	}

	u8 d[32];
	for (unsigned i = 0; i < n; i++)
	{
		d[2*i] = 0;
		d[2*i+1] = pData[i];
	}
	m_DC.Write (HIGH);
	m_pSPI->Write (LCD_CS, d, 2*n);
}

void CLcd::Window (int x0, int y0, int x1, int y1)
{
	u8 cx[4] = {(u8) (x0 >> 8), (u8) x0, (u8) (x1 >> 8), (u8) x1};
	u8 cy[4] = {(u8) (y0 >> 8), (u8) y0, (u8) (y1 >> 8), (u8) y1};
	Cmd (0x2A, cx, 4);
	Cmd (0x2B, cy, 4);
	Cmd (0x2C);
	m_DC.Write (HIGH);
}

void CLcd::Init (void)
{
	// reset e inicialización (secuencia de fbtft waveshare35a)
	m_Reset.Write (HIGH);
	CTimer::SimpleMsDelay (10);
	m_Reset.Write (LOW);
	CTimer::SimpleMsDelay (20);
	m_Reset.Write (HIGH);
	CTimer::SimpleMsDelay (150);

	static const u8 b0[] = {0x00};
	static const u8 pf[] = {0x55};
	static const u8 mad[] = {0x28};
	static const u8 c2[] = {0x44};
	static const u8 c5[] = {0x00, 0x00, 0x00, 0x00};
	static const u8 e0[] = {0x0F, 0x1F, 0x1C, 0x0C, 0x0F, 0x08, 0x48, 0x98, 0x37, 0x0A, 0x13, 0x04, 0x11, 0x0D, 0x00};
	static const u8 e1[] = {0x0F, 0x32, 0x2E, 0x0B, 0x0D, 0x05, 0x47, 0x75, 0x37, 0x06, 0x10, 0x03, 0x24, 0x20, 0x00};

	Cmd (0xB0, b0, 1);
	Cmd (0x11);
	CTimer::SimpleMsDelay (255);
	Cmd (0x3A, pf, 1);
	Cmd (0x36, mad, 1);
	Cmd (0xC2, c2, 1);
	Cmd (0xC5, c5, 4);
	Cmd (0xE0, e0, 15);
	Cmd (0xE1, e1, 15);
	Cmd (0xE2, e1, 15);
	Cmd (0x36, mad, 1);
	Cmd (0x11);
	CTimer::SimpleMsDelay (120);
	Cmd (0x29);
}

void CLcd::Fill (int x, int y, int w, int h, u16 color)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > LCD_W) w = LCD_W - x;
	if (y + h > LCD_H) h = LCD_H - y;
	if (w <= 0 || h <= 0)
	{
		return;
	}
	Window (x, y, x + w - 1, y + h - 1);

	unsigned nTotal = w * h * 2;
	unsigned nChunk = sizeof s_Buf < nTotal ? sizeof s_Buf : nTotal;
	for (unsigned i = 0; i < nChunk; i += 2)
	{
		s_Buf[i] = color >> 8;
		s_Buf[i+1] = color & 0xFF;
	}
	while (nTotal > 0)
	{
		unsigned n = nTotal < nChunk ? nTotal : nChunk;
		m_pSPI->Write (LCD_CS, s_Buf, n);
		nTotal -= n;
	}
}

void CLcd::Circle (int cx, int cy, int r, u16 color)
{
	int dx = r;
	for (int dy = -r; dy <= r; dy++)
	{
		dx = 0;
		while ((dx + 1) * (dx + 1) + dy * dy <= r * r)
		{
			dx++;
		}
		Fill (cx - dx, cy + dy, 2 * dx + 1, 1, color);
	}
}

void CLcd::Line (int x0, int y0, int x1, int y1, int thick, u16 color)
{
	int dx = x1 - x0, dy = y1 - y0;
	int steps = dx < 0 ? -dx : dx;
	int ady = dy < 0 ? -dy : dy;
	if (ady > steps) steps = ady;
	if (steps == 0) steps = 1;
	for (int i = 0; i <= steps; i += 2)
	{
		int x = x0 + dx * i / steps, y = y0 + dy * i / steps;
		Fill (x - thick / 2, y - thick / 2, thick, thick, color);
	}
}

unsigned CLcd::TextW (const char *s, unsigned scale)
{
	return strlen (s) * m_Font.GetCharWidth () * scale;
}

// solo las 16 filas de la letra (Circle agrega 3 filas vacías de subrayado)
unsigned CLcd::TextH (unsigned scale)
{
	return m_Font.GetUnderline () * scale;
}

void CLcd::Text (int x, int y, const char *s, unsigned scale, u16 fg, u16 bg)
{
	unsigned cw = m_Font.GetCharWidth ();
	unsigned ch = m_Font.GetUnderline ();
	unsigned w = cw * scale, h = ch * scale;
	if (w * h * 2 > sizeof s_Buf)
	{
		return;		// más grande que el buffer: no dibujar antes que romper la memoria
	}

	for (; *s; s++, x += w)
	{
		if (x < 0 || y < 0 || x + (int) w > LCD_W || y + (int) h > LCD_H)
		{
			continue;
		}
		unsigned i = 0;
		for (unsigned py = 0; py < h; py++)
		{
			for (unsigned px = 0; px < w; px++)
			{
				u16 c = m_Font.GetPixel (*s, px / scale, py / scale) ? fg : bg;
				s_Buf[i++] = c >> 8;
				s_Buf[i++] = c & 0xFF;
			}
		}
		Window (x, y, x + w - 1, y + h - 1);
		m_pSPI->Write (LCD_CS, s_Buf, i);
	}
}

void CLcd::TextC (int cx, int y, const char *s, unsigned scale, u16 fg, u16 bg)
{
	Text (cx - (int) TextW (s, scale) / 2, y, s, scale, fg, bg);
}

void CLcd::Button (int x, int y, int w, int h, const char *label, unsigned scale, u16 bg, u16 fg)
{
	Fill (x, y, w, h, bg);
	TextC (x + w / 2, y + (h - (int) TextH (scale)) / 2, label, scale, fg, bg);
}

void CLcd::Row (int x, int y, int w, int a0, int a1, u16 a, int b0, int b1, u16 b, u16 bg)
{
	if (y < 0 || y >= LCD_H || x < 0 || x + w > LCD_W || w * 2 > (int) sizeof s_Buf)
	{
		return;
	}
	for (int i = 0; i < w; i++)
	{
		u16 c = i >= b0 && i < b1 ? b : i >= a0 && i < a1 ? a : bg;
		s_Buf[2 * i] = c >> 8;
		s_Buf[2 * i + 1] = c & 0xFF;
	}
	Window (x, y, x + w - 1, y);
	m_pSPI->Write (LCD_CS, s_Buf, w * 2);
}
