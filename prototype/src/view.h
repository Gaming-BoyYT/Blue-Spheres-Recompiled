#include "player.h"
#pragma once
#include "game.h"
#include <QPainter>
void scene(QPainter &, Game &, unsigned, const PlayerArt &);
void label(QPainter &, int, int, QString, QColor = Qt::white);
void orb(QPainter &, double, double, double, int);
