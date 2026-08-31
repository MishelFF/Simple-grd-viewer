#pragma once
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QTimer>
#include "fieldmodel.h"

struct MeshData{
    int type;
    QOpenGLVertexArrayObject vArray;
    QOpenGLBuffer vbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer ibo{QOpenGLBuffer::IndexBuffer};
    int indexCount = 0;
};

class GlPainter : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core{
    Q_OBJECT
public:
    GlPainter(QWidget *parent,FieldModel& fieldModel);
    ~GlPainter();
    QVector3D modelToScene(const QVector3D& modelCoord);
    void prepareGrd(const GrdSurface& surf, const GrdSurface& param, MeshData& mesh);
    void preparSides(int side, MeshData& mesh);
    void prepareScene();
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void setCam();
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
private:
    QMatrix4x4 m_projection;
    QMatrix4x4 m_view;
    QMatrix4x4 m_model;
//    QOpenGLBuffer m_glBuf;
//    QOpenGLBuffer m_indexBuf{QOpenGLBuffer::IndexBuffer};
//    QOpenGLVertexArrayObject m_vertexArray;
    std::vector<std::unique_ptr<MeshData>> m_meshes;
    QOpenGLShaderProgram *m_program = nullptr;
//    unsigned int m_indexCount = 0;
    float m_camHorizAngle=0.0;
    float m_camVertAngle=0.0;
    float m_camDistance=5.0;
    QPoint m_lastMousePos;
    FieldModel& m_fieldModel;
};