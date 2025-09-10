# USAGE (C++版)
- `export.sh` を読み込み、`idf.py set-target esp32s3`
- `idf.py build flash monitor`

C++17 を既定に設定しています（`CMakeLists.txt` 参照）。
FreeRTOSはC APIですが、C++から `extern "C"` でヘッダをインクルードしています。
