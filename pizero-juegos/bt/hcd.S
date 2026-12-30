// Programa interno del chip Bluetooth (lo baja setup.sh)
	.section .rodata
	.balign 4
	.globl bcm_hcd, bcm_hcd_fin
bcm_hcd:
	.incbin "BCM43430A1.hcd"
bcm_hcd_fin:
	.balign 4
