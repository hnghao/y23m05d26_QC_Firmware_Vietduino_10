// HshopSerialMux.h
// ESP32-S3: log/nhận lệnh qua USB CDC *và* UART0 (USB-UART)
//
// Vấn đề đã gặp:
// - Một số bản core trả availableForWrite() = 0 cho USB CDC ngay cả khi host đã mở,
//   khiến log ra USB CDC bị "mất" nếu ta chặn ghi theo availableForWrite().
//
// Giải pháp ở bản này:
// - UART0 (Serial0) luôn ghi bình thường.
// - USB CDC (Serial) ghi theo kiểu "best-effort":
//   + Nếu availableForWrite() > 0 -> ghi tối đa đúng số byte còn trống.
//   + Nếu availableForWrite() == 0 -> vẫn thử write() (đa số USBCDC của ESP32-S3 không block).
// - Không flush USB để tránh nguy cơ block khi CDC chưa mở.
//
// Lưu ý:
// - File này KHÔNG dùng ::USBSerial / <USB.h> để tương thích mọi core/board package.

#pragma once

#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)

// UART0 (USB-UART)
#define HSHOP_UART_STREAM ::Serial0
// USB CDC (thường là Serial khi bật Tools > USB CDC On Boot)
#define HSHOP_USB_STREAM  ::Serial

static inline bool hshopMuxSameStream() {
  return ((void*)&HSHOP_UART_STREAM == (void*)&HSHOP_USB_STREAM);
}

class HshopSerialMux : public Stream {
public:
  HshopSerialMux() = default;

  void begin(unsigned long baud) {
    HSHOP_UART_STREAM.begin(baud);
    if (!hshopMuxSameStream()) {
      HSHOP_USB_STREAM.begin(baud);
    }
  }

  int available() override {
    if (hshopMuxSameStream()) return HSHOP_UART_STREAM.available();
    return HSHOP_UART_STREAM.available() + HSHOP_USB_STREAM.available();
  }

  int read() override {
    if (hshopMuxSameStream()) {
      if (HSHOP_UART_STREAM.available()) return HSHOP_UART_STREAM.read();
      return -1;
    }
    // Ưu tiên USB trước để Enter từ CDC phản hồi nhanh
    if (HSHOP_USB_STREAM.available()) return HSHOP_USB_STREAM.read();
    if (HSHOP_UART_STREAM.available()) return HSHOP_UART_STREAM.read();
    return -1;
  }

  int peek() override {
    if (hshopMuxSameStream()) {
      if (HSHOP_UART_STREAM.available()) return HSHOP_UART_STREAM.peek();
      return -1;
    }
    if (HSHOP_USB_STREAM.available()) return HSHOP_USB_STREAM.peek();
    if (HSHOP_UART_STREAM.available()) return HSHOP_UART_STREAM.peek();
    return -1;
  }

  void flush() override {
    // Chỉ flush UART để tránh nguy cơ block trên USB CDC khi host chưa mở.
    HSHOP_UART_STREAM.flush();
  }

  size_t write(uint8_t c) override {
    size_t n = HSHOP_UART_STREAM.write(c);
    if (!hshopMuxSameStream()) {
      // Best-effort USB CDC
      int aw = HSHOP_USB_STREAM.availableForWrite();
      if (aw > 0) {
        HSHOP_USB_STREAM.write(&c, 1);
      } else {
        // Một số core báo aw=0 nhưng vẫn ghi được; thử 1 byte.
        HSHOP_USB_STREAM.write(&c, 1);
      }
    }
    return n;
  }

  size_t write(const uint8_t *buffer, size_t size) override {
    size_t n = HSHOP_UART_STREAM.write(buffer, size);
    if (!hshopMuxSameStream()) {
      int aw = HSHOP_USB_STREAM.availableForWrite();
      if (aw > 0) {
        size_t w = (size_t)aw;
        if (w > size) w = size;
        HSHOP_USB_STREAM.write(buffer, w);
      } else {
        // aw==0 nhưng có thể vẫn ghi được (tùy core). Ghi best-effort một lần.
        HSHOP_USB_STREAM.write(buffer, size);
      }
    }
    return n;
  }

  int printf(const char *fmt, ...) {
    if (!fmt) return 0;

    char tmp[256];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);

    if (len < 0) return len;

    if ((size_t)len < sizeof(tmp)) {
      print(tmp);
      return len;
    }

    char *buf = (char*)malloc((size_t)len + 1);
    if (!buf) {
      print(tmp);
      return (int)(sizeof(tmp) - 1);
    }

    va_start(ap, fmt);
    vsnprintf(buf, (size_t)len + 1, fmt, ap);
    va_end(ap);

    print(buf);
    free(buf);
    return len;
  }

  explicit operator bool() const {
    if (hshopMuxSameStream()) return (bool)HSHOP_UART_STREAM;
    // Đừng phụ thuộc availableForWrite() vì có core trả 0 dù đã connect.
    return (bool)HSHOP_UART_STREAM || (bool)HSHOP_USB_STREAM;
  }
};

static HshopSerialMux HshopSerial;

#endif
