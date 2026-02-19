#include "wifi_monitor.h"
#include <WiFi.h>
#include <esp_wifi.h>

#define SCAN_CHANNEL_DWELL_MS 500
#define SCAN_CHANNEL_MIN 1
#define SCAN_CHANNEL_MAX 13
#define SCAN_TASK_STACK 4096
#define SCAN_TASK_PRIORITY 2

// 802.11 frame type/subtype constants
#define FRAME_TYPE_MGMT 0x00
#define FRAME_TYPE_DATA 0x08
#define FRAME_SUBTYPE_BEACON 0x80
#define FRAME_SUBTYPE_PROBE_RESP 0x50
#define FRAME_SUBTYPE_ASSOC_REQ 0x00

static MonitorState state;
static TaskHandle_t scan_task_handle = NULL;

static bool macEqual(const uint8_t *a, const uint8_t *b)
{
    return memcmp(a, b, 6) == 0;
}

static bool isMulticast(const uint8_t *mac)
{
    return (mac[0] & 0x01) != 0;
}

static bool isZeroMac(const uint8_t *mac)
{
    for (int i = 0; i < 6; i++)
    {
        if (mac[i] != 0x00)
            return false;
    }
    return true;
}

static int8_t findOrAddAp(const uint8_t *bssid, int8_t rssi, uint8_t channel)
{
    for (uint8_t i = 0; i < state.ap_count; i++)
    {
        if (state.aps[i].active && macEqual(state.aps[i].bssid, bssid))
        {
            if (rssi > state.aps[i].rssi)
                state.aps[i].rssi = rssi;
            return i;
        }
    }
    if (state.ap_count >= MAX_APS)
        return -1;
    uint8_t idx = state.ap_count++;
    memcpy(state.aps[idx].bssid, bssid, 6);
    state.aps[idx].rssi = rssi;
    state.aps[idx].channel = channel;
    state.aps[idx].active = true;
    return idx;
}

static void addClient(const uint8_t *mac, uint8_t ap_index, int8_t rssi)
{
    if (isMulticast(mac) || isZeroMac(mac))
        return;
    // Check if BSSID itself matches client MAC (skip AP's own frames)
    if (macEqual(mac, state.aps[ap_index].bssid))
        return;

    for (uint8_t i = 0; i < state.client_count; i++)
    {
        if (state.clients[i].active && macEqual(state.clients[i].mac, mac))
        {
            if (rssi > state.clients[i].rssi)
                state.clients[i].rssi = rssi;
            return;
        }
    }
    if (state.client_count >= MAX_CLIENTS)
        return;
    uint8_t idx = state.client_count++;
    memcpy(state.clients[idx].mac, mac, 6);
    state.clients[idx].ap_index = ap_index;
    state.clients[idx].rssi = rssi;
    state.clients[idx].active = true;
}

static void IRAM_ATTR promiscCallback(void *buf, wifi_promiscuous_pkt_type_t type)
{
    if (state.scan_stop || state.scan_abort)
        return;

    const wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *)buf;
    const uint8_t *payload = pkt->payload;
    uint16_t len = pkt->rx_ctrl.sig_len;
    int8_t rssi = pkt->rx_ctrl.rssi;
    uint8_t channel = pkt->rx_ctrl.channel;

    if (len < 24)
        return;

    uint8_t frame_ctrl = payload[0];
    uint8_t frame_type = frame_ctrl & 0x0C;
    uint8_t frame_subtype = frame_ctrl & 0xF0;

    if (frame_type == FRAME_TYPE_MGMT)
    {
        // addr1=DA, addr2=SA, addr3=BSSID
        const uint8_t *bssid = &payload[16]; // addr3

        if (frame_subtype == FRAME_SUBTYPE_BEACON || frame_subtype == FRAME_SUBTYPE_PROBE_RESP)
        {
            findOrAddAp(bssid, rssi, channel);
        }
        else if (frame_subtype == FRAME_SUBTYPE_ASSOC_REQ)
        {
            // Association Request: addr1=BSSID(AP), addr2=SA(client)
            const uint8_t *client_mac = &payload[10]; // addr2 = SA
            int8_t ap_idx = findOrAddAp(bssid, -128, channel);
            if (ap_idx >= 0)
            {
                addClient(client_mac, ap_idx, rssi);
            }
        }
    }
    else if (frame_type == FRAME_TYPE_DATA)
    {
        uint8_t ds_flags = payload[1] & 0x03;
        const uint8_t *bssid = NULL;
        const uint8_t *client_mac = NULL;

        if (ds_flags == 0x01)
        {
            // ToDS: addr1=BSSID, addr2=SA(client), addr3=DA
            bssid = &payload[4];
            client_mac = &payload[10];
        }
        else if (ds_flags == 0x02)
        {
            // FromDS: addr1=DA(client), addr2=BSSID, addr3=SA
            bssid = &payload[10];
            client_mac = &payload[4];
        }

        if (bssid && client_mac)
        {
            int8_t ap_idx = findOrAddAp(bssid, -128, channel);
            if (ap_idx >= 0)
            {
                addClient(client_mac, ap_idx, rssi);
            }
        }
    }
}

static void scanTask(void *)
{
    // Clear state
    memset(&state.aps, 0, sizeof(state.aps));
    memset(&state.clients, 0, sizeof(state.clients));
    state.ap_count = 0;
    state.client_count = 0;
    state.scan_running = true;
    state.scan_stop = false;
    state.scan_abort = false;
    state.scan_rounds = 0;

    // Disconnect WiFi STA but keep radio on
    WiFi.disconnect(false);
    WiFi.mode(WIFI_STA);
    vTaskDelay(pdMS_TO_TICKS(100));

    // Set promiscuous filter to capture management and data frames
    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA};
    esp_wifi_set_promiscuous_filter(&filter);

    // Enable promiscuous mode
    esp_wifi_set_promiscuous_rx_cb(promiscCallback);
    esp_wifi_set_promiscuous(true);

    // Continuously scan channels until stopped or aborted
    while (!state.scan_stop && !state.scan_abort)
    {
        for (uint8_t ch = SCAN_CHANNEL_MIN; ch <= SCAN_CHANNEL_MAX; ch++)
        {
            if (state.scan_stop || state.scan_abort)
                break;

            esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
            vTaskDelay(pdMS_TO_TICKS(SCAN_CHANNEL_DWELL_MS));
        }
        if (!state.scan_stop && !state.scan_abort)
        {
            state.scan_rounds++;
            Serial.printf("[Scan] Round %d complete | APs: %d, Clients: %d\n",
                          state.scan_rounds, state.ap_count, state.client_count);
        }
    }

    // Disable promiscuous mode before signaling done
    esp_wifi_set_promiscuous(false);
    state.scan_running = false;

    scan_task_handle = NULL;
    vTaskDelete(NULL);
}

void wifiMonitorInit()
{
    memset(&state, 0, sizeof(state));
}

void wifiMonitorStartScan()
{
    if (scan_task_handle != NULL)
        return;

    xTaskCreatePinnedToCore(
        scanTask,
        "wifi_scan",
        SCAN_TASK_STACK,
        NULL,
        SCAN_TASK_PRIORITY,
        &scan_task_handle,
        1 // Core 1
    );
}

void wifiMonitorStopScan()
{
    state.scan_stop = true;
}

void wifiMonitorAbortScan()
{
    state.scan_abort = true;
}

bool wifiMonitorIsRunning()
{
    return state.scan_running;
}

void wifiMonitorPrintReport()
{
    // Count clients per AP
    uint8_t client_counts[MAX_APS] = {};
    for (uint8_t i = 0; i < state.client_count; i++)
    {
        if (state.clients[i].active)
        {
            client_counts[state.clients[i].ap_index]++;
        }
    }

    // Sort APs by client count (descending) using index array
    uint8_t sorted[MAX_APS];
    for (uint8_t i = 0; i < state.ap_count; i++)
        sorted[i] = i;
    for (uint8_t i = 0; i < state.ap_count; i++)
    {
        for (uint8_t j = i + 1; j < state.ap_count; j++)
        {
            if (client_counts[sorted[j]] > client_counts[sorted[i]])
            {
                uint8_t tmp = sorted[i];
                sorted[i] = sorted[j];
                sorted[j] = tmp;
            }
        }
    }

    Serial.println("========================================");
    Serial.println("   WiFi Monitor Report");
    Serial.println("========================================");
    Serial.printf("APs detected: %d | Clients detected: %d\n", state.ap_count, state.client_count);
    Serial.println("----------------------------------------");

    for (uint8_t si = 0; si < state.ap_count; si++)
    {
        uint8_t ai = sorted[si];
        const ApInfo *ap = &state.aps[ai];
        if (!ap->active)
            continue;

        Serial.printf("AP [%02X:%02X:%02X:%02X:%02X:%02X] Ch:%-2d RSSI:%-4d Clients:%d\n",
                       ap->bssid[0], ap->bssid[1], ap->bssid[2],
                       ap->bssid[3], ap->bssid[4], ap->bssid[5],
                       ap->channel, ap->rssi, client_counts[ai]);

        for (uint8_t ci = 0; ci < state.client_count; ci++)
        {
            if (state.clients[ci].active && state.clients[ci].ap_index == ai)
            {
                const ClientInfo *cl = &state.clients[ci];
                Serial.printf("  Client [%02X:%02X:%02X:%02X:%02X:%02X] RSSI:%d\n",
                               cl->mac[0], cl->mac[1], cl->mac[2],
                               cl->mac[3], cl->mac[4], cl->mac[5],
                               cl->rssi);
            }
        }
    }

    Serial.println("========================================");
}
