#ifndef WIFI_CONN_H
#define WIFI_CONN_H

#include "lwip/ip_addr.h"
#include "lwip/dns.h"

void connect_to_wifi(const char *ssid, const char *password);
static void dns_callback(const char *name, const ip_addr_t *ipaddr, void *arg);
void dnv_res(const char *dominio_string, const char **ip_str);
#endif