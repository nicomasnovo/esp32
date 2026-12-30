# Archivos de BTstack y del parlante. Definir BT (ruta a bt/) y BTSTACK (ruta a btstack/) antes de incluir.
OBJS += parlante.o hal_circle.o hcd.o \
	btstack_memory.o btstack_linked_list.o btstack_memory_pool.o btstack_run_loop.o btstack_util.o \
	ad_parser.o hci.o hci_cmd.o hci_dump.o hci_event.o hci_event_builder.o hci_transport_h4.o \
	l2cap.o l2cap_signaling.o btstack_ltv_builder.o btstack_tlv.o \
	sdp_util.o sdp_server.o sdp_client.o btstack_link_key_db_memory.o \
	avdtp_util.o avdtp.o avdtp_initiator.o avdtp_acceptor.o avdtp_source.o a2dp.o a2dp_source.o \
	btstack_sbc_bluedroid.o btstack_sbc_plc.o \
	sbc_analysis.o sbc_dct.o sbc_dct_coeffs.o sbc_enc_bit_alloc_mono.o sbc_enc_bit_alloc_ste.o \
	sbc_enc_coeffs.o sbc_encoder.o sbc_packing.o \
	alloc.o bitalloc.o bitalloc-sbc.o bitstream-decode.o decoder-oina.o decoder-private.o decoder-sbc.o \
	dequant.o framing.o framing-sbc.o oi_codec_version.o synthesis-sbc.o synthesis-dct8.o synthesis-8-generated.o \
	btstack_chipset_bcm.o btstack_run_loop_embedded.o btstack_uart_block_embedded.o

vpath %.c $(BT) $(BTSTACK)/src $(BTSTACK)/src/classic $(BTSTACK)/chipset/bcm \
	$(BTSTACK)/platform/embedded $(BTSTACK)/3rd-party/bluedroid/encoder/srce \
	$(BTSTACK)/3rd-party/bluedroid/decoder/srce
vpath %.cpp $(BT)
vpath %.S $(BT)
INCLUDE += -I $(BT)

EXTRAINCLUDE += -I $(BT) -I $(BTSTACK)/3rd-party/yxml -I $(BTSTACK)/src -I $(BTSTACK)/chipset/bcm -I $(BTSTACK)/platform/embedded \
	-I $(BTSTACK)/3rd-party/bluedroid/encoder/include -I $(BTSTACK)/3rd-party/bluedroid/decoder/include
