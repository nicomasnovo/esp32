//
// Cuenta regresiva: tiempos fijos o a mano (+/-), pausar y seguir.
// Al llegar a cero la pantalla parpadea; ahí se puede repetir el mismo tiempo.
//
#include "games.h"

#define NPRESET		5
static const unsigned s_Presets[NPRESET] = {15, 30, 60, 90, 120};
static const char *s_PresetName[NPRESET] = {"15S", "30S", "1M", "1:30", "2M"};

#define MIN_SEC		5
#define MAX_SEC		599		// 9:59

static unsigned s_Set = 60;			// tiempo elegido, en segundos
static unsigned s_RemainUs = 60000000;		// lo que queda cuando está en pausa
static boolean s_Running = FALSE;
static unsigned s_T0 = 0, s_RemainAtStart = 0;

#define TIME_Y		62
#define ADJ_W		100
#define ADJ_H		52
#define ADJ_L		8		// columna de los "-"
#define ADJ_R		372		// columna de los "+"
#define ADJ_Y1		62
#define ADJ_Y2		122
#define PRESET_Y	186
#define PRESET_H	44
#define ROW_Y		242
#define ROW_H		70
#define START_X		8
#define START_W		300
#define RESET_X		316
#define RESET_W		156

static unsigned Remaining (void)
{
	if (!s_Running) return s_RemainUs;
	unsigned el = CTimer::GetClockTicks () - s_T0;
	return el >= s_RemainAtStart ? 0 : s_RemainAtStart - el;
}

static unsigned Seconds (unsigned us)
{
	return (us + 999999) / 1000000;		// redondeo hacia arriba: 0:01 hasta el final
}

static void DrawTime (CLcd *p, unsigned sec)
{
	char s[5] = {(char) ('0' + sec / 60 % 10), ':', (char) ('0' + sec % 60 / 10), (char) ('0' + sec % 10), 0};
	p->TextC (LCD_W / 2, TIME_Y, s, 7, s_Running ? SUN : WHITE, RED);
}

static void DrawStart (CLcd *p)
{
	if (s_Running) p->Button (START_X, ROW_Y, START_W, ROW_H, "PAUSA", 3, DEEP, WHITE);
	else if (s_RemainUs > 0 && s_RemainUs < s_Set * 1000000) p->Button (START_X, ROW_Y, START_W, ROW_H, "SEGUIR", 3, SUN, INK);
	else p->Button (START_X, ROW_Y, START_W, ROW_H, "INICIAR", 3, SUN, INK);
}

static void DrawPresets (CLcd *p)
{
	for (unsigned i = 0; i < NPRESET; i++)
	{
		boolean sel = s_Presets[i] == s_Set;
		p->Button (8 + i * 94, PRESET_Y, 88, PRESET_H, s_PresetName[i], 2, sel ? WHITE : DEEP, sel ? INK : WHITE);
	}
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "CUENTA REGRESIVA", 2, SUN, RED);
	p->Button (ADJ_L, ADJ_Y1, ADJ_W, ADJ_H, "-1M", 2, DEEP, WHITE);
	p->Button (ADJ_L, ADJ_Y2, ADJ_W, ADJ_H, "-10S", 2, DEEP, WHITE);
	p->Button (ADJ_R, ADJ_Y1, ADJ_W, ADJ_H, "+1M", 2, DEEP, WHITE);
	p->Button (ADJ_R, ADJ_Y2, ADJ_W, ADJ_H, "+10S", 2, DEEP, WHITE);
	DrawTime (p, Seconds (Remaining ()));
	DrawPresets (p);
	DrawStart (p);
	p->Button (RESET_X, ROW_Y, RESET_W, ROW_H, "REINICIAR", 2, DEEP, WHITE);
}

static void Start (void)
{
	s_RemainAtStart = s_RemainUs;
	s_T0 = CTimer::GetClockTicks ();
	s_Running = TRUE;
}

// Parpadea hasta que alguien toque. Devuelve TRUE si eligió REPETIR.
static boolean Alarm (TApp &app)
{
	CLcd *p = app.pLcd;
	p->Fill (0, ROW_Y, LCD_W, LCD_H - ROW_Y, RED);
	p->Button (START_X, ROW_Y, START_W, ROW_H, "REPETIR", 3, WHITE, INK);
	p->Button (RESET_X, ROW_Y, RESET_W, ROW_H, "LISTO", 3, DEEP, WHITE);

	boolean on = TRUE;
	unsigned t = CTimer::GetClockTicks () - 1000000;
	while (1)
	{
		if (CTimer::GetClockTicks () - t >= 400000)
		{
			t = CTimer::GetClockTicks ();
			u16 bg = on ? SUN : RED, fg = on ? INK : SUN;
			p->Fill (0, 0, LCD_W, ROW_Y - 8, bg);
			p->TextC (LCD_W / 2, 66, "TIEMPO!", 7, fg, bg);
			on = !on;
		}
		TTouchEvent ev = app.pTouch->Poll ();
		if (ev.Type == TouchTap)
		{
			return In (ev, START_X, ROW_Y, START_W, ROW_H, 6);
		}
		if (ev.Type == TouchHold)
		{
			return FALSE;
		}
	}
}

void Reloj (TApp &app)
{
	CLcd *p = app.pLcd;
	DrawAll (p);
	unsigned shown = Seconds (Remaining ());

	while (1)
	{
		if (s_Running)
		{
			unsigned rem = Remaining ();
			if (rem == 0)
			{
				s_Running = FALSE;
				boolean bRepeat = Alarm (app);
				s_RemainUs = s_Set * 1000000;
				if (bRepeat) Start ();
				DrawAll (p);
				shown = Seconds (Remaining ());
				continue;
			}
			if (Seconds (rem) != shown)
			{
				shown = Seconds (rem);
				DrawTime (p, shown);
			}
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

		int nAdj = 0;
		if (In (ev, ADJ_L, ADJ_Y1, ADJ_W, ADJ_H, 4)) nAdj = -60;
		else if (In (ev, ADJ_L, ADJ_Y2, ADJ_W, ADJ_H, 4)) nAdj = -10;
		else if (In (ev, ADJ_R, ADJ_Y1, ADJ_W, ADJ_H, 4)) nAdj = 60;
		else if (In (ev, ADJ_R, ADJ_Y2, ADJ_W, ADJ_H, 4)) nAdj = 10;

		if (nAdj != 0)
		{
			int s = (int) s_Set + nAdj;
			if (s < MIN_SEC) s = MIN_SEC;
			if (s > MAX_SEC) s = MAX_SEC;
			s_Set = s;
			s_Running = FALSE;
			s_RemainUs = s_Set * 1000000;
			DrawPresets (p);
		}
		else if (In (ev, START_X, ROW_Y, START_W, ROW_H, 6))
		{
			if (s_Running)
			{
				s_RemainUs = Remaining ();
				s_Running = FALSE;
			}
			else
			{
				if (s_RemainUs == 0) s_RemainUs = s_Set * 1000000;
				Start ();
			}
		}
		else if (In (ev, RESET_X, ROW_Y, RESET_W, ROW_H, 6))
		{
			s_Running = FALSE;
			s_RemainUs = s_Set * 1000000;
		}
		else if (ev.y >= PRESET_Y - 8 && ev.y < PRESET_Y + PRESET_H + 8)
		{
			unsigned i = ev.x < 5 ? 0 : (ev.x - 5) / 94;
			if (i >= NPRESET) i = NPRESET - 1;
			s_Set = s_Presets[i];
			s_Running = FALSE;
			s_RemainUs = s_Set * 1000000;
			DrawPresets (p);
		}
		else
		{
			continue;
		}
		DrawStart (p);
		shown = Seconds (Remaining ());
		DrawTime (p, shown);
	}
}
