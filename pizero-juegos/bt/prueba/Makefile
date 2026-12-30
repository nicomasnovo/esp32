# Prueba del Bluetooth, aparte del bingo: se conecta al parlante y dice el 22.
CIRCLEHOME = ../../circle
BT	= ..
BTSTACK	= ../../btstack
APP	= ../../app

OBJS	= main.o lcd.o datos.o
include $(BT)/btstack.mk
vpath lcd.cpp $(APP)
EXTRAINCLUDE += -I $(APP)

LIBS	= $(CIRCLEHOME)/lib/libcircle.a

include $(CIRCLEHOME)/Rules.mk

datos.o: 22.raw

22.raw: ../../tts/audios/22_1.wav
	ffmpeg -v error -y -i $< -ac 1 -ar 44100 -f s16le $@

-include $(DEPS)
