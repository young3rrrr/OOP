#ifndef LAB6_IPC_COMMON_H
#define LAB6_IPC_COMMON_H

#include <QDir>
#include <QString>

namespace Lab6Ipc {

// Імена локальних серверів міжпроцесної взаємодії (IPC)
inline constexpr const char *kObject2ServerName = "Lab6_Object2_Server";
inline constexpr const char *kObject3ServerName = "Lab6_Object3_Server";

// Імена виконуваних файлів дочірніх програм
inline constexpr const char *kObject2ExeName = "Object2";
inline constexpr const char *kObject3ExeName = "Object3";

// Допоміжний файл-міст буфера обміну виключно для headless-платформи "offscreen"
inline QString OffscreenClipboardBridgePath() {
    return QDir::tempPath() + QLatin1String("/lab6_clipboard_bridge.txt");
}

} // namespace Lab6Ipc

#endif // LAB6_IPC_COMMON_H
