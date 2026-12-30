//
// Parlante Bluetooth (A2DP) con BTstack. Basado en example/a2dp_source_demo.c de BTstack.
//
#include "parlante.h"
#include "hal_circle.h"
#include "btstack_config.h"

#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "btstack.h"
#include "btstack_chipset_bcm.h"
#include "btstack_run_loop_embedded.h"
#include "hal_time_ms.h"
#include "hci_transport_h4.h"

#define BAUD_RAPIDO	921600		// lo máximo que funciona en la Zero W, según BTstack
#define AUDIO_MS	10
#define SBC_MAX		1030

extern const uint8_t bcm_hcd[], bcm_hcd_fin[];

// el chip se carga con bcm_hcd (btstack_chipset_bcm_set_patchram), pero el enlazador pide estos nombres
const uint8_t brcm_patchram_buf[1] = {0};
const int brcm_patch_ram_length = 0;
const char brcm_patch_version[] = "";

static const char *s_pNombre;
static void (*s_pAviso) (const char *);

static uint16_t s_Cid;
static uint8_t s_Seid;
static bd_addr_t s_Addr;
static bool s_bBuscando, s_bUnido, s_bListo, s_bMuerto;
static volatile int s_Etapa;

static unsigned (*volatile s_pLeer) (short *p, unsigned n);

static btstack_timer_source_t s_Timer, s_Reintento;
static uint32_t s_nUltimo, s_nFaltan, s_nResto;
static uint8_t s_Sbc[SBC_MAX];
static unsigned s_nSbc, s_nSbcMax;
static bool s_bPidiendo;
static uint32_t s_nRtp;
static unsigned s_nPaquetes, s_nPeor;

static const btstack_sbc_encoder_t *s_pEnc;
static btstack_sbc_encoder_bluedroid_t s_Enc;
static int s_nFrecuencia = 44100;

static btstack_packet_callback_registration_t s_Hci;
static uint8_t s_Sdp[150];

static uint8_t s_Capacidad[] = {(AVDTP_SBC_44100 << 4) | AVDTP_SBC_STEREO, 0xFF, 2, 53};
static uint8_t s_Config[4];

// ---------- texto ----------

// Lo mínimo de vsnprintf que usan BTstack y este archivo: %d %u %x %c %s %p, con ancho, ceros y precisión
int vsnprintf (char *d, size_t n, const char *f, va_list v)
{
	size_t k = 0;
#define PON(c) do { char cc = (c); if (k + 1 < n) d[k] = cc; k++; } while (0)
	for (; *f; f++)
	{
		if (*f != '%') { PON (*f); continue; }
		f++;
		bool cero = false, izq = false;
		int ancho = 0, prec = -1, larga = 0;
		for (;; f++)
		{
			if (*f == '0') cero = true;
			else if (*f == '-') izq = true;
			else if (*f != '#' && *f != '+' && *f != ' ') break;
		}
		if (*f == '*') { ancho = va_arg (v, int); f++; }
		else while (*f >= '0' && *f <= '9') ancho = ancho * 10 + *f++ - '0';
		if (*f == '.')
		{
			f++;
			prec = 0;
			if (*f == '*') { prec = va_arg (v, int); f++; }
			else while (*f >= '0' && *f <= '9') prec = prec * 10 + *f++ - '0';
		}
		while (*f == 'l' || *f == 'h' || *f == 'z') { if (*f == 'l') larga++; f++; }

		char t[24];
		const char *s = t;
		int len = 0;
		if (*f == 0) break;
		if (*f == 's')
		{
			s = va_arg (v, const char *);
			if (!s) s = "(null)";
			while ((prec < 0 || len < prec) && s[len]) len++;
			cero = false;
		}
		else if (*f == 'c') { t[0] = (char) va_arg (v, int); len = 1; }
		else if (*f == '%') { t[0] = '%'; len = 1; }
		else
		{
			unsigned base = *f == 'x' || *f == 'X' || *f == 'p' ? 16 : 10;
			unsigned long long u;
			bool neg = false;
			if (*f == 'd' || *f == 'i')
			{
				long long i = larga > 1 ? va_arg (v, long long) : va_arg (v, int);
				neg = i < 0;
				u = neg ? -i : i;
			}
			else u = larga > 1 ? va_arg (v, unsigned long long) : va_arg (v, unsigned);
			char *e = t + sizeof t;
			do { unsigned c = u % base; *--e = c < 10 ? '0' + c : (*f == 'X' ? 'A' : 'a') + c - 10; u /= base; } while (u);
			if (neg)
			{
				if (cero) { PON ('-'); ancho--; }
				else *--e = '-';
			}
			s = e;
			len = t + sizeof t - e;
		}
		int rel = ancho - len;
		if (!izq) while (rel-- > 0) PON (cero ? '0' : ' ');
		for (int i = 0; i < len; i++) PON (s[i]);
		if (izq) while (rel-- > 0) PON (' ');
	}
	if (n) d[k < n ? k : n - 1] = 0;
#undef PON
	return (int) k;
}

int snprintf (char *d, size_t n, const char *f, ...)
{
	va_list v;
	va_start (v, f);
	int r = vsnprintf (d, n, f, v);
	va_end (v);
	return r;
}

static void Aviso (const char *f, ...)
{
	char s[128];
	va_list v;
	va_start (v, f);
	vsnprintf (s, sizeof s, f, v);
	va_end (v);
	if (s_pAviso) (*s_pAviso) (s);
}

// BTstack escribe algunos mensajes con printf
int printf (const char *f, ...)
{
	char s[128];
	va_list v;
	va_start (v, f);
	int r = vsnprintf (s, sizeof s, f, v);
	va_end (v);
	if (s_pAviso) (*s_pAviso) (s);
	return r;
}

#define LOG_N	64
static char s_Log[LOG_N][100];
static unsigned s_nLog;

static void LogReset (void) {}
static void LogPaquete (uint8_t t, uint8_t in, uint8_t *p, uint16_t n) { (void) t; (void) in; (void) p; (void) n; }
static void LogMensaje (int nivel, const char *f, va_list v)
{
	char *s = s_Log[s_nLog++ % LOG_N];
	s[0] = nivel == HCI_DUMP_LOG_LEVEL_ERROR ? '!' : ' ';
	vsnprintf (s + 1, 99, f, v);
	if (nivel == HCI_DUMP_LOG_LEVEL_ERROR) Aviso ("%s", s);
}
static const hci_dump_t s_Dump = {LogReset, LogPaquete, LogMensaje};

const char *ParlanteLog (unsigned nAtras)
{
	return nAtras < LOG_N && nAtras < s_nLog ? s_Log[(s_nLog - 1 - nAtras) % LOG_N] : 0;
}

static void *s_Salida[5];		// punto de retorno en ParlantePoll

void btstack_assert_failed (const char *pFile, uint16_t nLine)
{
	const char *p = pFile;
	for (const char *q = pFile; *q; q++) if (*q == '/') p = q + 1;
	Aviso ("FALLO INTERNO %s:%d", p, nLine);
	// se abandona el Bluetooth, pero el programa (el bingo) sigue
	s_bMuerto = true;
	s_bListo = false;
	s_pLeer = 0;
	s_Etapa = EtapaFallo;
	__builtin_longjmp (s_Salida, 1);
}

// ---------- audio ----------

static void Mandar (void)
{
	unsigned nTrama = s_pEnc->sbc_buffer_length (&s_Enc);
	unsigned nTramas = s_nSbc / nTrama;
	s_Sbc[0] = nTramas;
	a2dp_source_stream_send_media_payload_rtp (s_Cid, s_Seid, 0, s_nRtp, s_Sbc, s_nSbc + 1);
	s_nRtp += nTramas * s_pEnc->num_audio_frames (&s_Enc);
	s_nSbc = 0;
	s_bPidiendo = false;
	s_nPaquetes++;
}

static void Codificar (void)
{
	unsigned nMuestras = s_pEnc->num_audio_frames (&s_Enc);
	unsigned nTrama = s_pEnc->sbc_buffer_length (&s_Enc);
	while (s_nFaltan >= nMuestras && s_nSbc + 1 + nTrama <= s_nSbcMax && (s_nSbc / nTrama) < 15)
	{
		int16_t mono[256], pcm[256 * 2];
		unsigned n = 0;
		if (s_pLeer)
		{
			n = (*s_pLeer) (mono, nMuestras);
			if (n < nMuestras) s_pLeer = 0;
		}
		memset (mono + n, 0, (nMuestras - n) * sizeof mono[0]);
		for (unsigned i = 0; i < nMuestras; i++)
		{
			pcm[2 * i] = pcm[2 * i + 1] = mono[i];
		}
		s_pEnc->encode_signed_16 (&s_Enc, pcm, &s_Sbc[1 + s_nSbc]);
		s_nSbc += nTrama;
		s_nFaltan -= nMuestras;
	}
	if (s_nSbc && (s_nSbc + 1 + nTrama > s_nSbcMax || s_nSbc / nTrama >= 15) && !s_bPidiendo)
	{
		s_bPidiendo = true;
		a2dp_source_stream_endpoint_request_can_send_now (s_Cid, s_Seid);
	}
}

static void TimerAudio (btstack_timer_source_t *t)
{
	btstack_run_loop_set_timer (t, AUDIO_MS);
	btstack_run_loop_add_timer (t);

	uint32_t ahora = btstack_run_loop_get_time_ms ();
	uint32_t ms = ahora - s_nUltimo;
	s_nUltimo = ahora;
	s_nResto += ms * s_nFrecuencia;
	s_nFaltan += s_nResto / 1000;
	s_nResto %= 1000;
	if (s_nFaltan > (uint32_t) s_nFrecuencia / 2) s_nFaltan = s_nFrecuencia / 2;	// no acumular más de medio segundo
	if (!s_bPidiendo) Codificar ();
}

static void EmpezarAudio (void)
{
	int nMax = a2dp_max_media_payload_size (s_Cid, s_Seid);
	s_nSbcMax = btstack_min (nMax, SBC_MAX);
	s_nSbc = 0;
	s_bPidiendo = false;
	s_nFaltan = s_nResto = 0;
	s_nUltimo = btstack_run_loop_get_time_ms ();
	btstack_run_loop_remove_timer (&s_Timer);
	btstack_run_loop_set_timer_handler (&s_Timer, TimerAudio);
	btstack_run_loop_set_timer (&s_Timer, AUDIO_MS);
	btstack_run_loop_add_timer (&s_Timer);
	s_bListo = true;
	s_Etapa = EtapaListo;
}

static void PararAudio (void)
{
	btstack_run_loop_remove_timer (&s_Timer);
	s_bListo = false;
	s_pLeer = 0;
}

// ---------- conexión ----------

static void Buscar (void)
{
	s_bBuscando = true;
	s_Etapa = EtapaBuscando;
	Aviso ("6. BUSCANDO EL PARLANTE \"%s\"...", s_pNombre);
	gap_inquiry_start (6);			// unos 8 segundos
}

static void TimerReintento (btstack_timer_source_t *t)
{
	(void) t;
	Buscar ();
}

static void Reintentar (void)
{
	s_Etapa = EtapaBuscando;
	btstack_run_loop_remove_timer (&s_Reintento);
	btstack_run_loop_set_timer_handler (&s_Reintento, TimerReintento);
	btstack_run_loop_set_timer (&s_Reintento, 3000);
	btstack_run_loop_add_timer (&s_Reintento);
}

static void Conectar (const bd_addr_t addr)
{
	memcpy (s_Addr, addr, 6);
	s_bBuscando = false;
	s_Etapa = EtapaConectando;
	gap_inquiry_stop ();
	Aviso ("7. ENCONTRADO. CONECTANDO...");
	uint8_t e = a2dp_source_establish_stream (s_Addr, &s_Cid);
	if (e) { Aviso ("   NO PUDO EMPEZAR: ERROR %02x", e); Reintentar (); }
}

static bool EsElNombre (const char *p, unsigned n)
{
	return n == strlen (s_pNombre) && memcmp (p, s_pNombre, n) == 0;
}

static void EventoHci (uint8_t tipo, uint16_t canal, uint8_t *p, uint16_t n)
{
	(void) canal; (void) n;
	bd_addr_t addr;
	static bd_addr_t s_Dudoso;
	static bool s_bDudoso;
	if (tipo != HCI_EVENT_PACKET) return;

	switch (hci_event_packet_get_type (p))
	{
	case BTSTACK_EVENT_STATE:
		if (btstack_event_state_get_state (p) == HCI_STATE_WORKING)
		{
			gap_local_bd_addr (addr);
			Aviso ("5. BLUETOOTH FUNCIONANDO (%s)", bd_addr_to_str (addr));
			Buscar ();
		}
		break;

	case HCI_EVENT_COMMAND_COMPLETE:
		if (hci_event_command_complete_get_command_opcode (p) == HCI_OPCODE_HCI_READ_LOCAL_NAME && p[5] == 0)
		{
			p[6 + 40] = 0;
			Aviso ("4. EL CHIP RESPONDE: %s", (char *) &p[6]);
		}
		break;

	case HCI_EVENT_SIMPLE_PAIRING_COMPLETE:
		if (p[2]) Aviso ("   NO SE EMPAREJO: ERROR %02x", p[2]);
		else Aviso ("   EMPAREJADO");
		break;

	case HCI_EVENT_PIN_CODE_REQUEST:
		hci_event_pin_code_request_get_bd_addr (p, addr);
		gap_pin_code_response (addr, "0000");
		break;

	case GAP_EVENT_INQUIRY_RESULT:
	{
		if (!s_bBuscando) break;
		gap_event_inquiry_result_get_bd_addr (p, addr);
		char nombre[33] = "?";
		unsigned len = 0;
		if (gap_event_inquiry_result_get_name_available (p))
		{
			len = btstack_min (gap_event_inquiry_result_get_name_len (p), 32);
			memcpy (nombre, gap_event_inquiry_result_get_name (p), len);
			nombre[len] = 0;
		}
		uint32_t cod = gap_event_inquiry_result_get_class_of_device (p);
		static bd_addr_t s_Vistos[16];		// avisar una sola vez por aparato
		static unsigned s_nVistos;
		bool bVisto = false;
		for (unsigned i = 0; i < s_nVistos && i < 16; i++) if (memcmp (s_Vistos[i], addr, 6) == 0) bVisto = true;
		if (!bVisto)
		{
			memcpy (s_Vistos[s_nVistos++ % 16], addr, 6);
			Aviso ("   VEO: %s (%06x)", nombre, (unsigned) cod);
		}
		if (len && EsElNombre (nombre, len)) Conectar (addr);
		else if (!len && (cod & 0x1F00) == 0x0400)	// de audio y sin nombre: preguntárselo
		{
			memcpy (s_Dudoso, addr, 6);
			s_bDudoso = true;
		}
		break;
	}

	case GAP_EVENT_INQUIRY_COMPLETE:
		if (!s_bBuscando) break;
		if (s_bDudoso)
		{
			s_bDudoso = false;
			gap_remote_name_request (s_Dudoso, 0, 0);
		}
		else Buscar ();
		break;

	case HCI_EVENT_REMOTE_NAME_REQUEST_COMPLETE:
		if (!s_bBuscando) break;
		hci_event_remote_name_request_complete_get_bd_addr (p, addr);
		if (hci_event_remote_name_request_complete_get_status (p) == 0)
		{
			const char *s = hci_event_remote_name_request_complete_get_remote_name (p);
			unsigned len = strnlen (s, 32);
			Aviso ("   SE LLAMA: %.*s", (int) len, s);
			if (EsElNombre (s, len)) { Conectar (addr); break; }
		}
		Buscar ();
		break;
	}
}

static void EventoA2dp (uint8_t tipo, uint16_t canal, uint8_t *p, uint16_t n)
{
	(void) canal; (void) n;
	if (tipo != HCI_EVENT_PACKET || hci_event_packet_get_type (p) != HCI_EVENT_A2DP_META) return;
	uint8_t e;

	switch (hci_event_a2dp_meta_get_subevent_code (p))
	{
	case A2DP_SUBEVENT_SIGNALING_CONNECTION_ESTABLISHED:
		e = a2dp_subevent_signaling_connection_established_get_status (p);
		if (e) { Aviso ("   NO CONECTO: ERROR %02x. REINTENTO...", e); gap_drop_link_key_for_bd_addr (s_Addr); Reintentar (); break; }
		s_Cid = a2dp_subevent_signaling_connection_established_get_a2dp_cid (p);
		s_bUnido = true;
		Aviso ("8. CONECTADO. ACORDANDO EL AUDIO...");
		break;

	case A2DP_SUBEVENT_SIGNALING_MEDIA_CODEC_SBC_CONFIGURATION:
	{
		static const btstack_sbc_channel_mode_t Modo[] = {SBC_CHANNEL_MODE_MONO, SBC_CHANNEL_MODE_DUAL_CHANNEL,
								  SBC_CHANNEL_MODE_STEREO, SBC_CHANNEL_MODE_JOINT_STEREO};
		btstack_sbc_channel_mode_t modo = Modo[2];
		switch (a2dp_subevent_signaling_media_codec_sbc_configuration_get_channel_mode (p))
		{
		case AVDTP_CHANNEL_MODE_MONO:		modo = Modo[0]; break;
		case AVDTP_CHANNEL_MODE_DUAL_CHANNEL:	modo = Modo[1]; break;
		case AVDTP_CHANNEL_MODE_STEREO:		modo = Modo[2]; break;
		case AVDTP_CHANNEL_MODE_JOINT_STEREO:	modo = Modo[3]; break;
		}
		s_nFrecuencia = a2dp_subevent_signaling_media_codec_sbc_configuration_get_sampling_frequency (p);
		unsigned bloques = a2dp_subevent_signaling_media_codec_sbc_configuration_get_block_length (p);
		unsigned bandas = a2dp_subevent_signaling_media_codec_sbc_configuration_get_subbands (p);
		unsigned bitpool = a2dp_subevent_signaling_media_codec_sbc_configuration_get_max_bitpool_value (p);
		s_pEnc = btstack_sbc_encoder_bluedroid_init_instance (&s_Enc);
		s_pEnc->configure (&s_Enc, SBC_MODE_STANDARD, bloques, bandas,
				   (btstack_sbc_allocation_method_t) (a2dp_subevent_signaling_media_codec_sbc_configuration_get_allocation_method (p) - 1),
				   s_nFrecuencia, bitpool, modo);
		Aviso ("   AUDIO: %d Hz, %u/%u, CALIDAD %u", s_nFrecuencia, bloques, bandas, bitpool);
		break;
	}

	case A2DP_SUBEVENT_STREAM_ESTABLISHED:
		e = a2dp_subevent_stream_established_get_status (p);
		if (e)
		{
			// si ni siquiera se conectó, ya se avisó arriba y no hay nada que desconectar
			if (!s_bUnido) break;
			Aviso ("   EL PARLANTE RECHAZO EL AUDIO: ERROR %02x", e);
			a2dp_source_disconnect (s_Cid);		// reintenta cuando avisa que se desconectó
			break;
		}
		a2dp_source_start_stream (s_Cid, s_Seid);
		break;

	case A2DP_SUBEVENT_STREAM_STARTED:
		EmpezarAudio ();
		Aviso ("9. LISTO PARA SONAR");
		break;

	case A2DP_SUBEVENT_STREAMING_CAN_SEND_MEDIA_PACKET_NOW:
		if (s_bListo) Mandar ();
		break;

	case A2DP_SUBEVENT_STREAM_SUSPENDED:
		Aviso ("   EL PARLANTE PAUSO. SIGO...");
		PararAudio ();
		a2dp_source_start_stream (s_Cid, s_Seid);
		break;

	case A2DP_SUBEVENT_STREAM_RELEASED:
		PararAudio ();
		break;

	case A2DP_SUBEVENT_SIGNALING_CONNECTION_RELEASED:
		PararAudio ();
		s_bUnido = false;
		Aviso ("   SE DESCONECTO");
		Reintentar ();
		break;
	}
}

// ---------- lo que usa el programa ----------

void ParlanteInit (const char *pNombre, void (*pAviso) (const char *pTexto))
{
	static const btstack_uart_config_t Uart = {115200, 1, NULL};
	static const hci_transport_config_uart_t Transporte = {HCI_TRANSPORT_CONFIG_UART, 115200, BAUD_RAPIDO, 1, NULL};
	bd_addr_t addr;

	s_pNombre = pNombre;
	s_pAviso = pAviso;

	Aviso ("1. ENCENDIENDO EL CHIP BLUETOOTH...");
	hal_bt_encender ();
	struct TParlanteEstado e;
	ParlanteEstado (&e);
	Aviso ("2. ENCENDIDO. ACEPTA DATOS: %s", e.bCTS ? "SI" : "NO");

	btstack_memory_init ();
	btstack_run_loop_init (btstack_run_loop_embedded_get_instance ());
	hci_dump_init (&s_Dump);

	const btstack_uart_block_t *pUart = btstack_uart_block_embedded_instance ();
	pUart->init (&Uart);
	hci_init (hci_transport_h4_instance_for_uart (pUart), &Transporte);
	btstack_chipset_bcm_set_patchram (bcm_hcd, bcm_hcd_fin - bcm_hcd);
	hci_set_chipset (btstack_chipset_bcm_instance ());
	hal_bt_direccion (addr);
	hci_set_bd_addr (addr);
	hci_set_link_key_db (btstack_link_key_db_memory_instance ());

	hci_set_master_slave_policy (0);
	hci_set_inquiry_mode (INQUIRY_MODE_RSSI_AND_EIR);
	gap_ssp_set_io_capability (SSP_IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
	gap_ssp_set_auto_accept (1);		// sin esto BTstack espera que alguien confirme y el parlante rechaza (error 66)
	gap_set_local_name ("Bingo");
	gap_set_class_of_device (0x200408);

	l2cap_init ();
	a2dp_source_init ();
	a2dp_source_register_packet_handler (EventoA2dp);
	avdtp_stream_endpoint_t *pEp = a2dp_source_create_stream_endpoint (AVDTP_AUDIO, AVDTP_CODEC_SBC,
		s_Capacidad, sizeof s_Capacidad, s_Config, sizeof s_Config);
	btstack_assert (pEp);
	avdtp_set_preferred_sampling_frequency (pEp, 44100);
	s_Seid = avdtp_local_seid (pEp);

	sdp_init ();
	a2dp_source_create_sdp_record (s_Sdp, sdp_create_service_record_handle (), AVDTP_SOURCE_FEATURE_MASK_PLAYER, NULL, NULL);
	sdp_register_service (s_Sdp);

	s_Hci.callback = EventoHci;
	hci_add_event_handler (&s_Hci);

	Aviso ("3. CARGANDO SU PROGRAMA (%u BYTES)...", (unsigned) (bcm_hcd_fin - bcm_hcd));
	hci_power_control (HCI_POWER_ON);
}

static int Trabajar (void)
{
	if (__builtin_setjmp (s_Salida)) return 0;
	int bMas = hal_uart_poll ();
	btstack_run_loop_embedded_execute_once ();
	return bMas;
}

int ParlantePoll (void)
{
	if (s_bMuerto) return 0;
	static uint32_t s_nAntes;
	uint32_t t = hal_time_ms ();
	if (s_bListo && s_nAntes && t - s_nAntes > s_nPeor) s_nPeor = t - s_nAntes;
	s_nAntes = t;
	return Trabajar ();
}

int ParlanteConectado (void) { return s_bListo; }
int ParlanteSonando (void) { return s_pLeer != 0; }
void ParlanteCallar (void) { s_pLeer = 0; }
int ParlanteEtapa (void) { return s_Etapa; }

void ParlanteTocar (unsigned (*pLeer) (short *p, unsigned n))
{
	if (s_bListo) s_pLeer = pLeer;
}

void ParlanteEstado (struct TParlanteEstado *p)
{
	hal_uart_estado (&p->nEnviados, &p->nRecibidos, &p->nErrores, &p->bCTS);
	p->nPaquetes = s_nPaquetes;
	p->nAtraso = s_nPeor;
}
