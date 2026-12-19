#pragma once 
#include <QWidget>

// Each page is created by one function, so main.cpp stays small
QWidget *createMemoryPage();
QWidget *createTerminalPage();