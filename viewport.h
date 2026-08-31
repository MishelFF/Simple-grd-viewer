#pragma once

#include <QMainWindow>
#include <QOpenGLWidget>
#include <memory>
#include "glPainter.h"

class ViewPort : public QMainWindow {
public:    
    ViewPort(QWidget *parent = nullptr) : QMainWindow(parent) {
        m_fieldModel = std::make_unique<FieldModel>();
        m_fieldModel->loadSurfaces();
        setCentralWidget(new GlPainter(this,*m_fieldModel));
        resize(1800, 1000);
        setWindowTitle("OpenGL Scene");
    }    
private:
    std::unique_ptr<FieldModel> m_fieldModel;
};