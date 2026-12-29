"""Registers the robot-companion board in a XiaoZhi source tree. Run from its root."""
import pathlib
def add(path, anchor, text):
    p = pathlib.Path(path); s = p.read_text(encoding="utf-8")
    assert s.count(anchor) == 1, f"{path}: anchor changed"
    p.write_text(s.replace(anchor, text + anchor), encoding="utf-8")
add("main/Kconfig.projbuild", "    config BOARD_TYPE_BREAD_COMPACT_WIFI_LCD\n",
    "    config BOARD_TYPE_ROBOT_COMPANION\n        bool \"Robot Companion\"\n        depends on IDF_TARGET_ESP32S3\n")
add("main/CMakeLists.txt", "elseif(CONFIG_BOARD_TYPE_BREAD_COMPACT_ML307)\n",
    "elseif(CONFIG_BOARD_TYPE_ROBOT_COMPANION)\n    set(BOARD_DIR \"robot-companion\")\n")
