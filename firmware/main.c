/* Read-only direct SPI-NAND diagnostic reader for RP2040. */
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "tusb.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define SPI_PORT spi0
#define PIN_SCK 2
#define PIN_MOSI 3
#define PIN_MISO 4
#define PIN_CS 5
#define DEFAULT_HZ 500000u
#define PAGE_SIZE 2048u
#define OOB_SIZE 128u
#define PAGE_BYTES (PAGE_SIZE + OOB_SIZE)
#define PAGE_COUNT 65536u
#define MAX_REQUEST 64u
#define PNDR_VERSION 2u
#define CMD_HELLO 0x01u
#define CMD_READ_ID 0x02u
#define CMD_GET_FEATURE 0x03u
#define CMD_SET_FREQ 0x04u
#define CMD_READ_PAGE 0x10u
#define CMD_READ_WINDOW 0x11u
#define CMD_LOAD_PAGE 0x12u
#define CMD_CACHE_READ 0x13u
#define ENGINE_FRAGMENTED 0u
#define ENGINE_CONTINUOUS 1u
#define NAND_READ_ID 0x9Fu
#define NAND_PAGE_READ 0x13u
#define NAND_READ_CACHE 0x03u
#define NAND_GET_FEATURE 0x0Fu
#define NAND_SET_FEATURE 0x1Fu
#define REG_STATUS 0xC0u
#define REG_CONFIG 0xB0u
#define STATUS_OIP 0x01u

static uint32_t spi_hz = DEFAULT_HZ;
static uint8_t page_buffer[PAGE_BYTES];
static uint8_t request_buffer[MAX_REQUEST];
static bool cache_valid = false;
static uint32_t cached_page = 0;
static uint32_t cache_id = 0;

static uint32_t crc32(const uint8_t *p, uint32_t n) {
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        for (uint8_t i = 0; i < 8; i++) c = (c >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(c & 1u));
    }
    return ~c;
}
static uint32_t le32(const uint8_t *p) { return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static void put16(uint8_t *p, uint16_t v) { p[0] = v; p[1] = v >> 8; }
static void put32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

static void usb_write_all(const uint8_t *p, uint32_t n) {
    while (n) { tud_task(); uint32_t w = tud_cdc_n_write(0, p, n); if (w) { p += w; n -= w; } else { tud_cdc_n_write_flush(0); sleep_us(50); } }
    tud_cdc_n_write_flush(0);
}
static bool usb_read_all(uint8_t *p, uint32_t n, uint32_t timeout_ms) {
    absolute_time_t deadline = make_timeout_time_ms(timeout_ms);
    while (n) {
        tud_task(); uint32_t have = tud_cdc_n_available(0);
        if (have) { uint32_t r = tud_cdc_n_read(0, p, n < have ? n : have); p += r; n -= r; }
        else if (time_reached(deadline)) return false;
    }
    return true;
}
static void cs_low(void) { sleep_us(1); gpio_put(PIN_CS, 0); sleep_us(1); }
static void cs_high(void) { sleep_us(1); gpio_put(PIN_CS, 1); sleep_us(1); }
static void spi_transaction(const uint8_t *tx, size_t tx_len, uint8_t *rx, size_t rx_len) {
    cs_low(); spi_write_blocking(SPI_PORT, tx, tx_len); if (rx_len) spi_read_blocking(SPI_PORT, 0, rx, rx_len); cs_high();
}
static uint8_t get_feature(uint8_t reg) { uint8_t tx[2] = {NAND_GET_FEATURE, reg}, v = 0; spi_transaction(tx, 2, &v, 1); return v; }
static void set_feature(uint8_t reg, uint8_t value) { uint8_t tx[3] = {NAND_SET_FEATURE, reg, value}; spi_transaction(tx, 3, 0, 0); }
static uint8_t wait_ready(uint32_t timeout_ms) {
    absolute_time_t deadline = make_timeout_time_ms(timeout_ms); uint8_t s;
    do { s = get_feature(REG_STATUS); if (!(s & STATUS_OIP)) return s; sleep_ms(1); } while (!time_reached(deadline));
    return s;
}
static void page_read(uint32_t page) { uint8_t tx[4] = {NAND_PAGE_READ, page >> 16, page >> 8, page}; spi_transaction(tx, 4, 0, 0); }
static void cache_fragmented(uint16_t col, uint8_t *out, uint16_t len) {
    while (len) { uint16_t n = len > 256u ? 256u : len; uint8_t tx[4] = {NAND_READ_CACHE, col >> 8, col, 0}; spi_transaction(tx, 4, out, n); col += n; out += n; len -= n; }
}
static void cache_continuous(uint16_t col, uint8_t *out, uint16_t len) {
    uint8_t tx[4] = {NAND_READ_CACHE, col >> 8, col, 0}; cs_low(); spi_write_blocking(SPI_PORT, tx, 4); spi_read_blocking(SPI_PORT, 0, out, len); cs_high();
}

/* Response: magic/version/cmd/flags/seq/page/data_len/freq/B0/C0/status/header_crc, then data and data_crc. */
static void response(uint8_t cmd, uint16_t flags, uint32_t seq, uint32_t page, uint8_t b0, uint8_t c0, uint16_t status, uint32_t load_id, const uint8_t *data, uint32_t len) {
    uint8_t h[36] = {0}; memcpy(h, "PNDR", 4); h[4] = PNDR_VERSION; h[5] = cmd; put16(h + 6, flags); put32(h + 8, seq); put32(h + 12, page); put32(h + 16, len); put32(h + 20, spi_hz); h[24] = b0; h[25] = c0; put16(h + 26, status); put32(h + 28, load_id); put32(h + 32, crc32(h, 32));
    usb_write_all(h, sizeof h); if (len) usb_write_all(data, len); uint8_t tail[4]; put32(tail, crc32(data, len)); usb_write_all(tail, 4);
}
static void error_response(uint32_t seq, uint16_t code) { response(0xFF, code, seq, cached_page, get_feature(REG_CONFIG), get_feature(REG_STATUS), code, cache_id, 0, 0); }
static void mark_cache(uint32_t page) { cached_page = page; cache_valid = true; cache_id++; if (!cache_id) cache_id = 1; }

static void handle_request(const uint8_t *h, const uint8_t *p) {
    uint8_t cmd = h[5]; uint32_t seq = le32(h + 8), len = le32(h + 12);
    if (cmd == CMD_HELLO && len == 0) { static const uint8_t caps[] = {'P','N','D','R',2,3,0,8,0,0}; response(cmd | 0x80u, 0, seq, 0, get_feature(REG_CONFIG), get_feature(REG_STATUS), 0, cache_id, caps, sizeof caps); return; }
    if (cmd == CMD_READ_ID && len == 0) { uint8_t op = NAND_READ_ID, id[3]; spi_transaction(&op, 1, id, 3); response(cmd | 0x80u, 0, seq, 0, get_feature(REG_CONFIG), get_feature(REG_STATUS), 0, cache_id, id, 3); return; }
    if (cmd == CMD_GET_FEATURE && len == 1) { uint8_t v = get_feature(p[0]); response(cmd | 0x80u, 0, seq, 0, get_feature(REG_CONFIG), get_feature(REG_STATUS), 0, cache_id, &v, 1); return; }
    if (cmd == CMD_SET_FREQ && len == 4) { uint32_t hz = le32(p); if (!hz || hz > 50000000u) { error_response(seq, 2); return; } spi_hz = spi_set_baudrate(SPI_PORT, hz); response(cmd | 0x80u, 0, seq, 0, get_feature(REG_CONFIG), get_feature(REG_STATUS), 0, cache_id, 0, 0); return; }
    if (cmd == CMD_LOAD_PAGE && len == 5) {
        uint32_t page = le32(p); uint8_t raw_ecc = p[4]; if (page >= PAGE_COUNT) { error_response(seq, 3); return; }
        uint8_t old_b0 = get_feature(REG_CONFIG); if (raw_ecc) set_feature(REG_CONFIG, old_b0 & (uint8_t)~0x10u);
        page_read(page); uint8_t c0 = wait_ready(2000); uint8_t b0 = get_feature(REG_CONFIG);
        if (raw_ecc) set_feature(REG_CONFIG, old_b0);
        if (c0 & STATUS_OIP) { cache_valid = false; response(cmd | 0x80u, 1, seq, page, b0, c0, 4, cache_id, 0, 0); return; }
        mark_cache(page); response(cmd | 0x80u, 0x0100u, seq, page, b0, c0, 0, cache_id, 0, 0); return;
    }
    if (cmd == CMD_CACHE_READ && len == 9) {
        uint32_t requested_id = le32(p); uint16_t col = p[4] | ((uint16_t)p[5] << 8), n = p[6] | ((uint16_t)p[7] << 8); uint8_t engine = p[8];
        if (!cache_valid || requested_id != cache_id || engine > ENGINE_CONTINUOUS || !n || n > PAGE_BYTES || col >= PAGE_BYTES || (uint32_t)col + n > PAGE_BYTES) { error_response(seq, 7); return; }
        if (engine == ENGINE_CONTINUOUS) cache_continuous(col, page_buffer, n); else cache_fragmented(col, page_buffer, n);
        response(cmd | 0x80u, 0x0100u, seq, cached_page, get_feature(REG_CONFIG), get_feature(REG_STATUS), 0, cache_id, page_buffer, n); return;
    }
    if (cmd == CMD_READ_PAGE && len == 6) {
        uint32_t page = le32(p); uint8_t engine = p[4], raw_ecc = p[5]; if (page >= PAGE_COUNT || engine > ENGINE_CONTINUOUS) { error_response(seq, 3); return; }
        uint8_t old_b0 = get_feature(REG_CONFIG); if (raw_ecc) set_feature(REG_CONFIG, old_b0 & (uint8_t)~0x10u);
        page_read(page); uint8_t c0 = wait_ready(2000); uint8_t b0 = get_feature(REG_CONFIG);
        if (c0 & STATUS_OIP) { if (raw_ecc) set_feature(REG_CONFIG, old_b0); cache_valid = false; response(cmd | 0x80u, 1, seq, page, b0, c0, 4, cache_id, 0, 0); return; }
        mark_cache(page);
        if (engine == ENGINE_CONTINUOUS) cache_continuous(0, page_buffer, PAGE_BYTES); else cache_fragmented(0, page_buffer, PAGE_BYTES);
        if (raw_ecc) set_feature(REG_CONFIG, old_b0); response(cmd | 0x80u, 0, seq, page, b0, c0, 0, cache_id, page_buffer, PAGE_BYTES); return;
    }
    if (cmd == CMD_READ_WINDOW && len == 8) {
        uint32_t page = le32(p); uint16_t col = p[4] | ((uint16_t)p[5] << 8), n = p[6] | ((uint16_t)p[7] << 8);
        if (page >= PAGE_COUNT || !n || n > 512u || col >= PAGE_BYTES || (uint32_t)col + n > PAGE_BYTES) { error_response(seq, 3); return; }
        page_read(page); uint8_t c0 = wait_ready(2000), b0 = get_feature(REG_CONFIG); if (c0 & STATUS_OIP) { cache_valid = false; response(cmd | 0x80u, 1, seq, page, b0, c0, 4, cache_id, 0, 0); return; }
        mark_cache(page); cache_fragmented(col, page_buffer, n); response(cmd | 0x80u, 0, seq, page, b0, c0, 0, cache_id, page_buffer, n); return;
    }
    error_response(seq, 1);
}

int main(void) {
    tusb_init(); spi_init(SPI_PORT, DEFAULT_HZ); spi_set_format(SPI_PORT, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_init(PIN_CS); gpio_set_dir(PIN_CS, GPIO_OUT); gpio_put(PIN_CS, 1); gpio_set_function(PIN_SCK, GPIO_FUNC_SPI); gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI); gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    while (true) {
        tud_task(); if (!tud_cdc_n_available(0)) continue;
        uint8_t h[16], crc[4], check[16 + MAX_REQUEST]; if (!usb_read_all(h, 16, 3000)) continue;
        uint32_t len = le32(h + 12), seq = le32(h + 8); if (memcmp(h, "PNDR", 4) || h[4] != PNDR_VERSION || len > MAX_REQUEST) { error_response(seq, 5); continue; }
        if (!usb_read_all(request_buffer, len, 3000) || !usb_read_all(crc, 4, 3000)) continue; memcpy(check, h, 16); memcpy(check + 16, request_buffer, len);
        if (crc32(check, 16 + len) != le32(crc)) { error_response(seq, 6); continue; }
        handle_request(h, request_buffer);
    }
}
