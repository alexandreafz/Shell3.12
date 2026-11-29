#!/usr/bin/env python3
"""Teste visual do tema de bordas (res/kwin), fora do KWin:
   QT_QPA_PLATFORM=offscreen python3 tools/testar_moldura.py SAIDA.png [ESCALA]"""
import os, sys
os.environ.setdefault("QT_SCALE_FACTOR", sys.argv[2] if len(sys.argv) > 2 else "1")
from PyQt6.QtCore import QTimer, QUrl
from PyQt6.QtGui import QGuiApplication
from PyQt6.QtQml import QQmlApplicationEngine
from PyQt6.QtQuick import QQuickWindow
from PyQt6 import sip

app = QGuiApplication(sys.argv)
eng = QQmlApplicationEngine()
eng.load(QUrl.fromLocalFile(os.path.join(os.path.dirname(os.path.abspath(__file__)), "testar_moldura.qml")))
if not eng.rootObjects():
    sys.exit(1)
win = sip.cast(eng.rootObjects()[0], QQuickWindow)
def salvar():
    win.grabWindow().save(sys.argv[1])
    app.quit()
QTimer.singleShot(800, salvar)
app.exec()
