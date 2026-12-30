#include "voz.h"
#include "voz_motor.h"

#define BTN_X	8
#define BTN_W	464
#define BTN_H	96
#define CON_Y	100
#define SIN_Y	208

static boolean s_bVoz = FALSE;

static void Titulo (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (112, 10, "BINGO", 3, SUN, RED);
}

// Espera un toque: 0 = salir al menú, 1 = botón de arriba, 2 = botón de abajo, -1 = todavía nada
static int Boton (TApp &app, boolean bArriba)
{
	TTouchEvent ev = app.pTouch->Poll ();
	if (ev.Type == TouchHold) return 0;
	if (ev.Type != TouchTap) return -1;
	if (InMenu (ev)) return 0;
	if (bArriba && In (ev, BTN_X, CON_Y, BTN_W, BTN_H, 4)) return 1;
	if (In (ev, BTN_X, SIN_Y, BTN_W, BTN_H, 4)) return 2;
	return -1;
}

boolean VozPregunta (TApp &app)
{
	CLcd *p = app.pLcd;
	Titulo (p);
	p->TextC (LCD_W / 2, 64, "QUIERES JUGAR CON VOZ?", 2, WHITE, RED);
	p->Fill (BTN_X, CON_Y, BTN_W, BTN_H, SUN);
	p->TextC (LCD_W / 2, CON_Y + 10, "CON VOZ", 3, INK, SUN);
	p->TextC (LCD_W / 2, CON_Y + 68, "PRENDE EL PARLANTE " VOZ_PARLANTE, 1, DEEP, SUN);
	p->Button (BTN_X, SIN_Y, BTN_W, BTN_H, "SIN VOZ", 3, DEEP, WHITE);
	app.pTouch->Flush ();

	int b;
	while ((b = Boton (app, TRUE)) < 0) {}
	if (b == 0)
	{
		return FALSE;
	}
	s_bVoz = b == 1;
	if (!s_bVoz)
	{
		return TRUE;
	}

	// esperar al parlante, con la opción de empezar igual (la voz se suma cuando conecte)
	if (!VozMotorLista ())
	{
		Titulo (p);
		p->TextC (LCD_W / 2, 100, "ENCENDIENDO EL BLUETOOTH", 2, WHITE, RED);
		boolean bHay = VozMotorIniciar ();
		if (!bHay)
		{
			s_bVoz = FALSE;
			p->Fill (0, 100, LCD_W, 32, RED);
			p->TextC (LCD_W / 2, 100, "FALTA AUDIOS.BIN EN LA SD", 2, SUN, RED);
		}
		else
		{
			p->TextC (LCD_W / 2, 150, "EL PARLANTE " VOZ_PARLANTE " TIENE QUE ESTAR PRENDIDO Y CERCA", 1, WHITE, RED);
		}
		p->Button (BTN_X, SIN_Y, BTN_W, BTN_H, bHay ? "JUGAR SIN ESPERAR" : "JUGAR SIN VOZ", 3, DEEP, WHITE);
		app.pTouch->Flush ();

		const char *pAntes = 0;
		while ((b = Boton (app, FALSE)) < 0 && !(bHay && VozMotorLista ()))
		{
			const char *s = VozMotorEstado ();
			if (bHay && s != pAntes)
			{
				pAntes = s;
				p->Fill (0, 100, LCD_W, 32, RED);
				p->TextC (LCD_W / 2, 100, s, 2, WHITE, RED);
			}
		}
		if (b == 0)
		{
			return FALSE;
		}
	}
	return TRUE;
}

void VozInicio (void)
{
	if (s_bVoz) VozMotorDecir (AUDIO_INICIO);
}

void VozNumero (unsigned n, boolean bUltimo)
{
	if (s_bVoz) VozMotorDecir (n, bUltimo ? AUDIO_FINAL : -1);
}

void VozCallar (void)
{
	if (s_bVoz) VozMotorCallar ();
}
