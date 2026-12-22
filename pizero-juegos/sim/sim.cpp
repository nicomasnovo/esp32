//
// Simulador del bingo en la Mac.
// Compila el mismo kernel.cpp de la Pi, pero el SPI dibuja en una imagen
// imitando al controlador ILI9486, y los toques salen de un guion.
//
//   ./bingo-sim [pasos...]   cada paso:
//       x,y      tocar en ese punto de la pantalla (480x320)
//       x,y*N    tocar N veces
//       h        mantener apretado 5.5 s (en el centro)
//       wS       esperar S segundos sin tocar (para el temporizador)
//   SEED=5 ./bingo-sim ...   (SEED cambia los números al azar)
//   VIDEO=1 ./bingo-sim ...  (además guarda cuadros para armar un video)
//
// Guarda una imagen PNG en out/ al inicio y después de cada paso.
// Cada toque espera a que el bingo vuelva a estar atento (después de la animación).
//
#include "../app/kernel.h"
#include "../app/touch.h"
#include <circle/timer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <string>
#include <zlib.h>

#define W 480
#define H 320
#define SCALE 2		// las imágenes salen al doble para verlas mejor

static u16 fb[W * H];
static unsigned long long now;
static unsigned dc = 0;
static const char *outDir = "out";

// ---------- PNG ----------
static void put32 (std::vector<u8> &v, u32 x)
{
	v.push_back (x >> 24); v.push_back (x >> 16); v.push_back (x >> 8); v.push_back (x);
}

static void chunk (FILE *f, const char *type, const std::vector<u8> &data)
{
	std::vector<u8> c;
	put32 (c, data.size ());
	c.insert (c.end (), type, type + 4);
	c.insert (c.end (), data.begin (), data.end ());
	u32 crc = crc32 (0, c.data () + 4, c.size () - 4);
	put32 (c, crc);
	fwrite (c.data (), 1, c.size (), f);
}

static void SavePNG (const std::string &path, bool quiet = false)
{
	const unsigned w = W * SCALE, h = H * SCALE;
	std::vector<u8> raw;
	raw.reserve ((w * 3 + 1) * h);
	for (unsigned y = 0; y < h; y++)
	{
		raw.push_back (0);
		for (unsigned x = 0; x < w; x++)
		{
			u16 c = fb[(y / SCALE) * W + x / SCALE];
			unsigned r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
			raw.push_back ((r << 3) | (r >> 2));
			raw.push_back ((g << 2) | (g >> 4));
			raw.push_back ((b << 3) | (b >> 2));
		}
	}
	uLongf len = compressBound (raw.size ());
	std::vector<u8> z (len);
	compress2 (z.data (), &len, raw.data (), raw.size (), 6);
	z.resize (len);

	FILE *f = fopen (path.c_str (), "wb");
	if (!f) { perror (path.c_str ()); exit (1); }
	static const u8 sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
	fwrite (sig, 1, 8, f);
	std::vector<u8> ihdr;
	put32 (ihdr, w); put32 (ihdr, h);
	ihdr.push_back (8); ihdr.push_back (2); ihdr.push_back (0); ihdr.push_back (0); ihdr.push_back (0);
	chunk (f, "IHDR", ihdr);
	chunk (f, "IDAT", z);
	chunk (f, "IEND", {});
	fclose (f);
	if (!quiet) printf ("  %s\n", path.c_str ());
}

// ---------- video: un cuadro cada 40 ms de tiempo simulado ----------
static bool video = false;
static unsigned long long nextFrame = 0;
static unsigned frameNo = 0;

static void Tick (unsigned long long us)
{
	now += us;
	while (video && now >= nextFrame)
	{
		char name[64];
		snprintf (name, sizeof name, "%s/video/f%05u.png", outDir, frameNo++);
		SavePNG (name, true);
		nextFrame += 40000;
	}
}

void CTimer::SimpleMsDelay (unsigned ms)	{ Tick (ms * 1000ULL); }
void CTimer::SimpleusDelay (unsigned us)	{ Tick (us); }
unsigned CTimer::GetClockTicks (void)		{ Tick (1); return (unsigned) now; }

static unsigned s_seed = 1;
u32 SimRandom (void)
{
	s_seed = s_seed * 1103515245u + 12345u;
	return s_seed >> 8;
}

// ---------- guion de toques ----------
struct Press { unsigned long long dur; int x, y; bool touch; std::string snap; };
static int touchX = 240, touchY = 160;
static std::vector<Press> presses;
static size_t pressIdx = 0;
static bool pressing = false, startSaved = false;
static unsigned long long pressEnd = 0, lastRelease = 0, snapAt = 0;
static std::string pendingSnap;

static void Snap (const std::string &name)
{
	SavePNG (std::string (outDir) + "/" + name + ".png");
}

void SimPinWrite (unsigned pin, unsigned v)
{
	if (pin == 24) dc = v;
}

// El bingo lee la línea de toque solo cuando está atento, así que
// cada toque empieza recién cuando terminó lo anterior (animación incluida).
static unsigned long long lastRead = 0, idleSince = 0;

unsigned SimPinRead (unsigned pin)
{
	Tick (1);
	if (pin != 17) return 1;

	// si pasó un rato sin leer, el bingo estaba ocupado (dibujando o esperando):
	// recién desde ahora cuenta como "atento"
	if (now - lastRead > 1000) idleSince = now;
	lastRead = now;

	if (!startSaved)
	{
		Snap ("00-inicio");
		startSaved = true;
		lastRelease = now;
	}
	if (pressing)
	{
		if (now < pressEnd) return 0;
		pressing = false;
		lastRelease = now;
		if (!presses[pressIdx - 1].snap.empty ())
		{
			pendingSnap = presses[pressIdx - 1].snap;
		}
	}
	if (!pendingSnap.empty ())
	{
		// foto cuando vuelve a esperar un toque (o sea, terminó de dibujar)
		if (snapAt == 0) snapAt = now + 300000;
		if (now < snapAt) return 1;
		Snap (pendingSnap);
		pendingSnap.clear ();
		snapAt = 0;
	}
	if (pressIdx == presses.size ())
	{
		if (now > lastRelease + 1000000) exit (0);
		return 1;
	}
	if (now >= lastRelease + 400000 && now >= idleSince + 400000)
	{
		Press &pr = presses[pressIdx++];
		pressing = true;
		pressEnd = now + pr.dur;
		touchX = pr.x;
		touchY = pr.y;
		if (!pr.touch)
		{
			// espera sin tocar: no hay toque, solo pasa el tiempo
			pressing = false;
			lastRelease = pressEnd;
			idleSince = pressEnd;
			if (!pr.snap.empty ()) { pendingSnap = pr.snap; snapAt = pressEnd; }
			return 1;
		}
		return 0;
	}
	return 1;
}

// ---------- pantalla ILI9486 (palabras de 16 bits) ----------
static u8 cmd;
static unsigned pidx, prm[4], wx0, wx1, wy0, wy1, cx, cy;
static int pending = -1;

static void SPIWriteNow (unsigned cs, const u8 *p, unsigned n)
{
	if (cs != 0) return;
	for (unsigned i = 0; i < n; i++)
	{
		if (pending < 0) { pending = p[i]; continue; }
		unsigned hi = pending, lo = p[i];
		pending = -1;

		if (!dc)
		{
			cmd = lo; pidx = 0;
			if (cmd == 0x2C) { cx = wx0; cy = wy0; }
			continue;
		}
		if (cmd == 0x2A || cmd == 0x2B)
		{
			if (pidx < 4) prm[pidx++] = lo;
			if (pidx == 4)
			{
				unsigned a = (prm[0] << 8) | prm[1], b = (prm[2] << 8) | prm[3];
				if (cmd == 0x2A) { wx0 = a; wx1 = b; } else { wy0 = a; wy1 = b; }
			}
		}
		else if (cmd == 0x2C)
		{
			if (cx < W && cy < H) fb[cy * W + cx] = (u16) ((hi << 8) | lo);
			if (++cx > wx1) { cx = wx0; cy++; }
		}
	}
}

// La pantalla va a 16 MHz: 2 bytes por microsegundo. Así las animaciones que no usan
// pausas (como la moneda) duran en el simulador lo mismo que en la Pi.
void SimSPIWrite (unsigned cs, const u8 *p, unsigned n)
{
	SPIWriteNow (cs, p, n);
	if (cs == 0) Tick (n / 2 + 1);
}

void SimSPIWriteRead (unsigned cs, const u8 *tx, u8 *rx, unsigned n)
{
	memset (rx, 0, n);
	if (cs != 1 || n < 3) return;
	int a = TOUCH_DEF_A0 + touchX * (TOUCH_DEF_A1 - TOUCH_DEF_A0) / 480;	// canal de la X de pantalla
	int b = TOUCH_DEF_B0 + touchY * (TOUCH_DEF_B1 - TOUCH_DEF_B0) / 320;	// canal de la Y
	int rawX = TOUCH_DEF_SWAP ? b : a;	// 0xD0
	int rawY = TOUCH_DEF_SWAP ? a : b;	// 0x90
	int v = tx[0] == 0xD0 ? rawX : tx[0] == 0x90 ? rawY : 0;
	rx[1] = (v << 3) >> 8;
	rx[2] = (v << 3) & 0xFF;
}

int main (int argc, char **argv)
{
	if (getenv ("SEED")) s_seed = atoi (getenv ("SEED"));
	if (getenv ("OUT")) outDir = getenv ("OUT");
	video = getenv ("VIDEO") != 0;

	unsigned step = 0;
	for (int a = 1; a < argc; a++)
	{
		std::string tok = argv[a];
		char name[96];
		snprintf (name, sizeof name, "%02u-", ++step);
		std::string label = tok;
		for (char &c : label) if (c == ',' || c == '*') c = '_';

		if (tok == "h")
		{
			presses.push_back ({5500000, 240, 160, true, std::string (name) + "mantener"});
		}
		else if (tok[0] == 'w')
		{
			unsigned long long sec = atoi (tok.c_str () + 1);
			presses.push_back ({sec * 1000000, 0, 0, false, std::string (name) + "espera" + (tok.c_str () + 1) + "s"});
		}
		else
		{
			int x = 0, y = 0, count = 1;
			if (sscanf (tok.c_str (), "%d,%d*%d", &x, &y, &count) < 2)
			{
				fprintf (stderr, "paso no entendido: %s\n", tok.c_str ());
				return 1;
			}
			for (int k = 0; k < count; k++)
			{
				presses.push_back ({120000, x, y, true, k + 1 == count ? std::string (name) + "toque_" + label : ""});
			}
		}
	}

	printf ("Simulando %u paso(s), imágenes en %s/:\n", step, outDir);
	CKernel k;
	k.Initialize ();
	k.Run ();
	return 0;
}
