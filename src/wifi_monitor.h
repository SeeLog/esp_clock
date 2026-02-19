#pragma once

#include <Arduino.h>

#define MAX_APS 32
#define MAX_CLIENTS 128

struct ApInfo
{
    uint8_t bssid[6];
    int8_t rssi;
    uint8_t channel;
    bool active;
};

struct ClientInfo
{
    uint8_t mac[6];
    uint8_t ap_index; // index into ApInfo array
    int8_t rssi;
    bool active;
};

struct MonitorState
{
    ApInfo aps[MAX_APS];
    uint8_t ap_count;
    ClientInfo clients[MAX_CLIENTS];
    uint8_t client_count;
    volatile bool scan_running;
    volatile bool scan_stop;
    volatile bool scan_abort;
    volatile uint16_t scan_rounds;
};

void wifiMonitorInit();
void wifiMonitorStartScan();
void wifiMonitorStopScan();
void wifiMonitorAbortScan();
bool wifiMonitorIsRunning();
void wifiMonitorPrintReport();
