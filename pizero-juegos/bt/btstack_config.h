//
// Configuración de BTstack para Circle: solo Bluetooth clásico, para mandar audio a un parlante.
//
#ifndef BTSTACK_CONFIG_H
#define BTSTACK_CONFIG_H

#define HAVE_EMBEDDED_TIME_MS
#define HAVE_MALLOC

#define ENABLE_CLASSIC
#define ENABLE_LOG_ERROR
#define ENABLE_LOG_INFO

#define HCI_ACL_PAYLOAD_SIZE		(1691 + 4)
#define HCI_INCOMING_PRE_BUFFER_SIZE	14
#define HCI_OUTGOING_PRE_BUFFER_SIZE	4
#define NVM_NUM_LINK_KEYS		4
#define NVM_NUM_DEVICE_DB_ENTRIES	4

#define ENABLE_BTSTACK_ASSERT			// los fallos internos llegan a btstack_assert_failed()

#endif
