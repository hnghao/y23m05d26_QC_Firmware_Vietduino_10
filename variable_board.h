#ifndef variable_board_h_
#define variable_board_h_
#include "Arduino.h"

/**
 * @brief Uncomment to Enable your board
 * 
 */
// #define MTINY_ESP8266
// #define VIETDUINO_ESP32
// #define ESP32S3_DEVKITC   // ESP32-S3 DevKitC-1 (auto-detect cũng được)
 #define MTINY_ESP32 

#if defined(ARDUINO_AVR_ADK)       
    #define BOARD "Mega Adk"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_BT)    // Bluetooth
    #define BOARD "Bt"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_DUEMILANOVE)       
    #define BOARD "Duemilanove"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_ESPLORA)       
    #define BOARD "Esplora"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_ETHERNET)       
    #define BOARD "Ethernet"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_FIO)       
    #define BOARD "Fio"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_GEMMA)
    #define BOARD "Gemma"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_LEONARDO)       
    #define BOARD "Leonardo"
    #define NUM_DIGITAL_PINS_2        20
#elif defined(ARDUINO_AVR_LILYPAD)
    #define BOARD "Lilypad"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_LILYPAD_USB)
    #define BOARD "Lilypad Usb"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_MEGA)
    #define BOARD "Mega"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_MEGA2560)       
    #define BOARD "Mega 2560"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_MICRO)       
    #define BOARD "Micro"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_MINI)       
    #define BOARD "Mini"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_NANO)       
    #define BOARD "Nano"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_NG)       
    #define BOARD "NG"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_PRO)       
    #define BOARD "Pro Mini"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_ROBOT_CONTROL)       
    #define BOARD "Robot Ctrl"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_ROBOT_MOTOR)       
    #define BOARD "Robot Motor"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_UNO)       
    #define BOARD "Uno"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_AVR_YUN)       
    #define BOARD "Yun"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_ARCH_RENESAS)       
    #define BOARD "Uno R4"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS

#elif defined(ARDUINO_ARCH_RENESAS)       
    #define BOARD "Nano R4"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#ERROR
// These boards must be installed separately:
#elif defined(ARDUINO_SAM_DUE)       
    #define BOARD "Due"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_SAMD_ZERO)       
    #define BOARD "Zero"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
#elif defined(ARDUINO_ARC32_TOOLS)       
    #define BOARD "101"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS

#elif defined(ARDUINO_ARCH_ESP32)

    // ===================== ESP32 family =====================
    // Auto-detect ESP32-S3 target (ESP32-S3 DevKitC-1 và các board clone).
    // Nếu core của bạn không định nghĩa các macro nhận diện S3, bạn có thể bật tay: #define ESP32S3_DEVKITC ở đầu file.
    #if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC)
        #define HSHOP_ESP32_TARGET_S3 1
    #else
        #define HSHOP_ESP32_TARGET_S3 0
    #endif

    #if HSHOP_ESP32_TARGET_S3
        #define BOARD "ESP32-S3 DevKitC"
        #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS

		// ESP32-S3-DevKitC-1 v1.1 (bản mới): RGB LED WS2812 (addressable) chạy bằng GPIO38.
		// Bản v1.0 (cũ) dùng GPIO48. Nếu bạn cần ép chân cho clone/phiên bản khác,
		// chỉ cần define HSHOP_S3_WS2812_PIN trước khi include file này.
		#ifndef HSHOP_S3_WS2812_PIN
			#define HSHOP_S3_WS2812_PIN 48
		#endif

		// Với ESP32-S3 DevKitC-1 v1.1, chân chuẩn là GPIO38. Để tránh sai lệch do core/board package map nhầm
		// (một số môi trường define RGB_BUILTIN không phải GPIO thật), ta dùng trực tiếp HSHOP_S3_WS2812_PIN.
		// Nếu bạn dùng bản v1.0 (GPIO48) hoặc clone khác, hãy đổi HSHOP_S3_WS2812_PIN ở trên.
		#define KXN_RGB_PIN_DEFAULT     HSHOP_S3_WS2812_PIN

        #define KXN_LED_DEFAULT             KXN_RGB_PIN_DEFAULT
        #define KXN_LED_ACTIVE_DEFAULT      1
        #define KXN_LED_IS_NEOPIXEL         1
    #else
        #define BOARD "ESP32-Wroom (Vietduino ESP32)"
        #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS

        #if defined(MTINY_ESP32)
            #define KXN_LED_DEFAULT     2
            #define KXN_LED_ACTIVE_DEFAULT      0
        #elif defined(VIETDUINO_ESP32)
            #define KXN_LED_DEFAULT     18
            #define KXN_LED_ACTIVE_DEFAULT      1
        #else
            // fallback
            #define KXN_LED_DEFAULT     2
            #define KXN_LED_ACTIVE_DEFAULT      1
        #endif

        #define KXN_LED_IS_NEOPIXEL         0
    #endif

#elif defined(ARDUINO_ARCH_ESP8266)
    #define BOARD "ESP8266"
    #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
    #if defined(MTINY_ESP8266)
        #define KXN_LED_DEFAULT     2
        #define KXN_LED_ACTIVE_DEFAULT      1
    #endif
#else
    // #error "Unknown board"
#endif

  #if defined(HSHOP_TEST_BOARD_MEGA2560_PRO_EMBED_BLACK)       
        #define BOARD "Mega2560 Pro Embed"
        #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
  #elif defined(HSHOP_TEST_BOARD_MEGA2560_WIFI_BLACK)
        #define BOARD "Mega2560 WiFi"
        #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
  #elif defined(HSHOP_TEST_BOARD_UNO_WIFI_BLACK)
        #define BOARD "Uno WiFi"
        #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS
  #endif

    // #define BOARD "Uno WiFi"
    // #define NUM_DIGITAL_PINS_2        NUM_DIGITAL_PINS

#define STOP_PIN_DEFAULT_MICRO    23
#define STOP_PIN_DEFAULT    NUM_DIGITAL_PINS_2 - 1

enum{
    _PIN_TYPE_A_ = 0,
    _PIN_TYPE_D_
};

enum{
    MODE_PIN_O = 0, // only output
    MODE_PIN_I,     // only input 
    MODE_PIN_IA,    // only input analog
    MODE_PIN_IO     // input and output
};

#if defined(ARDUINO_ARCH_ESP32)
    typedef struct pin_info{
    uint8_t lastValue;
    uint8_t pin;
    uint8_t type;
    uint8_t mode;
    uint8_t posOnChip;
    uint8_t name[4];
    bool lastError;
    };
    extern void ESP32_scanWiFi_init();
#else
    typedef struct pin_info{
    uint8_t lastValue;
    uint8_t pin;
    uint8_t type;
    uint8_t mode;
    uint8_t posOnChip;
    uint8_t name[4];
    bool lastError;
    };
#endif

extern pin_info my_pin_array[];

extern uint16_t sizeArray;
extern int ledpin;
extern void ESP8266_BlinkScanWiFi();

// ============================================================================
// ESP32-S3: Serial mux (USB CDC + UART0)
// - Giúp bạn cắm cổng nào cũng thấy log, đồng thời nhận lệnh từ cả 2 cổng.
// - Chỉ kích hoạt với ESP32-S3 để không ảnh hưởng các board khác.
// ============================================================================
#if defined(ARDUINO_ARCH_ESP32) && defined(HSHOP_ESP32_TARGET_S3) && (HSHOP_ESP32_TARGET_S3)
  #include "HshopSerialMux.h"
  // Chuyển toàn bộ Serial.* trong chương trình sang mux (fan-out UART0 + USB CDC)
  #define Serial HshopSerial
#endif

#endif
