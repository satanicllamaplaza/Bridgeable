#ifndef APP_CONTROLS_H
#define APP_CONTROLS_H

struct ControlEvents {
    int rotation;
    bool clicked;
    bool longPressed;
};

void controlsBegin();
ControlEvents controlsPoll();

#endif
