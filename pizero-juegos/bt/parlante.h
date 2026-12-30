//
// Parlante Bluetooth: se conecta solo, por nombre, y reproduce audio mono de 16 bits a 44100 Hz.
//
#ifndef _parlante_h
#define _parlante_h

#ifdef __cplusplus
extern "C" {
#endif

// Arranca el Bluetooth. pNombre es el nombre del parlante.
// pAviso recibe mensajes para mostrar (puede ser 0).
void ParlanteInit (const char *pNombre, void (*pAviso) (const char *pTexto));

// Hay que llamarla todo el tiempo: hace todo el trabajo y no espera.
// Devuelve 1 si terminó de mandar o recibir algo y conviene llamarla de nuevo enseguida.
int ParlantePoll (void);

enum { EtapaEncendiendo, EtapaBuscando, EtapaConectando, EtapaListo, EtapaFallo };
int ParlanteEtapa (void);

int ParlanteConectado (void);			// ¿listo para sonar?
// pLeer entrega las muestras a medida que hacen falta; si entrega menos de las pedidas, terminó.
// Corta lo que esté sonando. Si no hay parlante, no hace nada.
void ParlanteTocar (unsigned (*pLeer) (short *p, unsigned n));
void ParlanteCallar (void);
int ParlanteSonando (void);

// Para diagnóstico
struct TParlanteEstado
{
	unsigned nEnviados, nRecibidos, nErrores;	// bytes por el puerto del chip Bluetooth
	int bCTS;					// ¿el chip acepta datos?
	unsigned nPaquetes;				// paquetes de audio enviados
	unsigned nAtraso;				// peor atraso entre dos llamadas a Poll, en ms
};
void ParlanteEstado (struct TParlanteEstado *p);
const char *ParlanteLog (unsigned nAtras);	// últimas líneas internas: 0 = la más nueva; 0 si no hay

#ifdef __cplusplus
}
#endif

#endif
