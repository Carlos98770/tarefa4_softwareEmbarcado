#ifndef MQTT_COMM_H
#define MQTT_COMM_H

typedef enum {
    TIPO_INT,
    TIPO_STRING
} TipoMensagem;

void mqtt_setup(const char *client_id, const char *broker_ip, const char *user,const char *pass, const int port);
void mqtt_setup_noauth(const char *client_id, const char *broker_ip, const int port);
//void mqtt_comm_publish(const char *topic, const uint8_t *data, size_t len);
void mqtt_publicar(const char *topico, void *mensagem, TipoMensagem tipo,int retain);
#endif