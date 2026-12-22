#include "touch.h"
#include "lcd.h"
#include <circle/timer.h>

CTouch::CTouch (CSPIMaster *pSPI)
:	m_pSPI (pSPI),
	m_IRQ (PIN_TOUCH_IRQ, GPIOModeInputPullUp),
	m_State (Idle),
	m_T0 (0), m_LastSample (0), m_UpSince (0), m_bUp (FALSE),
	m_SumX (0), m_SumY (0), m_N (0),
	m_bSwap (TOUCH_DEF_SWAP),
	m_A0 (TOUCH_DEF_A0), m_A1 (TOUCH_DEF_A1), m_B0 (TOUCH_DEF_B0), m_B1 (TOUCH_DEF_B1)
{
}

boolean CTouch::Pressed (void)
{
	return m_IRQ.Read () == LOW;
}

int CTouch::Sample (u8 cmd)
{
	u8 tx[3] = {cmd, 0, 0}, rx[3] = {0, 0, 0};
	m_pSPI->WriteRead (TOUCH_CS, tx, rx, 3);
	return ((rx[1] << 8) | rx[2]) >> 3;
}

// 7 lecturas de cada eje, se queda con la mediana
boolean CTouch::ReadRaw (int *pX, int *pY)
{
	int vx[7], vy[7];
	m_pSPI->SetClock (TOUCH_SPI_CLOCK);
	for (unsigned i = 0; i < 7; i++)
	{
		vx[i] = Sample (0xD0);
		vy[i] = Sample (0x90);
	}
	m_pSPI->SetClock (LCD_SPI_CLOCK);

	for (unsigned i = 1; i < 7; i++)
	{
		for (unsigned j = i; j > 0 && vx[j-1] > vx[j]; j--) { int t = vx[j]; vx[j] = vx[j-1]; vx[j-1] = t; }
		for (unsigned j = i; j > 0 && vy[j-1] > vy[j]; j--) { int t = vy[j]; vy[j] = vy[j-1]; vy[j-1] = t; }
	}
	*pX = vx[3];
	*pY = vy[3];

	// lectura válida solo si sigue tocado y no está pegada a los extremos
	return Pressed () && *pX > 50 && *pX < 4050 && *pY > 50 && *pY < 4050;
}

void CTouch::Flush (void)
{
	m_State = WaitUp;
	m_bUp = FALSE;
}

TTouchEvent CTouch::Poll (void)
{
	TTouchEvent ev = {TouchNone, 0, 0, 0, 0};
	unsigned now = CTimer::GetClockTicks ();
	boolean bPressed = Pressed ();

	switch (m_State)
	{
	case Idle:
		if (bPressed)
		{
			m_State = Down;
			m_T0 = now;
			m_LastSample = now - 20000;
			m_SumX = m_SumY = m_N = 0;
			m_bUp = FALSE;
		}
		break;

	case Down:
		if (bPressed)
		{
			m_bUp = FALSE;
			if (now - m_LastSample >= 10000)
			{
				m_LastSample = now;
				int x, y;
				if (ReadRaw (&x, &y) && m_N < 1000)
				{
					m_SumX += x;
					m_SumY += y;
					m_N++;
				}
			}
			if (now - m_T0 >= HOLD_US)
			{
				m_State = WaitUp;
				ev.Type = TouchHold;
			}
		}
		else if (!m_bUp)
		{
			m_bUp = TRUE;
			m_UpSince = now;
		}
		else if (now - m_UpSince >= 30000)	// suelto de verdad (30 ms)
		{
			m_State = Idle;
			if (m_N > 0)
			{
				ev.Type = TouchTap;
				ev.RawX = m_SumX / m_N;
				ev.RawY = m_SumY / m_N;
				int a = m_bSwap ? ev.RawY : ev.RawX;
				int b = m_bSwap ? ev.RawX : ev.RawY;
				ev.x = m_A1 != m_A0 ? (a - m_A0) * LCD_W / (m_A1 - m_A0) : 0;
				ev.y = m_B1 != m_B0 ? (b - m_B0) * LCD_H / (m_B1 - m_B0) : 0;
				if (ev.x < 0) ev.x = 0;
				if (ev.x >= LCD_W) ev.x = LCD_W - 1;
				if (ev.y < 0) ev.y = 0;
				if (ev.y >= LCD_H) ev.y = LCD_H - 1;
			}
		}
		break;

	case WaitUp:
		if (bPressed)
		{
			m_bUp = FALSE;
		}
		else if (!m_bUp)
		{
			m_bUp = TRUE;
			m_UpSince = now;
		}
		else if (now - m_UpSince >= 50000)
		{
			m_State = Idle;
		}
		break;
	}

	return ev;
}

void CTouch::SetCal (boolean bSwap, int a0, int a1, int b0, int b1)
{
	m_bSwap = bSwap;
	m_A0 = a0; m_A1 = a1; m_B0 = b0; m_B1 = b1;
}

void CTouch::GetCal (boolean *pSwap, int *a0, int *a1, int *b0, int *b1)
{
	*pSwap = m_bSwap;
	*a0 = m_A0; *a1 = m_A1; *b0 = m_B0; *b1 = m_B1;
}
