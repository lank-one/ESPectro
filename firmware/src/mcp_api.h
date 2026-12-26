#pragma once
/* ============================================================================
   ESPectro — API de comandos (modo "PC Link" para el servidor MCP)
   ----------------------------------------------------------------------------
   Protocolo JSON-líneas, agnóstico al transporte: el MISMO despachador atiende
   tanto el puerto serie (USB) como el socket TCP (WiFi).
     PC -> ESPectro :  {"cmd":"ping"}
                       {"cmd":"ble_scan","secs":10}
                       {"cmd":"wifi_start"}   (arranca WiFi STA + servidor TCP)
                       {"cmd":"wifi_stop"}
     ESPectro -> PC :  {"ok":true,...}  (una línea por respuesta)
   ============================================================================ */

#include <Arduino.h>   // define Print

// setup()/loop() del transporte USB (serie).
void mcpApiBegin();    // banner de arranque por serie (opcional)
void mcpApiTick();     // atiende comandos por USB

// Despachador compartido: parsea una línea JSON y escribe la respuesta en 'out'
// (out puede ser Serial o un WiFiClient). Lo usan tanto USB como WiFi.
void mcpHandleLine(const char* line, Print& out);
