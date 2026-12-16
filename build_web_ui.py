#!/usr/bin/env python3
"""Bygger 433-Gateway/web_ui.h från web/app.html och web/setup.html.
Kör från den här mappen efter att du ändrat i gränssnittet:  python3 build_web_ui.py"""
def pack(f):
    t = open('web/' + f, encoding='utf-8').read()
    assert ')NGW"' not in t
    return '\n'.join(l.strip() for l in t.split('\n'))
h = '// Genererad från web/app.html och web/setup.html. Webbgränssnittet för 433 Gateway.\n#pragma once\n#include <Arduino.h>\n\n'
h += 'static const char APP_HTML[] PROGMEM = R"NGW(' + pack('app.html') + ')NGW";\n\n'
h += 'static const char SETUP_HTML[] PROGMEM = R"NGW(' + pack('setup.html') + ')NGW";\n'
open('433-Gateway/web_ui.h', 'w', encoding='utf-8').write(h)
print('web_ui.h:', len(h.encode()), 'byte')
