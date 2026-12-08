#pragma once
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>

namespace ViewerAssets {
inline QByteArray defaultScript() {
    return QByteArray(R"JS(const port = document.querySelector('meta[name=board-port]').content;
const key = document.querySelector('meta[name=board-key]').content;
const url = 'ws://127.0.0.1:' + port + '/?key=' + encodeURIComponent(key);

function connectBoard() {
  const socket = new WebSocket(url);
  socket.onmessage = event => {
    try {
      const rows = JSON.parse(event.data);
      const cells = document.querySelectorAll('.cell');
      if (rows.length === 25 && cells.length === 25) {
        rows.forEach((row, index) => {
          cells[index].textContent = row.name;
          cells[index].style.background = row.background;
        });
      }
    } catch (_) {}
  };
  socket.onclose = () => setTimeout(connectBoard, 2000);
}
connectBoard();
)JS");
}
inline bool createIfMissing(const QString &path,const QByteArray &contents,QString *error) {
    const QFileInfo existing(path);
    if(existing.exists()) {
        if(existing.isFile())return true;
        *error=QStringLiteral("Asset path is not a file: %1").arg(path);return false;
    }
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        if(QFileInfo(path).isFile())return true;
        *error=file.errorString();return false;
    }
    if(file.write(contents)!=contents.size() || !file.flush()) {
        *error=file.errorString();file.close();file.remove();return false;
    }
    file.close();return true;
}
inline bool ensure(const QString &outputPath,const QString &prefix,QString *error) {
    const QDir parent=QFileInfo(outputPath).dir();
    if(!parent.mkpath(QStringLiteral("utils"))){*error=QStringLiteral("Could not create utils folder.");return false;}
    const QDir assets(parent.filePath(QStringLiteral("utils")));
    const QString cssPath=assets.filePath(QStringLiteral("bingo.css"));
    const QFileInfo stylesheet(cssPath);
    if(!stylesheet.isFile() || !stylesheet.isReadable()) {
        *error=QStringLiteral("Place your readable bingo.css at %1, then publish again.").arg(cssPath);
        return false;
    }
    return createIfMissing(assets.filePath(prefix+QStringLiteral(".js")),defaultScript(),error);
}
inline QString htmlStart(const QString &,quint16 port,const QString &key) {
    return QStringLiteral("<!doctype html><html><head><meta charset=\"utf-8\"><meta name=\"board-port\" content=\"%1\"><meta name=\"board-key\" content=\"%2\"><link rel=\"stylesheet\" href=\"utils/bingo.css\"></head><body><div class=\"board\">")
        .arg(port).arg(key);
}
inline QString htmlEnd(const QString &prefix) {
    return QStringLiteral("</div><script src=\"utils/%1.js\"></script></body></html>").arg(prefix);
}
}
