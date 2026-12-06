QT += widgets network
CONFIG += c++17 sdk_no_version_check
CONFIG -= app_bundle
# 新版 macOS SDK 已经没有 AGL 框架
macx: QMAKE_LIBS_OPENGL = -framework OpenGL

CORE = $$PWD/../src/core
INCLUDEPATH += $$PWD
SOURCES += $$CORE/memento.cpp $$CORE/game.cpp $$CORE/go_game.cpp $$CORE/gomoku_game.cpp \
           $$CORE/othello_game.cpp $$CORE/ai_strategy.cpp $$CORE/account.cpp \
           $$CORE/recording.cpp $$CORE/replay_session.cpp \
           $$CORE/game_factory.cpp $$CORE/session.cpp $$CORE/command.cpp \
           $$PWD/board_widget.cpp $$PWD/qt_ui_builder.cpp $$PWD/main_window.cpp \
           $$PWD/login_dialog.cpp $$PWD/replay_window.cpp $$PWD/network.cpp
HEADERS += $$PWD/board_widget.h $$PWD/qt_ui_builder.h $$PWD/main_window.h $$PWD/stone_pixmaps.h \
           $$PWD/login_dialog.h $$PWD/replay_window.h $$PWD/network.h
RESOURCES += $$PWD/resources.qrc
