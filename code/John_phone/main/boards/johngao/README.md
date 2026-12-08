# JohnGao (ESP32-S3 N8R2 / N16R8)

不加载任何外设（无屏幕、无按键、无 LED、使用 `DummyAudioCodec` 虚拟音频）的自定义 ESP32-S3 开发板配置，包含两个硬件变体：

- **`johngao-n8r2`（JohnGao-N8R2）**：8MB Flash（`partitions/v2/8m.csv`）+ 2MB Quad SPI PSRAM（`CONFIG_SPIRAM_MODE_QUAD=y`）
- **`johngao-n16r8`（JohnGao-N16R8）**：16MB Flash（`partitions/v2/16m.csv`）+ 8MB Octal SPI PSRAM（`CONFIG_SPIRAM_MODE_OCT=y`）

## 快速编译

```bash
# 编译 JohnGao-N8R2
python scripts/build.py johngao --name johngao-n8r2

# 编译 JohnGao-N16R8
python scripts/build.py johngao --name johngao-n16r8
```
