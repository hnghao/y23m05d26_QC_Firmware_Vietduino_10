/*
 Note:
  - y21m10d15: 
    + Add variable_board.h
    + Test OK Leonardo, Mega2560, Uno
    
  - 19/6/2021 Test OK Board Micro, Mega2560 Pro embed, Mega2560 WiFi, Uno WiFi
  - 17/11/2019: Không code trong void setup và loop nữa, toàn bộ chuyển qua CREATE_FUNCTION
  https://arduino.stackexchange.com/questions/21137/arduino-how-to-get-the-board-type-in-code
  
  - 26/2/2019: thêm vị trí chân Mega bị lỗi VD: 3.6 là chân số 89 (Mega chia làm 4 mặt, chân 1 được tính ở mặt một, số thập phân là vị trí mặt đó) => mặt 4, ở giữa.

  - 28/10/2022 Add VietESP32 - Wroom

  - 9/4/2023 1 chan GND, kiem tra trang thai cac chan con lai

  - 24/5/2023 V8: Add wifi scan cho ESP8266 và ESP32
      - Co 3 kieu chop den sau khi scan WiFi
        1. Khong Blink led: Ko quet duoc WiFi
        2. Blink 1s/lan: Quet duoc toi da 2 WiFi
        3. Blink 100ms/lan: Quet duoc nhieu WiFi (Day la truong hop OK nhat)

      - BUG chua FIX:
        - Chan chuong trinh test bo qua, ko test 34,35 (Only analog); 20,21(I2C) cua ESP32 (Wroom-DA hoặc ESP32 Wrover-kit)

      V8 Test OK voi Mtiny ESP8266; Mtiny ESP32; Mtiny Uno

  - 26/5/2023 V9:
      - ESP32 check them pin 0-21-22
  - 31/10/2025 V9:
      - Da them vao board Arduino UNO R4 Minima
*/
#include "Vietduino_NewFunction.h"

#include "variable_board.h"

#define DBL(x)      Serial.println(x)

//#define ID_KXN            String(1.0)

#define ID_STORE        String(2.0)
//#define ID_ONLINE       String(3.0)

char* tempStr;
#define kxnSprintf(...)     sprintf(tempStr, __VA_ARGS__);\
                            Serial.print(tempStr);

#if defined(ID_KXN)
  #define QC_ID ID_KXN
#elif defined(ID_STORE)
  #define QC_ID ID_STORE
#elif defined(ID_ONLINE)
  #define QC_ID ID_ONLINE
#endif

int ledpin = 13;
int Start_pin = 0;
int Stop_pin = 18;
int start_pin_Analog = 14;

unsigned char default_pin_value = LOW;
bool b_complete_bit = false;
bool b_tested_low_bit = false;

// ===================== ESP32-S3: allowlist pin MODE_PIN_I still testable =====================
// Một số chân trên ESP32-S3 DevKitC/DevKitM clone (GPIO3, 35~40, 45, 46, 21...)
// user vẫn muốn kiểm tra chập xuống GND. Trước đây các chân MODE_PIN_I bị bỏ qua hoàn toàn.
// Hàm này cho phép ta *đọc* các chân đó để phát hiện SHORT->GND mà không cần phải drive OUTPUT.
#if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
static inline bool hshopS3AllowModeIPinTest(uint8_t gpio){
  switch(gpio){
    case 3:
    case 21:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 45:
    case 46:
      return true;
    default:
      return false;
  }
}
static inline bool hshopS3IsUsbPin(uint8_t gpio){
  return (gpio == 19 || gpio == 20);
}
// Bỏ hoàn toàn khỏi QC (không test/không đọc) để tránh lỗi do USB CDC.
static inline bool hshopS3SkipQcPin(uint8_t gpio){
  return (gpio == 19 || gpio == 20);
}
#endif

// ===================== ENTER-GATE (ESP WiFi + RGB) =====================
// Yêu cầu mới:
// - Sau khi check chập OK và in ra "HShop test Arduino lan 3 OK!!"
//   -> đợi nhấn ENTER trong Serial Monitor
//   -> mới bắt đầu quét WiFi + RGB đổi màu liên tục.
// - Giữ nguyên toàn bộ logic test pin.

static bool g_waitEnterToStartWifiRgb = false;
static bool g_startedWifiRgb         = false;

// ===================== HSHOP OK LED SHOW (BUILTIN + RGB) =====================
// Sau khi in ra "Hshop tests Arduino lan 3 OK!!" sẽ bắt đầu chớp LED builtin
// và đổi màu LED RGB (nếu board có RGB dạng 3 chân R/G/B hoặc RGB dạng NeoPixel).

// ===== Nhận diện RGB LED =====
// 1) RGB 3 chân (LEDR/LEDG/LEDB hoặc LED_RED/LED_GREEN/LED_BLUE)
// 2) ESP32-S3 DevKitC: RGB NeoPixel (thường GPIO38, một số clone GPIO48) -> dùng neopixelWrite (không cần thư viện ngoài)

#if defined(LEDR) && defined(LEDG) && defined(LEDB)
  #define HSHOP_HAS_RGB_LED        1
  #define HSHOP_RGB_KIND_GPIO      1
  #define HSHOP_RGB_KIND_NEOPIXEL  0
  #define HSHOP_LED_R              LEDR
  #define HSHOP_LED_G              LEDG
  #define HSHOP_LED_B              LEDB
#elif defined(LED_RED) && defined(LED_GREEN) && defined(LED_BLUE)
  #define HSHOP_HAS_RGB_LED        1
  #define HSHOP_RGB_KIND_GPIO      1
  #define HSHOP_RGB_KIND_NEOPIXEL  0
  #define HSHOP_LED_R              LED_RED
  #define HSHOP_LED_G              LED_GREEN
  #define HSHOP_LED_B              LED_BLUE
#elif defined(ARDUINO_ARCH_ESP32) && ( defined(RGB_BUILTIN) || defined(PIN_NEOPIXEL) || defined(NEOPIXEL_PIN) || defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) )
  #define HSHOP_HAS_RGB_LED        1
  #define HSHOP_RGB_KIND_GPIO      0
  #define HSHOP_RGB_KIND_NEOPIXEL  1

  // ESP32-S3-DevKitC-1 v1.1 (bản mới): WS2812 chạy bằng GPIO38.
  // Nếu bạn muốn ép chân (vd: bản v1.0 dùng GPIO48), chỉ cần define HSHOP_S3_WS2812_PIN trước khi include.
  #ifndef HSHOP_S3_WS2812_PIN
    #define HSHOP_S3_WS2812_PIN 38
  #endif

  // Ưu tiên macro của core nếu có *và* giá trị hợp lệ (tránh trường hợp RGB_BUILTIN bị map sang số "ảo").
  #if defined(RGB_BUILTIN) && (RGB_BUILTIN <= 48)
    #define HSHOP_NEOPIXEL_PIN     RGB_BUILTIN
  #elif defined(PIN_NEOPIXEL)
    #define HSHOP_NEOPIXEL_PIN     PIN_NEOPIXEL
  #elif defined(NEOPIXEL_PIN)
    #define HSHOP_NEOPIXEL_PIN     NEOPIXEL_PIN
  #else
    // fallback cho ESP32-S3 DevKitC-1 v1.1 (RGB LED ở GPIO38)
    #define HSHOP_NEOPIXEL_PIN     HSHOP_S3_WS2812_PIN
  #endif
#else
  #define HSHOP_HAS_RGB_LED        0
  #define HSHOP_RGB_KIND_GPIO      0
  #define HSHOP_RGB_KIND_NEOPIXEL  0
#endif

#if HSHOP_HAS_RGB_LED

  #if HSHOP_RGB_KIND_GPIO
    // Với Arduino UNO R4 / Nano R4 (Renesas), RGB thường active LOW.
    #if defined(ARDUINO_ARCH_RENESAS)
      #define HSHOP_RGB_ACTIVE_LOW  1
    #else
      #define HSHOP_RGB_ACTIVE_LOW  0
    #endif

    static inline void hshopRgbInit() {
      pinMode(HSHOP_LED_R, OUTPUT);
      pinMode(HSHOP_LED_G, OUTPUT);
      pinMode(HSHOP_LED_B, OUTPUT);
      // Off
      digitalWrite(HSHOP_LED_R, HSHOP_RGB_ACTIVE_LOW ? HIGH : LOW);
      digitalWrite(HSHOP_LED_G, HSHOP_RGB_ACTIVE_LOW ? HIGH : LOW);
      digitalWrite(HSHOP_LED_B, HSHOP_RGB_ACTIVE_LOW ? HIGH : LOW);
    }

    static inline void hshopRgbWrite(bool rOn, bool gOn, bool bOn) {
      digitalWrite(HSHOP_LED_R, HSHOP_RGB_ACTIVE_LOW ? (rOn ? LOW : HIGH) : (rOn ? HIGH : LOW));
      digitalWrite(HSHOP_LED_G, HSHOP_RGB_ACTIVE_LOW ? (gOn ? LOW : HIGH) : (gOn ? HIGH : LOW));
      digitalWrite(HSHOP_LED_B, HSHOP_RGB_ACTIVE_LOW ? (bOn ? LOW : HIGH) : (bOn ? HIGH : LOW));
    }

    static inline void hshopRgbOff() {
      hshopRgbWrite(0, 0, 0);
    }

    static inline void hshopRgbStep(uint8_t idx) {
      // 8 màu cơ bản
      switch(idx & 0x07) {
        default: case 0: hshopRgbWrite(1,0,0); break; // Red
        case 1: hshopRgbWrite(0,1,0); break;          // Green
        case 2: hshopRgbWrite(0,0,1); break;          // Blue
        case 3: hshopRgbWrite(1,1,0); break;          // Yellow
        case 4: hshopRgbWrite(1,0,1); break;          // Magenta
        case 5: hshopRgbWrite(0,1,1); break;          // Cyan
        case 6: hshopRgbWrite(1,1,1); break;          // White
        case 7: hshopRgbOff(); break;                 // Off
      }
    }

  #elif HSHOP_RGB_KIND_NEOPIXEL
    // ESP32-S3 DevKitC-1: RGB LED NeoPixel -> dùng neopixelWrite (core Arduino-ESP32 cung cấp sẵn)
    static inline void hshopRgbInit() {
      pinMode(HSHOP_NEOPIXEL_PIN, OUTPUT);
      neopixelWrite(HSHOP_NEOPIXEL_PIN, 0, 0, 0);
    }

    static inline void hshopNeoWrite(uint8_t r, uint8_t g, uint8_t b) {
      neopixelWrite(HSHOP_NEOPIXEL_PIN, r, g, b);
    }

    // Blink + đổi màu: nếu on==false -> tắt; nếu on==true -> hiển thị màu theo idx
    static inline void hshopRgbStepBlink(uint8_t idx, bool on) {
      if(!on) {
        hshopNeoWrite(0, 0, 0);
        return;
      }
      const uint8_t v = 32; // giới hạn độ sáng để đỡ chói
      switch(idx & 0x07) {
        default: case 0: hshopNeoWrite(v,0,0); break; // Red
        case 1: hshopNeoWrite(0,v,0); break;          // Green
        case 2: hshopNeoWrite(0,0,v); break;          // Blue
        case 3: hshopNeoWrite(v,v,0); break;          // Yellow
        case 4: hshopNeoWrite(v,0,v); break;          // Magenta
        case 5: hshopNeoWrite(0,v,v); break;          // Cyan
        case 6: hshopNeoWrite(v,v,v); break;          // White
        case 7: hshopNeoWrite(0,0,0); break;          // Off
      }
    }
  #endif

#endif



// pin_info my_pin_array[NUM_DIGITAL_PINS_2];

#if NUM_DIGITAL_PINS_2 > 68 // Mega có 70 chân
byte viTriLoi[70]{
  //             0          1         2         3         4         5         6         7         8         9
                 2,         3,        6,        7,        1,        5,        15,       16,       17,       18,  //     0
                 23,        24,       25,       26,       64,       63,       13,       12,       46,       45,    //   1
                 44,        43,       78,       77,       76,       75,       74,       73,       72,       71,    //   2
                 60,        59,       58,       57,       56,       55,       54,       53,       50,       70,    //   3
                 52,        51,       42,       41,       40,       39,       38,       37,       36,       35,    //   4
                 22,        21,       20,       19,       97,       96,       95,       94,       93,       92,    //   5
                 91,        90,       89,       88,       87,       86,       85,       84,       83,       82,    //   6
  
};

String ErrcodeToStr(int _errCode_){
  String tem_str_4 = String((float)my_pin_array[_errCode_].lastError /25,1);
  // String tem_str_4 = String((float)viTriLoi[_errCode_]/25,1);
  
  return tem_str_4;
}
#endif

//String ErrcodeToStr(int _errCode_){
//  String tem_str_4 = String((float)viTriLoi[_errCode_]/25,1);
//  
//  return tem_str_4;
//}

void setAllPinPullUp(){
  for(int cf = Start_pin; cf <= Stop_pin; cf++){
#if defined(ARDUINO_ARCH_ESP32)
    // ESP32/ESP32-S3:
    // - Không được đổi mode RX/TX (Serial UART) nếu không sẽ mất Serial ngay trong setup.
    // - Các pin MODE_PIN_I (strap/USB/input-only/...) cũng nên giữ nguyên để tránh ảnh hưởng boot/USB.
    if((my_pin_array[cf].name[0] == 'R' && my_pin_array[cf].name[1] == 'X') ||
       (my_pin_array[cf].name[0] == 'T' && my_pin_array[cf].name[1] == 'X')){
      // Không đổi mode RX/TX
      continue;
    }

    // MODE_PIN_I: mặc định bỏ qua để tránh ảnh hưởng boot/USB,
    // nhưng trên ESP32-S3 có allowlist một số pin MODE_PIN_I vẫn cần được *đọc* để phát hiện SHORT->GND.
    #if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
      // USB CDC pins (GPIO19/20): bỏ khỏi QC hoàn toàn (không test/không đọc)
      if(hshopS3SkipQcPin((uint8_t)my_pin_array[cf].pin))
      {
        my_pin_array[cf].lastValue = !default_pin_value; // đánh dấu là đã 'OK' cho vòng hiện tại
        continue;
      }
      if(my_pin_array[cf].mode == MODE_PIN_I && !hshopS3AllowModeIPinTest((uint8_t)my_pin_array[cf].pin)){
        continue;
      }
      // USB D-/D+: tránh pinMode để không làm rớt USB CDC
      if(hshopS3IsUsbPin((uint8_t)my_pin_array[cf].pin)){
        // vẫn cho phép đọc (digitalRead) ở các bước kiểm tra khác.
        // không set lastValue = HIGH để tránh ảnh hưởng TestLow/ShowPinState.
        continue;
      }
    #else
      if(my_pin_array[cf].mode == MODE_PIN_I) continue;
    #endif
#endif
    pinMode(my_pin_array[cf].pin, INPUT_PULLUP);
    // pinMode(my_pin_array[cf].pin, PULLDOWN);

    my_pin_array[cf].lastValue = HIGH;
  }
}

void ShowAnalogPin_Error(uint32_t cf){  
  if(my_pin_array[cf].type == _PIN_TYPE_A_){
    #if defined(ARDUINO_ARCH_ESP32)
      Serial.print(my_pin_array[cf].pin);
    #else
      Serial.print("A" + String(my_pin_array[cf].pin-A0));
    #endif
  }else Serial.print(my_pin_array[cf].pin);
}

CREATE_FUNCTION(ShowPinState){
  static int cf;
  cf = 0;
  Serial.println(F("==========="));
  for(cf = Start_pin; cf <= Stop_pin; cf++){
#if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
      if(hshopS3SkipQcPin((uint8_t)my_pin_array[cf].pin)) continue;
#endif

      if(my_pin_array[cf].lastValue == !default_pin_value){
        continue;
      }else{
        int temValPin = digitalRead(my_pin_array[cf].pin);
        if(my_pin_array[cf].lastValue == default_pin_value){
          Serial.print("Pin ");
          Serial.print(default_pin_value?"HIGH: ":"LOW: ");
          ShowAnalogPin_Error(cf);
          
          #if NUM_DIGITAL_PINS_2 > 68 // Mega có 70 chân
            Serial.print("\t");
            Serial.print(ErrcodeToStr(cf));
          #endif
          
          Serial.println();
          M_DELAY(0);
        }
      }
  }
  M_DELAY(1000);
  ShowPinState.disable();
  
  END_CREATE_FUNCTION
}

CREATE_FUNCTION(spam_fail_report){
  // Khi có lỗi (b_complete_bit == true), in liên tục danh sách pin lỗi
  // để tránh trường hợp USB CDC mở muộn -> user tưởng chương trình không chạy.
  static uint32_t lastMs = 0;
  uint32_t now = millis();
  if(now - lastMs < 700){
    M_DELAY(50);
  }
  lastMs = now;

  Serial.println(F("------------------------------------------------------------"));
  Serial.println(F("HShop/Vietduino: PIN ISSUE DETECTED (RESET to re-check)"));
  Serial.println(F("Tip: If you short a BOOT strap pin to GND (GPIO0/45/46...), the ESP32-S3 may NOT boot."));
  Serial.println(F("Detected pin(s) that read LOW while they should be pulled-up:"));

  bool any = false;
  for(int cf = Start_pin; cf <= Stop_pin; cf++){
    if(my_pin_array[cf].lastError){
      any = true;
      Serial.print(F(" - Pin "));
      ShowAnalogPin_Error(cf);
      Serial.println(F("  (LOW)"));
    }
  }
  if(!any){
    Serial.println(F(" - (No detailed pin flagged; please press '0' to re-run test)"));
  }
  Serial.println(F("------------------------------------------------------------"));
  Serial.println(F("Press '0' to re-run pin check."));

  M_DELAY(500);
  END_CREATE_FUNCTION
}

CREATE_FUNCTION(blink_led_ok){
  #if defined(ARDUINO_ARCH_ESP32)
    // ESP32/ESP32-S3 (USB CDC + USB-UART):
    // - Sau khi test OK -> in "HShop test Arduino lan 3 OK!!" LIÊN TỤC
    //   cho đến khi user nhấn ENTER (Serial Monitor).
    // - Khi nhấn ENTER -> bắt đầu quét WiFi liên tục + RGB đổi màu liên tục.
    // - Mục đích: nếu user mở cổng USB CDC muộn, vẫn chắc chắn thấy được dòng OK.

    static bool headerPrinted = false;
    if(!headerPrinted){
      // In OK ngay lập tức (để user thấy ngay cả khi vừa mở Serial Monitor)
      Serial.println("HShop test Arduino lan 3 OK!!");
      Serial.println(F("Press ENTER to start WiFi scan + RGB color cycle..."));
      headerPrinted = true;
      g_waitEnterToStartWifiRgb = true;

      // Tắt LED (nếu là NeoPixel) để chờ ENTER
      #if defined(KXN_LED_IS_NEOPIXEL) && (KXN_LED_IS_NEOPIXEL == 1)
        pinMode(KXN_LED_DEFAULT, OUTPUT);
        neopixelWrite(KXN_LED_DEFAULT, 0, 0, 0);
      #else
        #if defined(LED_BUILTIN)
          pinMode(LED_BUILTIN, OUTPUT);
          digitalWrite(LED_BUILTIN, LOW);
        #endif
      #endif

      // Nhịp nhỏ để tránh spam quá nhanh ngay khi vừa vào trạng thái chờ
      M_DELAY(200);
    }

    // In OK liên tục cho đến khi ENTER được nhấn (flag sẽ được clear ở CheckSeria_command)
    while(g_waitEnterToStartWifiRgb && !g_startedWifiRgb){
      Serial.println("HShop test Arduino lan 3 OK!!");
      M_DELAY(500);
    }

    // Đã nhấn ENTER -> dừng spam OK (WiFi scan sẽ bắt đầu ở CheckSeria_command)
    blink_led_ok.disable();

  #elif defined(ARDUINO_ARCH_ESP8266)
    // ESP8266: in OK liên tục cho đến khi ENTER để bắt đầu scan WiFi.
    static bool headerPrinted = false;
    if(!headerPrinted){
      Serial.println(F("Press ENTER to start WiFi scan..."));
      headerPrinted = true;
      g_waitEnterToStartWifiRgb = true;
    }
    while(g_waitEnterToStartWifiRgb && !g_startedWifiRgb){
      Serial.println("HShop test Arduino lan 3 OK!!");
      M_DELAY(500);
    }
    blink_led_ok.disable();

  #else
    // LED builtin: dùng đúng hằng LED_BUILTIN của core (Nano R4 / Uno R4 / ...),
    // không phụ thuộc b_tested_low_bit hay my_pin_array.
    #if defined(LED_BUILTIN)
      pinMode(LED_BUILTIN, OUTPUT);
    #elif defined(PIN_LED)
      pinMode(PIN_LED, OUTPUT);
    #else
      pinMode(ledpin, OUTPUT); // fallback
    #endif

    // ===== UNO R4 Minima: Blink thêm LED TX/RX =====
    // Chỉ bật khi core có define LED_TX/LED_RX (thường là UNO R4 Minima).
    // TX/RX LED thường ACTIVE-LOW (LOW = sáng, HIGH = tắt).
    #if defined(ARDUINO_ARCH_RENESAS) && defined(LED_TX) && defined(LED_RX)
      pinMode(LED_TX, OUTPUT);
      pinMode(LED_RX, OUTPUT);
      digitalWrite(LED_TX, HIGH); // off
      digitalWrite(LED_RX, HIGH); // off
    #endif

    // Giữ nguyên phần cũ (nếu bạn vẫn muốn chớp pin trạng thái theo mảng pin)
    #ifndef KT_TEST
      pinMode(my_pin_array[11].pin, OUTPUT);
    #endif

    #if HSHOP_HAS_RGB_LED
      hshopRgbInit();
    #endif

    while(1){
      static int tempState = 1;

      // In câu OK 1 lần
      if(tempState == 1){
        Serial.println("HShop test Arduino lan 3 OK!!");
      }

      // Chớp LED builtin luôn luôn
      #if (HSHOP_HAS_RGB_LED && HSHOP_RGB_KIND_NEOPIXEL)
        // NeoPixel builtin (nếu có): blink được xử lý cùng RGB ở bên dưới
      #else
        #if defined(LED_BUILTIN)
          digitalWrite(LED_BUILTIN, tempState);
        #elif defined(PIN_LED)
          digitalWrite(PIN_LED, tempState);
        #else
          digitalWrite(ledpin, tempState);
        #endif
      #endif

      // ===== UNO R4 Minima: Blink thêm LED TX/RX =====
      #if defined(ARDUINO_ARCH_RENESAS) && defined(LED_TX) && defined(LED_RX)
        digitalWrite(LED_TX, tempState ? LOW : HIGH);
        digitalWrite(LED_RX, tempState ? LOW : HIGH);
      #endif

      // Giữ nguyên hành vi cũ để không ảnh hưởng logic hiện tại
      #ifndef KT_TEST
        if(!b_tested_low_bit) digitalWrite(my_pin_array[11].pin, tempState^1);
        else Serial.println(F("Vietduino Test wire done, all pins are OK!"));
      #endif

      #if HSHOP_HAS_RGB_LED
        // Đổi màu RGB theo chu kỳ
        static uint8_t  rgbIdx = 0;
        static uint32_t lastRgbMs = 0;
        uint32_t nowMs = millis();
        bool doStep = false;
        if(nowMs - lastRgbMs >= 200){
          lastRgbMs = nowMs;
          rgbIdx++;
          doStep = true;
        }

        #if HSHOP_RGB_KIND_NEOPIXEL
          // NeoPixel: vừa blink vừa đổi màu
          hshopRgbStepBlink(rgbIdx, tempState);
        #else
          // RGB 3 chân: chỉ đổi màu (LED builtin blink riêng)
          if(doStep) hshopRgbStep(rgbIdx);
        #endif
      #endif

      tempState = !tempState;
      M_DELAY(100);
    }
  #endif
  END_CREATE_FUNCTION
}

#pragma region CREATE_FUNCTION(TestLow)
/*
  @ Kịch bản: Khi các chân đều LOW thì chương trình kết thúc. Nếu còn bất kỳ chân IO nào đang ở mức HIGH, chương trình sẽ show ra Serial các IO đó.
*/
CREATE_FUNCTION(TestLow){
  Serial.println("Test I/O Low begin:");
  //Set default value of pin before the test begin!
  default_pin_value = HIGH;
  
  blink_led_ok.disable();
  setAllPinPullUp();
  M_DELAY(100);
  b_complete_bit = false;
  while(!b_complete_bit){
    M_DELAY(0);
    
    static int cf;
    cf = 0;
    static bool flag_check_again = false;
    flag_check_again = false;
    
    for(cf = Start_pin; cf <= Stop_pin; cf++){
#if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
      if(hshopS3SkipQcPin((uint8_t)my_pin_array[cf].pin)) continue;
#endif

//      if(cf != 13){
        if(my_pin_array[cf].lastValue == !default_pin_value){
          continue;
        }else{
          int temValPin = digitalRead(my_pin_array[cf].pin);
          b_complete_bit = true;
          if(temValPin == default_pin_value){
            flag_check_again = true;
          }else if(temValPin == !default_pin_value){
            my_pin_array[cf].lastValue = !default_pin_value;
          }else;
        }
//      }
    }
    if(flag_check_again){
      b_complete_bit = false;
    }
    
    if(!ShowPinState.available())ShowPinState.enable();
  }

  if(b_complete_bit)
    Serial.println(F("Vietduino Test wire done, all pins are OK!"));
  
  TestLow.disable();
  b_tested_low_bit = true;
  blink_led_ok.enable();
  END_CREATE_FUNCTION
}

#pragma endregion CREATE_FUNCTION(TestLow)

void ShowPinArr(){
  Serial.println(F("Stoppin: "));
  Serial.println(Stop_pin);

  for(int cf =0; cf <= Stop_pin; cf++){
    Serial.print(my_pin_array[cf].lastValue); Serial.print(", ");
    Serial.print(my_pin_array[cf].pin); Serial.print(", ");
    Serial.print(my_pin_array[cf].type); Serial.println();
  }
  Serial.println("done!");
  // while(1);
}

void setup() {
  // put your setup code here, to run once:
  #if defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_ESP8266)
  Serial.begin(115200);
#else
  Serial.begin(9600);
#endif
  Stop_pin = sizeArray - 1;
  
  setAllPinPullUp();
  // ShowPinArr();

  uint8_t temCount = 0;
  while(!Serial){
    delayMicroseconds(2000000);
    temCount++;
    if(temCount == 2) break;
  }
  
  if(BOARD == "Micro"){
    Stop_pin = STOP_PIN_DEFAULT_MICRO;
  }

  TestLow.disable();
  ShowPinState.disable();
  blink_led_ok.disable();
  // testChap_setup();
  Serial.println("There are " + String(sizeArray) + " pin need check");
  Serial.println(F("Welcome to Vietduino, test begin!"));
  Serial.println("Version firmWare test: " + String(BOARD));//QC_ID);
  
  Serial.println(F("Author: Mr.Ngoc - 0938 022 500"));
}

void loop() {
  // put your main code here, to run repeatedly:
  VIETDUINO_UPDATE;
}

#pragma region testChap funtion
CREATE_FUNCTION(testChap_setup_2){
  // Reset trạng thái cho mỗi lần test (đặc biệt hữu ích khi user nhấn '0' để test lại)
  b_complete_bit = false;
  b_tested_low_bit = false;
  g_waitEnterToStartWifiRgb = false;
  g_startedWifiRgb = false;
  spam_fail_report.disable();
  setAllPinPullUp();
  resetErrorAllPin();
  for(int cf = Start_pin; cf <= Stop_pin; cf++){
#if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
    if(hshopS3SkipQcPin((uint8_t)my_pin_array[cf].pin)) continue;
#endif


    // Không động vào RX/TX (tránh mất Serial)
    if((my_pin_array[cf].name[0] == 'R' && my_pin_array[cf].name[1] == 'X') ||
       (my_pin_array[cf].name[0] == 'T' && my_pin_array[cf].name[1] == 'X')){
      continue;
    }

    // MODE_PIN_I: mặc định bỏ qua, nhưng trên ESP32-S3 có allowlist vẫn cần kiểm tra chập xuống GND.
    if(my_pin_array[cf].mode == MODE_PIN_I){
      #if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
        if(!hshopS3AllowModeIPinTest((uint8_t)my_pin_array[cf].pin)){
          continue;
        }
      #else
        continue;
      #endif
    }

    // ===== 1) Kiểm tra pullup / short->GND (đọc) =====
    int tempValue = digitalRead(my_pin_array[cf].pin);
    if(tempValue == 0){
      // xác nhận lại 1 lần để tránh nhiễu thoáng qua
      delay(2);
      if(digitalRead(my_pin_array[cf].pin) == 0){
        Serial.println("Warning: pin " + String(my_pin_array[cf].pin) + " CAN NOT Pullup");
        if((my_pin_array[cf].lastError == false)){
          my_pin_array[cf].lastError = true;
          Serial.print("May be pin ");
          ShowAnalogPin_Error(cf);
          Serial.print(" error ");
          #if NUM_DIGITAL_PINS_2 > 68 // Mega có 70 chân
            Serial.print(ErrcodeToStr(cf));
          #endif
          Serial.println();
        }
        b_complete_bit = true;
      }
    }

    // ===== 2) Chỉ DRIVE OUTPUT với các pin có thể drive (IO/O) =====
    bool canDrive = (my_pin_array[cf].mode == MODE_PIN_IO || my_pin_array[cf].mode == MODE_PIN_O);

    #if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
      // Tránh drive chân USB D-/D+ để không làm rớt USB CDC
      if(hshopS3IsUsbPin((uint8_t)my_pin_array[cf].pin)) canDrive = false;
    #endif

    if(canDrive){
      pinMode(my_pin_array[cf].pin, OUTPUT);
      digitalWrite(my_pin_array[cf].pin, 0);
      CheckAllPinState(my_pin_array[cf].pin);
      setAllPinPullUp();
    }

    
  }

  for(int cf = Start_pin; cf <= Stop_pin; cf++){
    // Không động vào các chân đặc biệt (USB D+/D-, RX/TX, pin input-only)
    if (my_pin_array[cf].mode == MODE_PIN_I) continue;
    if ((my_pin_array[cf].name[0] == 'R' && my_pin_array[cf].name[1] == 'X') ||
        (my_pin_array[cf].name[0] == 'T' && my_pin_array[cf].name[1] == 'X')) continue;
    #if defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
    // Bảo vệ chân USB native (GPIO19/20) để USB CDC không bị mất sau khi nạp/chạy
    if (my_pin_array[cf].pin == 19 || my_pin_array[cf].pin == 20) continue;
    #endif

    pinMode(my_pin_array[cf].pin, INPUT);
    my_pin_array[cf].lastValue = HIGH;
  }

  if(!b_complete_bit){
    Serial.println("Congratulation, Vietduino is working very good!");
    blink_led_ok.enable();
  }else{
    Serial.println("Some pin has proplem please check hardware again!");
    // In liên tục danh sách pin lỗi để user mở Serial Monitor muộn vẫn thấy
    spam_fail_report.enable();
  }
  testChap_setup_2.disable();
  END_CREATE_FUNCTION
}

#pragma endregion testChap funtion

CREATE_FUNCTION(CheckSeria_command){
  if(Serial.available()){
    char kk = Serial.read();

    // ===================== ENTER gate for ESP WiFi + RGB =====================
    // Khi đã in OK và đang chờ ENTER -> chỉ cần nhấn ENTER để bắt đầu quét WiFi + RGB đổi màu.
    if(g_waitEnterToStartWifiRgb && !g_startedWifiRgb){
      if(kk == '\r' || kk == '\n'){
        g_startedWifiRgb = true;
        g_waitEnterToStartWifiRgb = false;

        #if defined(ARDUINO_ARCH_ESP32)
          ESP32_scanWiFi_init();
        #elif defined(ARDUINO_ARCH_ESP8266)
          ESP8266_BlinkScanWiFi();
        #endif
      }
      // Nếu đang chờ ENTER thì bỏ qua các ký tự khác để không ảnh hưởng logic test.
      return;
    }

    // ===================== Logic cũ (giữ nguyên) =====================
    if(kk == '0') {
      // setup();
      testChap_setup_2.enable();
    }else{
      if(b_complete_bit){
        if(!TestLow.available() && (!b_tested_low_bit)){
          TestLow.enable();
        }
      }
    } 
  }
  
  END_CREATE_FUNCTION
}

void testOnlyAnalogPin(){
  
  // count analog pin from my_pin_array
  int tempCountPinAnalog = 0;
  for(int cf = 0; cf <= Stop_pin; cf++){
    if(my_pin_array[cf].name[0] == 'A'){
      tempCountPinAnalog++;
    }
  }

  int tempArray_ValuePinAnalog[tempCountPinAnalog];

//  Serial.sprintf("%d pin analog:", tempCountPinAnalog);
  kxnSprintf("%d pin analog:", tempCountPinAnalog);
  setAllPinPullUp();
  while(1){
    showAnalogValue(tempArray_ValuePinAnalog, tempCountPinAnalog);
    delayMicroseconds(100000);
  }
  
}

void resetErrorAllPin(){
  for(int cf = Start_pin; cf <= Stop_pin; cf++){
    my_pin_array[cf].lastError = false;
  }
}
void CheckAllPinState(int pa_SamplePin){
  int tempValue_After = 1;
  
  for(int cf = Start_pin; cf <= Stop_pin; cf++){
#if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
    if(hshopS3SkipQcPin((uint8_t)my_pin_array[cf].pin)) continue;
#endif

    // MODE_PIN_I: mặc định bỏ qua, nhưng trên ESP32-S3 có allowlist một số pin MODE_PIN_I vẫn cần được đọc.
    if(my_pin_array[cf].mode == MODE_PIN_I){
      #if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
        if(!hshopS3AllowModeIPinTest((uint8_t)my_pin_array[cf].pin)){
          continue;
        }
      #else
        continue;
      #endif
    }

    if(my_pin_array[cf].pin == pa_SamplePin){
      continue;
    }

    if(my_pin_array[cf].mode == MODE_PIN_IA){
      tempValue_After = 0;
      for(int cf1 = 0; cf1 < 10; cf1++){
        tempValue_After += analogRead(my_pin_array[cf].pin);
      }
      tempValue_After = tempValue_After/10;
    }else{
      tempValue_After = digitalRead(my_pin_array[cf].pin);
    }

    if(tempValue_After == 0){

      // Với USB D-/D+ (GPIO19/20 trên ESP32-S3): tránh pinMode để không làm rớt USB CDC.
      // (Vẫn báo lỗi nếu pin bị kéo xuống GND).
      #if defined(ARDUINO_ARCH_ESP32) && ( defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32S3_DEVKITC_1) || defined(ARDUINO_ESP32S3_DEVKITM_1) || defined(ESP32S3_DEVKITC) )
        if(!hshopS3IsUsbPin((uint8_t)my_pin_array[cf].pin))
      #endif
      {
        pinMode(my_pin_array[cf].pin, INPUT_PULLUP);
      }
      if((my_pin_array[cf].lastError == false)){
        my_pin_array[cf].lastError = true;
        Serial.print("May be pin ");
        ShowAnalogPin_Error(cf);

        Serial.print(" error ");
        #if NUM_DIGITAL_PINS_2 > 68 // Mega có 70 chân
          Serial.print(ErrcodeToStr(cf));
        #endif

        Serial.println();
      }
      

      
      b_complete_bit = true;
    }
  }
}

void showAnalogValue(int *tempArray_ValuePinAnalog, int tempCountPinAnalog){
  int tempCount = 0;
    // read these pins
    for(int cf3 = 0; cf3 <= Stop_pin; cf3++){
      if(my_pin_array[cf3].name[0] == 'A'){
        tempArray_ValuePinAnalog[tempCount] = analogRead(my_pin_array[cf3].pin);
        tempCount++;
      }
    }
    // then show
    for(int cf3 = 0; cf3 < tempCountPinAnalog; cf3++){
      char* tempStr = "";
      sprintf(tempStr, "%d\t", tempArray_ValuePinAnalog[cf3]);
      Serial.print(tempStr);
    }
    // Serial.println();
}

