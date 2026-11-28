add_files(
    touch.cpp
    touch.h
    touch_absolute.cpp
    touch_absolute.h
    touch_gui.cpp
    touch_gui.h
    touch_trackpad.cpp
    touch_trackpad.h
    CONDITION ANDROID AND NOT OPTION_DEDICATED
)
