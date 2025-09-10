# ESP32-S3 / ESP-IDF Project Template (C++17, GitHub Template Ready)

**C++版**の ESP32-S3 / ESP-IDF テンプレートです。  
まずは `main/app_main.cpp` から1行書いて動かしてください。FreeRTOS API の利用例は C++ から呼べる形で最小限入っています。

---
## Quick Start
```bash
git clone <your-repo-url>.git
cd <your-repo>
. $HOME/esp/esp-idf/export.sh
idf.py set-target esp32s3
idf.py build flash monitor
# 終了: Ctrl+]
```
---

## 構成（C++版）
```
.
├─ main/
│  ├─ app_main.cpp        # C++17エントリ
│  ├─ CMakeLists.txt
│  └─ Kconfig.projbuild
├─ components/
│  └─ app_hal/            # C++ HAL雛形
│     ├─ include/app_hal.hpp
│     └─ app_hal.cpp
├─ docs/USAGE.md, docs/STRUCTURE.md
├─ .github/, .vscode/, tools/
├─ sdkconfig.defaults, CMakeLists.txt, CHANGELOG.md, etc.
```
---

## どこに何を書く？
- まずは `main/app_main.cpp` に処理を追記（最短ルート）  
- 再利用したくなったら `components/app_hal` のように切り出し  
- 設定トグルは `main/Kconfig.projbuild` に追記  
- 使い方 → `docs/USAGE.md` / 構成方針 → `docs/STRUCTURE.md` / 変更履歴 → `CHANGELOG.md`

---

## コンポーネントの作成方法

### 基本構造
各コンポーネントは以下の構造を持ちます：
```
components/
└─ your_component/
   ├─ include/           # ヘッダファイル用ディレクトリ
   │  └─ your_component.hpp
   ├─ your_component.cpp  # 実装ファイル
   └─ CMakeLists.txt     # ビルド設定
```

### CMakeLists.txt の基本形
```cmake
idf_component_register(SRCS "your_component.cpp"
                       INCLUDE_DIRS "include"
                       REQUIRES driver freertos)  # 依存コンポーネント
```

### サンプルコンポーネント

#### 0. アプリケーションHAL (`app_hal`) - デフォルト実装
プロジェクト全体で共通的に使うハードウェア初期化処理をまとめる場所：
- GPIO、I2C、SPI、UARTなどの初期化を集約
- プロジェクト固有の設定値やピン配置の定義
- 各コンポーネントから共通で使う低レベル関数

拡張例：
```cpp
// app_hal.hpp
namespace app {
    // ピン定義
    constexpr gpio_num_t STATUS_LED = GPIO_NUM_2;
    constexpr gpio_num_t I2C_SDA = GPIO_NUM_21;
    constexpr gpio_num_t I2C_SCL = GPIO_NUM_22;
    
    // 初期化関数
    void init();
    void init_i2c();
    void init_spi();
    
    // 共通ユーティリティ
    void delay_ms(uint32_t ms);
    uint32_t get_system_time_ms();
}

// main/app_main.cpp での使用
extern "C" void app_main() {
    app::init();  // 全体の初期化はここ一箇所
    // アプリケーションロジック...
}
```

#### 1. LED制御コンポーネント (`led_controller`)
GPIOでLEDを制御するコンポーネントの例：
- 単体LED制御（ON/OFF/点滅）
- RGB LED制御（色設定、フェード）
- PWM調光機能

使用例：
```cpp
#include "led_controller.hpp"

// 単体LED
led::Controller led(GPIO_NUM_2);
led.setState(led::State::BLINK);
led.setBlinkRate(500);  // 500ms周期

// RGB LED
led::RgbController rgb(GPIO_NUM_4, GPIO_NUM_5, GPIO_NUM_6);
rgb.setColor(255, 0, 128);  // 紫色
rgb.fadeToColor(0, 255, 0, 2000);  // 2秒で緑へフェード
```

#### 2. センサー読み取りコンポーネント (`sensor_reader`)
各種センサーを統一インターフェースで扱う例：
- 温度、距離センサーなどの実装
- ポーリング機能
- コールバック機能
- 履歴管理

使用例：
```cpp
#include "sensor_reader.hpp"

// センサーマネージャー
sensor::SensorManager manager;

// 温度センサー追加
auto temp = std::make_unique<sensor::TemperatureSensor>(0x48);
temp->init();
manager.addSensor(std::move(temp));

// 距離センサー追加  
auto dist = std::make_unique<sensor::DistanceSensor>(GPIO_NUM_12, GPIO_NUM_13);
dist->init();
manager.addSensor(std::move(dist));

// コールバック設定
manager.setReadingCallback(sensor::Type::TEMPERATURE, 
    [](const sensor::Reading& r) {
        printf("温度: %.1f°C\n", r.value);
    });

// ポーリング開始（1秒間隔）
manager.startPolling(1000);

// メインループで更新
while(1) {
    manager.update();
    vTaskDelay(pdMS_TO_TICKS(10));
}
```

### コンポーネント作成のポイント

1. **名前空間の活用**: 名前の衝突を避けるため独自の名前空間を使用
2. **Pimplイディオム**: ヘッダファイルの依存を減らし、実装を隠蔽
3. **RAII原則**: コンストラクタで初期化、デストラクタでクリーンアップ
4. **抽象インターフェース**: 複数の実装を切り替え可能に
5. **ESP-IDF C APIの活用**: `extern "C"` でCのドライバAPIをラップ
