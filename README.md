# ESP32 Beacon spam

ESP32のWiFi機能を使用し、無意味なアクセスポイントを量産する

## 使用方法

### ESP-IDFを使用可能にする

https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html

### 表示したいSSIDを記述する
```sh
cp main/ssid_list.c.example main/ssid_list.c
```

### ESP32に書き込む
```sh
idf.py build flash monitor
```

## 知見

- Androidは割と上位に表示してくれる
- MacはWiFi4とWPA対応しても表示されにくい
    - 偽装に対して強い印象

## 注意点

- 公共の場では使用しないこと
- 管理された環境でのみ使用すること