//
// Cronómetro: minutos, segundos y décimas. Iniciar/pausa, vueltas y reiniciar.
// Sigue corriendo aunque se vaya al menú.
//
#include "games.h"
#include <circle/util.h>

static u64 s_AccUs = 0;			// tiempo acumulado
static boolean s_Running = FALSE;
static unsigned s_T0 = 0;
static u64 s_LapStartUs = 0;		// tiempo total cuando empezó la vuelta actual
static unsigned s_NLaps = 0;
static unsigned s_Lap[4];		// últimas 4 vueltas en décimas, [0] = la más nueva

static char s_Shown[8];			// lo que hay en pantalla, para redibujar solo lo que cambia

#define TIME_SCALE	7
#define TIME_X		44		// 7 letras de 56 px centradas
#define TIME_Y		56
#define LAP_Y		178
#define ROW_Y		248
#define ROW_H		64
#define START_X		8
#define START_W		300
#define RIGHT_X		316
#define RIGHT_W		156

// tiempo total; de paso acumula para que el contador de 32 bits no dé la vuelta
static u64 Total (void)
{
	if (s_Running)
	{
		unsigned now = CTimer::GetClockTicks ();
		s_AccUs += now - s_T0;
		s_T0 = now;
	}
	return s_AccUs;
}

// décimas -> "MM:SS.d"
static void Format (char *s, unsigned tenths)
{
	unsigned m = tenths / 600 % 100, sec = tenths / 10 % 60;
	s[0] = '0' + m / 10;
	s[1] = '0' + m % 10;
	s[2] = ':';
	s[3] = '0' + sec / 10;
	s[4] = '0' + sec % 10;
	s[5] = '.';
	s[6] = '0' + tenths % 10;
	s[7] = 0;
}

static void DrawTime (CLcd *p)
{
	char s[8];
	Format (s, (unsigned) (Total () / 100000));
	int cw = p->TextW ("0", TIME_SCALE);
	u16 fg = s_Running ? SUN : WHITE;
	for (int i = 0; i < 7; i++)
	{
		if (s[i] != s_Shown[i])
		{
			char c[2] = {s[i], 0};
			p->Text (TIME_X + i * cw, TIME_Y, c, TIME_SCALE, fg, RED);
			s_Shown[i] = s[i];
		}
	}
}

static void RedrawTime (CLcd *p)
{
	memset (s_Shown, 0, sizeof s_Shown);
	DrawTime (p);
}

static void DrawLaps (CLcd *p)
{
	p->Fill (0, LAP_Y, LCD_W, 66, RED);
	unsigned n = s_NLaps < 4 ? s_NLaps : 4;
	for (unsigned k = 0; k < n; k++)
	{
		unsigned num = s_NLaps - k;
		char s[16];
		s[0] = num >= 10 ? '0' + num / 10 % 10 : ' ';
		s[1] = '0' + num % 10;
		s[2] = ' ';
		Format (s + 3, s_Lap[k]);
		p->Text (k % 2 ? 252 : 20, LAP_Y + (k / 2) * 34, s, 2, k == 0 ? WHITE : DIM, RED);
	}
}

static void DrawButtons (CLcd *p)
{
	boolean bZero = Total () == 0;
	if (s_Running) p->Button (START_X, ROW_Y, START_W, ROW_H, "PAUSA", 3, DEEP, WHITE);
	else p->Button (START_X, ROW_Y, START_W, ROW_H, bZero ? "INICIAR" : "SEGUIR", 3, SUN, INK);

	if (s_Running) p->Button (RIGHT_X, ROW_Y, RIGHT_W, ROW_H, "VUELTA", 2, WHITE, INK);
	else if (!bZero) p->Button (RIGHT_X, ROW_Y, RIGHT_W, ROW_H, "REINICIAR", 2, DEEP, WHITE);
	else p->Button (RIGHT_X, ROW_Y, RIGHT_W, ROW_H, "VUELTA", 2, DEEP, DIM);
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "CRONOMETRO", 2, SUN, RED);
	RedrawTime (p);
	DrawLaps (p);
	DrawButtons (p);
}

void Crono (TApp &app)
{
	CLcd *p = app.pLcd;
	DrawAll (p);

	while (1)
	{
		if (s_Running)
		{
			DrawTime (p);
		}

		TTouchEvent ev = app.pTouch->Poll ();
		if (ev.Type == TouchHold)
		{
			return;
		}
		if (ev.Type != TouchTap)
		{
			continue;
		}
		if (InMenu (ev))
		{
			return;
		}

		if (In (ev, START_X, ROW_Y, START_W, ROW_H, 6))
		{
			if (s_Running)
			{
				Total ();
				s_Running = FALSE;
			}
			else
			{
				s_T0 = CTimer::GetClockTicks ();
				s_Running = TRUE;
			}
			DrawButtons (p);
			RedrawTime (p);		// cambia de color
		}
		else if (In (ev, RIGHT_X, ROW_Y, RIGHT_W, ROW_H, 6))
		{
			if (s_Running)
			{
				u64 t = Total ();
				memmove (&s_Lap[1], &s_Lap[0], 3 * sizeof s_Lap[0]);
				s_Lap[0] = (unsigned) ((t - s_LapStartUs) / 100000);
				s_LapStartUs = t;
				s_NLaps++;
				DrawLaps (p);
			}
			else if (Total () > 0)
			{
				s_AccUs = 0;
				s_LapStartUs = 0;
				s_NLaps = 0;
				DrawLaps (p);
				DrawButtons (p);
				RedrawTime (p);
			}
		}
	}
}
