#include "include/wifi_conn.h"         // Cabeçalho com a declaração da função de conexão Wi-Fi
#include "pico/cyw43_arch.h"           // Biblioteca para controle do chip Wi-Fi CYW43 no Raspberry Pi Pico W
#include <stdio.h>                     // Biblioteca padrão de entrada/saída (para usar printf)


bool flag_dns = false;

/**
 * Função: connect_to_wifi
 * Objetivo: Inicializar o chip Wi-Fi da Pico W e conectar a uma rede usando SSID e senha fornecidos.
 */
void connect_to_wifi(const char *ssid, const char *password) {
    // Inicializa o driver Wi-Fi (CYW43). Retorna 0 se for bem-sucedido.
    

    if (cyw43_arch_init()) {
        printf("Erro ao iniciar Wi-Fi\n");
        return;
    }

    // Habilita o modo estação (STA) para se conectar a um ponto de acesso.
    cyw43_arch_enable_sta_mode();

    // Tenta conectar à rede até que seja bem-sucedido
    while (1) {
        printf("Tentando conectar ao Wi-Fi...\n");

        int result = cyw43_arch_wifi_connect_timeout_ms(
            ssid,
            password,
            CYW43_AUTH_WPA2_AES_PSK,
            30000  // 30 segundos
        );

        if (result == 0) {
            printf("Conectado ao Wi-Fi\n");
            break;  // Sai do loop se conectar com sucesso
        } else {
            printf("Erro ao conectar. Tentando novamente...\n");
            sleep_ms(2000);  // Espera 2 segundos antes de tentar novamente
        }
    }
}


static void dns_callback(const char *name, const ip_addr_t *ipaddr, void *arg) {
    if (ipaddr != NULL) {
        printf("Resolução de DNS para %s: %s\n", name, ipaddr_ntoa(ipaddr));
        const char **ip_str_ptr = (const char **)arg; // cast do void*
        *ip_str_ptr = ipaddr_ntoa(ipaddr);           // atualiza o ponteiro original
        flag_dns = true;
    } else {
        printf("Falha ao resolver o domínio %s\n", name);
        flag_dns = true;
    }
}

void dnv_res(const char *dominio_string, const char **ip_str) {
    ip_addr_t resolved_ip;
    flag_dns = false;
    *ip_str = NULL;

    err_t err = dns_gethostbyname(dominio_string, &resolved_ip, dns_callback, (void *)ip_str);

    if (err == ERR_OK) {
        // IP já estava em cache
        *ip_str = ipaddr_ntoa(&resolved_ip);
        printf("IP em cache: %s -> %s\n", dominio_string, *ip_str);
        flag_dns = true;
    } else if (err == ERR_INPROGRESS) {
        // Aguarda o callback ser chamado
        printf("Resolução DNS em andamento para %s...\n", dominio_string);
        while (!flag_dns) {
            sleep_ms(100);
        }
    } else {
        printf("Erro ao iniciar resolução DNS para %s\n", dominio_string);
        flag_dns = true;
    }
}

