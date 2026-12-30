CIRCLEHOME = ../circle

OBJS	= main.o kernel.o lcd.o touch.o bingo.o cartas.o reloj.o gato.o dados.o crono.o mayor.o sorteo.o moneda.o icons.o voz.o

# la voz del bingo por Bluetooth
BT	= ../bt
BTSTACK	= ../btstack
OBJS	+= voz_motor.o audios.o
include $(BT)/btstack.mk

LIBS	= $(CIRCLEHOME)/lib/libcircle.a

include $(CIRCLEHOME)/Rules.mk

-include $(DEPS)
